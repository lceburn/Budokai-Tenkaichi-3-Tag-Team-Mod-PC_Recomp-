"""Windows loopback integration test for the standalone persistent FFA preview."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import uuid


def check_board(log, scores, initial=0):
    """A joining client receives totals silently, then one notice per new KO."""
    rows = re.findall(r'FFA board seq=(\d+) killer=(\d+) victim=(\d+) seat=(\d+) kills=(\d+) deaths=(\d+)', log)
    seat = re.search(r'manual relay: device read seat=(\d+)', log)[1]
    expected = [(str(initial), '0', '0', seat, '0', '0')]
    for n, (_, killer, victim, k, d) in enumerate(scores[initial:], initial+1):
        expected.append((str(n), str(int(killer)+1), str(int(victim)+1), seat, k, d))
    assert rows == expected, (rows, expected)
    print('Score feed verified', seat, 'initial', initial, 'new KOs', len(rows)-1, flush=True)


def check_session(logs, natural):
    """Check the independent control paths and progress after the last join."""
    host = logs['host']
    seats = set()
    for name, log in logs.items():
        assert not re.search(r'desync detected|checkpoint feed: REJECT|AUTO VERIFY REJECT|seat relay: FAIL', log, re.I), name
        if name in ('host', 'guest'):
            assert 'tagnet: frame 18000,' in log, name
            continue
        assert 'AUTO VERIFIED source_frame=' in log, name
        seat, = re.findall(r'manual relay: device read seat=(\d+)', log)
        seats.add(int(seat))
        assert f'dual shot seat={seat} ' in host
        assert max(map(int, re.findall(r'relay read source=(\d+)', log))) >= 17940, name
    assert seats == {2, 3, 4}
    assert 'FFA respawn test:' not in host
    assert 'dual drop seat=' not in host.split('tagnet: frame 18000,')[0]
    assert 'FFA fallback verified=1' in host
    if natural:
        scores = re.findall(r'FFA score frame=(\d+) killer=(\d+) victim=(\d+) kills=(\d+) deaths=(\d+)', host)
        assert scores, 'No natural KO observed'
        kills, deaths = {}, {}
        for at, killer, victim, k, d in scores:
            assert killer != victim
            kills[killer] = kills.get(killer, 0) + 1
            deaths[victim] = deaths.get(victim, 0) + 1
            assert (kills[killer], deaths[victim]) == (int(k), int(d))
        assert any(int(row[1]) in seats for row in scores), scores
        # Actor zero is the producer. Its native action trace also runs on
        # each receiver. Require an actual attack after recovery when hit.
        for at, _, victim, _, _ in scores:
            if victim == '0':
                assert any(int(frame) > int(at) for frame in re.findall(r'HOST ACTION frame=(\d+)', host))
        if 'FFA bot controls mask=995 difficulty=2 ' in host:
            for name in ('first','second','third'):
                check_board(logs[name],scores)
        print('Natural KO events', scores)
    else:
        for seat in seats:
            assert re.search(rf'taghit victim=\d+ source={seat} lost=[1-9]', host), seat
        print('All three player seats dealt damage')


def check_turnover(logs, end=24000):
    host = logs['host']
    seats = {}
    for name, log in logs.items():
        assert not re.search(r'desync detected|checkpoint feed: REJECT|AUTO VERIFY REJECT|seat relay: FAIL', log, re.I), name
        if name in ('host', 'guest'):
            assert f'tagnet: frame {end},' in log, name
            continue
        assert 'AUTO VERIFIED source_frame=' in log, name
        seat, start = re.search(r'manual relay: device read seat=(\d+) start=(\d+)', log).groups()
        seats[name] = int(seat)
        last = max(map(int, re.findall(r'relay read source=(\d+)', log)))
        assert last >= {'first': 14400, 'second': 18600}.get(name, end) - 60, name
        assert any(int(start) <= int(at) <= last for at in re.findall(rf'dual shot seat={seat} at=(\d+)', host)), name
    assert {seats[n] for n in ('first','second','third')} == {2,3,4}
    assert seats['return1'] == seats['first'] and seats['return2'] == seats['second']
    assert 'FFA respawn test:' not in host
    events = re.findall(r'FFA score frame=(\d+) killer=(-?\d+) victim=(\d+) kills=(\d+) deaths=(\d+)', host)
    print('Natural scores', events, flush=True)
    assert len(events) >= 2, 'Fewer than two natural knockouts'
    kills, deaths = {}, {}
    for at, killer, victim, k, d in events:
        assert killer != victim
        if killer != '-1':
            kills[killer] = kills.get(killer, 0) + 1
        deaths[victim] = deaths.get(victim, 0) + 1
        assert (kills.get(killer, 0), deaths[victim]) == (int(k), int(d))
    print('PASS repeated natural knockouts and two live replacements')


def live_join_evidence(host,players):
    """Earlier seats must actually attack while the last player is joining."""
    queued=int(re.search(rf'FFA queue promote order={players} frame=(\d+)',host)[1])
    last=players+1
    active=int(re.search(rf'dual offer seat={last} start=(\d+)',host)[1])
    assert active>queued
    for slot in range(2,last):
        times=[int(t) for t in re.findall(rf'dual shot seat={slot} at=(\d+)',host)]
        assert any(queued<=t<active for t in times), (slot,queued,active)
    assert any(int(t)>=active for t in re.findall(rf'dual shot seat={last} at=(\d+)',host))
    print(f'Live admission under fire took {(active-queued)/60:.2f} simulation seconds',flush=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--data', required=True, type=Path)
    parser.add_argument('--port', type=int, default=19359)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--natural', action='store_true', help='Three player seats, sustained ki fire, require KO')
    mode.add_argument('--mixed', action='store_true', help='Three player seats, spaced charge and fire inputs, require hits')
    mode.add_argument('--turnover', action='store_true', help='Replace two live clients and require renewed control')
    parser.add_argument('--ten', action='store_true', help='Exercise three independent seats in a ten-fighter battle')
    mode.add_argument('--bots', action='store_true', help='Exercise host-controlled pads alongside three human seats')
    mode.add_argument('--viewer',action='store_true',help='Join without a fighter between two custom player admissions')
    mode.add_argument('--four', action='store_true', help='Four concurrent custom players in a ten-fighter battle')
    parser.add_argument('--map-id', type=int, choices=(1,2), default=2)
    parser.add_argument('--players',type=int,choices=range(4,9),default=4)
    parser.add_argument('--gameplay',action='store_true',help='Use the packaged settings path with combat options enabled')
    parser.add_argument('--continuous',action='store_true')
    parser.add_argument('--late',action='store_true',help='Join the final seat during live fire')
    args = parser.parse_args()
    if (args.players!=4 or args.continuous or args.late) and not args.four:
        parser.error('use --four for expanded player tests')
    if args.bots or args.four:
        args.ten = True
    if args.ten and not (args.natural or args.mixed or args.turnover or args.bots or args.four):
        parser.error('--ten requires --natural, --mixed or --turnover')
    three = args.viewer or args.natural or args.mixed or args.turnover or args.bots or args.four
    root = Path(__file__).resolve().parents[2]
    label = 'ffa-' + uuid.uuid4().hex[:10]
    jobs = {}
    settings = root/'port/build/tag-online'/(label+'-settings.txt')
    if args.gameplay:
        settings.parent.mkdir(parents=True,exist_ok=True)
        settings.write_text('tag_charge_guard_cancel=1\ntag_transform_burst=1\ntag_super_guard_cancel=1\ntag_super_deflect=1\ntag_keep_nonult_camera=1\ntag_shared_special=1\n')
    print(label, flush=True)

    def launch(name, fighter):
        role = 'host' if name == 'host' else 'player'
        directory = root / 'port/build/tag-online' / (label + '-' + name)
        cmd = [sys.executable, '-B', '-u', str(Path(__file__).with_name('tag_checkpoint_direct_producer.py')),
               '--data', str(args.data.resolve()), '--independent', '--manual-seat',
               '--demo-fighter', fighter, '--end', '2400', '--port', str(args.port),
               '--preview-role', role, '--map-id',str(args.map_id), '--label', directory.name]
        if three:
            cmd.extend(['--fighters','10' if args.ten else '5'])
        if name=='viewer':
            i=cmd.index('--demo-fighter')
            cmd[i:i+2]=['--spectate']
        elif role == 'player':
            cmd.append('--pad-probe')
        proc = subprocess.Popen(cmd, cwd=root, stdin=subprocess.DEVNULL,
                                env=dict(os.environ, BT3_FFA_TEST_SETTINGS=str(settings) if args.gameplay else '', BT3_FFA_KO_PROBE='0' if three else '1',
                                         BT3_FFA_VOLLEY_END='4600' if args.turnover and name in ('first','second','third') else '6300',
                                         BT3_FFA_TEST_FILL='1' if args.turnover and args.ten else '0',
                                         BT3_FFA_MIXED_INPUT='1' if args.mixed or (args.four and not args.continuous) or args.viewer else '0'))
        jobs[name] = proc, directory

    def stop(name):
        proc, directory = jobs[name]
        if proc.poll() is None:
            (directory / 'stop.request').touch()
        code = proc.wait(timeout=50)
        del jobs[name]
        if code and sys.exc_info()[0] is None:
            raise RuntimeError(f'{name} exited {code}')

    def read(name):
        src = 'host' if name == 'guest' else name
        directory=jobs[src][1]
        if (directory/'retry').is_dir():
            directory=directory/'retry'
        path = directory / 'clients' / ('bt4-' + (name if src == 'host' else 'watch0') + '.log')
        return path.read_text(errors='replace') if path.exists() else ''

    def wait(name, marker, timeout=90):
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            for key, (proc, _) in jobs.items():
                if proc.poll() is not None:
                    raise RuntimeError(f'{key} exited unexpectedly')
            if marker in read(name):
                print(name, marker, flush=True)
                return
            time.sleep(.5)
        raise TimeoutError((name, marker))

    try:
        launch('host', 'slot')
        wait('host', 'checkpoint fresh wire: PUBLISHED serial=1 ', 650)
        started = time.monotonic()
        launch('first', 'slot')
        if args.viewer:
            wait('first','manual relay: device read seat=',140)
            launch('viewer','slot')
            wait('viewer','checkpoint observer: AUTO VERIFIED source_frame=',130)
            wait('host','FFA spectator active frame=')
            launch('second','edited')
            wait('second','manual relay: device read seat=',140)
            start=int(re.search(r'dual offer seat=3 start=(\d+)',read('host'))[1])
            boundary=(start//600+2)*600
            wait('host',f'tagnet: frame {boundary},')
            view=read('viewer')
            assert 'FFA spectator roster verified' in view
            assert 'manual relay: device read' not in view and 'dual control' not in view
            assert 'FFA bound character=513 pad=3' in view
            assert 'FFA board seq=' in view
            assert len(re.findall('dual offer seat=',read('host')))==2
            for name in (*jobs,'guest'):
                assert not re.search('AUTO VERIFY REJECT|desync detected|checkpoint feed: REJECT|seat relay: FAIL',read(name),re.I),name
            stop('viewer')
            wait('host',f'tagnet: frame {boundary+600},')
            assert 'dual drop seat=' not in read('host')
            print('PASS verified spectator, later custom join, viewer exit without consuming a fighter')
            return
        launch('second', 'edited')
        if three:
            launch('third','simple')
        if args.four:
            for index in range(4,args.players+1):
                if args.late and index==args.players:
                    for key in list(jobs)[1:]:
                        wait(key,'manual relay: device read seat=',240)
                    wait('host','dual shot seat=2 ',90)
                    print('Joining during live attacks',flush=True)
                launch('player'+str(index),'slot')
        for name in list(jobs)[1:]:
            wait(name, 'manual relay: device read seat=', 310 if args.four else 150 if three else 90)
        if three:
            host = read('host')
            queued = int(re.search(r'FFA queue wait order=3 frame=(\d+)', host)[1])
            active = int(re.search(r'dual offer seat=4 start=(\d+)', host)[1])
            print(f'Third admission scheduled after {(active-queued)/60:.2f} simulation seconds', flush=True)
        if args.four:
            assert f'FFA stage configured={args.map_id}' in host
            start=max(map(int,re.findall(r'dual offer seat=\d+ start=(\d+)',host)))
            boundary=(start//600+4)*600
            for name in ('host','guest'):
                wait(name,f'tagnet: frame {boundary},')
            host=read('host')
            seats=set()
            for name in (*jobs,'guest'):
                log=read(name)
                assert not re.search('desync detected|checkpoint feed: REJECT|AUTO VERIFY REJECT|seat relay: FAIL|dual drop seat=',log,re.I),name
                if name in ('host','guest'):continue
                seat,=re.findall(r'manual relay: device read seat=(\d+)',log)
                seats.add(int(seat))
                directory=jobs[name][1]
                if (directory/'retry').is_dir():directory=directory/'retry'
                packet=(directory/'received.boundary').read_bytes()
                # Receiver resources start with all ten aura tasks. A host
                # round trip alone cannot prove that they can be rebound.
                aura=packet.index(b'TCAU0001')
                assert int.from_bytes(packet[aura+12:aura+16],'little')==10
                assert int.from_bytes(packet[aura+56:aura+60],'little')==1023,name
                assert 'AUTO VERIFIED source_frame=' in log and f'dual shot seat={seat} ' in host
                assert max(map(int,re.findall(r'relay read source=(\d+)',log)))>=boundary-60
                assert re.search(rf'FFA bound character=\d+ pad={seat} ',host)
            assert seats==set(range(2,2+args.players)),seats
            if args.late and args.continuous:
                live_join_evidence(host,args.players)
            print('PASS',args.players,'concurrent custom players on map',args.map_id,'through',boundary,flush=True)
            return
        if args.bots or (args.natural and args.ten):
            from tag_checkpoint_direct_producer import PreviewConsole
            controls = PreviewConsole(dict.fromkeys(range(10)), jobs['host'][1]/'bots.bin')
            for seat in (2,3,4):
                controls.event(f'dual offer seat={seat} start=1'.encode())
            if args.natural:
                controls.bot_command('difficulty hard')
                controls.bot_command('fill 10')
        if args.bots:
            base = max(4800,(active//600+1)*600)
            wait('host', f'tagnet: frame {base},')
            controls.bot_command('fill 10')
            controls.bot_command('difficulty hard')
            wait('host', 'FFA bot controls mask=995 difficulty=2 ')
            wait('guest', 'FFA bot controls mask=995 difficulty=2 ')
            wait('host', f'tagnet: frame {base+1800},')
            controls.bot_command('bots 0')
            for name in ('host','guest'):
                wait(name, 'FFA bot controls mask=0 difficulty=2 ')
            for name in ('host','guest','first','second','third'):
                wait(name,'FFA vacant actors mask=995 ')
            wait('host', f'tagnet: frame {base+2400},')
            controls.bot_command('difficulty easy')
            controls.bot_command('bots 2')
            for name in ('host','guest'):
                wait(name, 'FFA bot controls mask=3 difficulty=0 ')
                wait(name, f'tagnet: frame {base+3600},')
                shots = [(int(i),int(t)) for i,t in re.findall(r'FFA bot shot slot=(\d+) at=(\d+)',read(name))]
                expected = {0,5,6,7,8,9} if name=='host' else {1}
                assert {i for i,t in shots if base+100<t<base+1800} == expected, shots
                assert not any(base+1900<t<base+2400 for i,t in shots)
                assert {i for i,t in shots if base+2500<t<base+3600} == expected & {0,1}
            for name in jobs:
                log = read(name)
                assert not re.search(r'desync detected|checkpoint feed: REJECT|AUTO VERIFY REJECT|seat relay: FAIL|dual drop seat=',log,re.I), name
                if name!='host':
                    assert 'AUTO VERIFIED source_frame=' in log
                    assert max(map(int,re.findall(r'relay read source=(\d+)',log))) >= base+3540
            for seat in (2,3,4):
                assert f'dual shot seat={seat} ' in read('host')
            print('PASS ten fighters, three independent seats, seven scripted opponents, disable and resume')
            return
        if args.turnover:
            for old, new, package, boundary in [('first','return1','edited',14400),('second','return2','slot',18600)]:
                wait('host', f'tagnet: frame {boundary},', 260)
                seat = re.search(r'manual relay: device read seat=(\d+)', read(old))[1]
                stop(old)
                wait('host', f'dual drop seat={seat} ')
                if args.ten:
                    prior = read('host').split(f'dual drop seat={seat} ')[0]
                    until = time.monotonic()+15
                    while f'FFA bot shot slot={seat} ' not in read('host')[len(prior):]:
                        if time.monotonic()>until:
                            raise TimeoutError(f'no bot takeover in {seat}')
                        time.sleep(.2)
                    print(f'Bot took control of seat {seat}', flush=True)
                launch(new, package)
                wait(new, f'manual relay: device read seat={seat} ', 250)
                directory=jobs[new][1]
                if (directory/'retry').is_dir():
                    failed=(directory/'clients/bt4-watch0.log').read_text(errors='replace')
                    assert 'AUTO VERIFY REJECT' in failed and 'manual relay: device read' not in failed
                    print(new,'recovered from rejected proof in a clean session',flush=True)
                start = int(re.search(r'dual control seat=\d+ start=(\d+)', read(new))[1])
                until = time.monotonic()+30
                while not any(int(at)>=start for at in re.findall(rf'dual shot seat={seat} at=(\d+)', read('host'))):
                    if time.monotonic()>until:
                        raise TimeoutError(f'no attacks from {new}')
                    time.sleep(.5)
                print(f'{new} attacked after rejoining seat {seat}', flush=True)
            # Leave observation time for verified retries after prolonged combat.
            latest=max(map(int,re.findall(r'dual offer seat=\d+ start=(\d+)',read('host'))))
            end=max(24000,(latest//600+2)*600)
            wait('host',f'tagnet: frame {end},',240)
            wait('guest', f'tagnet: frame {end},')
            logs = {name: read(name) for name in (*jobs, 'guest')}
            for old in ('first', 'second'):
                logs[old] = (root / 'port/build/tag-online' / (label + '-' + old) /
                             'clients/bt4-watch0.log').read_text(errors='replace')
            if args.gameplay:
                for name in logs:
                    folder=label+'-'+('host' if name=='guest' else name)
                    directory=root/'port/build/tag-online'/folder
                    if (directory/'retry').is_dir():directory=directory/'retry'
                    command=json.loads((directory/'command.json').read_text())
                    for setting in settings.read_text().splitlines():
                        assert setting in command,(name,setting)
                print('PASS all six combat and camera options passed to each runtime')
            check_turnover(logs,end)
            return
        if three:
            wait('host', 'tagnet: frame 18000,', 360)
            wait('guest', 'tagnet: frame 18000,')
            check_session({name: read(name) for name in [*jobs, 'guest']}, args.natural)
            print('PASS five-minute FFA with three active player seats')
            return
        wait('host', 'tagnet: frame 5400,')
        host = read('host')
        assert 'FFA fallback verified=1' in host
        for seat in (2, 3):
            assert f'dual shot seat={seat} ' in host
        scores = re.findall(r'FFA score frame=(\d+) killer=(\d+) victim=(\d+) kills=(\d+) deaths=(\d+)', host)
        print('Confirmed KOs', scores, flush=True)
        assert len(scores) == 2 and scores[0][1:3] == scores[1][1:3]
        assert scores[0][3:] == ('1','1') and scores[1][3:] == ('2','2')
        for index, at in enumerate(('3601', '5101')):
            expected = f'FFA respawn test: source={at} killer={scores[index][1]} victim={scores[index][2]} enemy=1 hp='
            rows = set()
            for name in ('host','guest','first','second'):
                lines = [line for line in read(name).splitlines() if line.startswith(expected)]
                assert lines and all(int(line.split('hp=')[1].split()[0]) <= 0 for line in lines), (name, lines)
                rows.update(lines)
            assert len(rows) == 1, rows
            print(rows, flush=True)
        wait('host', 'tagnet: frame 7200,')
        assert time.monotonic() - started > 90
        for player in ('first','second'):
            check_board(read(player), scores)
        stop('first')
        stop('second')
        wait('host', 'dual drop seat=2')
        wait('host', 'dual drop seat=3')
        launch('return', 'slot')
        wait('return', 'manual relay: device read seat=')
        wait('host', 'tagnet: frame 9000,')
        check_board(read('return'), scores, initial=2)
        assert not re.search('desync detected|checkpoint feed: REJECT', read('host') + read('guest') + read('return'), re.I)
    finally:
        for _, directory in jobs.values():
            if directory.exists():
                (directory / 'stop.request').touch()
        for name in list(jobs):
            stop(name)
    print('PASS persistent FFA two clients, repeated KOs, empty server and rejoin')


if __name__ == '__main__':
    main()
