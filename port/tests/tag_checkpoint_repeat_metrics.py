"""Compare completed stock replacement runs on a common host frame window."""
import argparse
import json
from pathlib import Path
import re


def measure(folder):
    report = json.loads((folder / 'direct-verification.json').read_text())
    cmd = json.loads((folder / 'command.json').read_text())
    runtime = (folder / 'runtime.log').read_text(errors='replace')
    host = (folder / 'clients/bt4-host.log').read_text(errors='replace')
    assert report['passed'] and report['first_states']['match'] and report['first_effects']['match']
    assert 'PASS: room clients completed' in runtime and '--repeat-seat' in cmd
    actors = report['first_states']['actors']
    offset = int(cmd[cmd.index('--repeat-at') + 1])
    interval = int(re.search(r'BT3_CHECKPOINT_PERIODIC_INTERVAL=(\d+)', ' '.join(cmd))[1])
    joins = [float(x) for x in re.findall(r'spawn to first applied fire seat=\d+ seconds=([\d.]+)', runtime)]
    assert len(joins) == 2
    receiver = (folder / 'clients/bt4-watch0.log').read_text(errors='replace')
    replay = re.search(r'checkpoint presentation: CATCHUP gap=(\d+)(.*?)adaptive seat: proof', receiver, re.S)
    bind = re.search(r'checkpoint whole fresh bind: PASS .*?local_frame=(\d+)', receiver)
    phases = []
    milestones = ('checkpoint wire clock: PASS', 'checkpoint whole fresh bind: PASS',
                  'adaptive seat: proof', 'dual control seat=')
    times = [re.findall(r'^Replacement '+re.escape(key)+r' seconds=([\d.]+)', runtime, re.M)
             for key in milestones]
    if all(len(t)==2 for t in times):
        for i, fire in enumerate(joins):
            points = [0.0] + [float(t[i]) for t in times] + [fire]
            assert points == sorted(points), points
            phases.append(dict(zip(('startup_wire','prepare_restore','catchup_proof','control','first_fire'),
                                   (round(b-a,3) for a,b in zip(points,points[1:])))))
    cpu, wall = map(float, re.search(r'CPU host\s+([\d.]+) s of processor time in ([\d.]+) s', runtime).groups())
    rows = re.findall(r'tagnet: frame (\d+), .*? in (\d+) ms: rollbacks (\d+), .*?waited (\d+) ms', host)
    rows = [tuple(map(int, row)) for row in rows if 1200 <= int(row[0]) <= 7200]
    assert [r[0] for r in rows] == list(range(1200, 7201, 600))
    pubs = re.findall(r'checkpoint fresh wire: PUBLISHED serial=\d+ boundary=(\d+)', host)
    return dict(label=folder.name, actors=actors, offset=offset, build=report['first_states']['build'],
                interval=interval, through=report['through'], fire_seconds=joins,
                prepare_frames=int(bind[1]) if bind else None,
                warmup_preflights=receiver[:bind.start()].count('whole battle preflight:') if bind else None,
                initial_gap=int(replay[1]) if replay else None,
                replay_preflights=replay[2].count('whole battle preflight:') if replay else None,
                entry_tick=report['entry_tick'], replay_frames=report.get('replayed'), phase_seconds=phases,
                cpu_seconds=cpu, elapsed_seconds=wall, average_cpu_cores=round(cpu/wall, 3),
                frames_per_second=round(6600000/sum(r[1] for r in rows), 2),
                rollbacks=sum(r[2] for r in rows), waited_ms=sum(r[3] for r in rows),
                checkpoints=sum(600 < int(t) <= 7200 for t in pubs))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('runs', nargs='+', type=Path)
    results = [measure(folder) for folder in parser.parse_args().runs]
    for key in ('actors', 'offset', 'build', 'through'):
        assert len({row[key] for row in results}) == 1, key
    print(json.dumps(results, indent=2))
