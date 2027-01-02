"""Exercise movement against the last bot before, during and after its fall."""
import argparse
from pathlib import Path
import os
import re
import subprocess
import sys
import time
import uuid


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--port', type=int, default=19474)
    parser.add_argument('--human', action='store_true', help='Use a second network player instead of the last bot')
    args = parser.parse_args()
    label = 'ko-motion-' + uuid.uuid4().hex[:8]
    jobs = []

    def launch(role):
        name = label + '-' + role
        folder = Path('port/build/tag-online') / name
        cmd = [sys.executable, '-B', '-u', str(Path(__file__).with_name('tag_checkpoint_direct_producer.py')),
               '--data', str(args.data.resolve()), '--independent', '--manual-seat', '--demo-fighter',
               'edited' if role == 'target' else 'slot', '--end', '2400', '--port', str(args.port),
               '--preview-role', 'host' if role == 'host' else 'player', '--map-id', '2', '--label', name]
        if role == 'host':
            cmd.append('--starting-bots')
        elif role == 'survivor':
            cmd.append('--motion-probe')
        job = subprocess.Popen(cmd, env=dict(os.environ, BT3_FFA_KO_PROBE='1', FFA_RULES='0,0,1'+',0'*10))
        jobs.append((folder, job))
        return folder

    def read(folder, role):
        path = folder / 'clients' / f'bt4-{role}.log'
        return path.read_text(errors='replace') if path.exists() else ''

    def wait(marker):
        for _ in range(360):
            if marker in read(host, 'host'):
                return
            if any(job.poll() is not None for _, job in jobs):
                break
            time.sleep(.5)
        raise RuntimeError((label, marker))

    try:
        host = launch('host')
        wait('PUBLISHED serial=1')
        player = launch('survivor')
        wait('dual offer seat=2')
        if args.human:
            launch('target')
        else:
            wait('tagnet: frame 3000,')
            # Only slot 3 is occupied by a bot. No other target can take over.
            tmp = host / 'motion.tmp'
            tmp.write_bytes(bytes([8, 0, 3]))
            tmp.replace(host / 'bots.bin')
        wait('FFA KO slot=3 body=600')
        wait('tagnet: frame 4800,')
        log = read(player, 'watch0')
        assert 'FFA defeat voice actor=3' in log
        assert 'desync at' not in (read(host, 'host') + read(host, 'guest') + log).lower()
        # Use the receiver's own clock. Mask 11 also occurs before the opponent joins.
        hide = int(re.findall(r'FFA vacant actors mask=11 frame=(\d+)', log)[-1])
        poses = [tuple(map(int, row)) for row in re.findall(
            r'relay pose frame=(\d+) action=\d+ x=(-?\d+) z=(-?\d+)', log)]
        counts = [len({(x, z) for t, x, z in poses if start <= t-hide < end})
                  for start, end in [(-1150, -600), (-550, -50), (50, 550)]]
        assert min(counts) > 10, (label, counts)
        print('PASS distinct positions before KO, during fall and during absence', counts)
    finally:
        for folder, job in reversed(jobs):
            if job.poll() is None and folder.exists():
                (folder/'stop.request').touch()
        for _, job in reversed(jobs):
            job.wait(timeout=55)
    assert all(job.returncode == 0 for _, job in jobs)


if __name__ == '__main__':
    main()
