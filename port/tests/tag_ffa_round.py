"""Windows integration check for the timed dedicated server round and victory poses.

Run from the dedicated worktree after linking the native build.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import uuid


def verify(log, teams):
    assert 'desync at' not in log.lower()
    assert f'FFA result applied actor=2 teams={teams} ' in log
    expected = sum(1 << i for i in range(10) if i==2 or (teams and i%teams==2%teams))
    assert f'FFA win pose actor=2 action=2 mask={expected} ' in log


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--data', required=True, type=Path)
    parser.add_argument('--port', default=19385, type=int)
    parser.add_argument('--teams', default=5, type=int, choices=(0,2,3,4,5))
    args = parser.parse_args()
    label = 'round-' + uuid.uuid4().hex[:8]
    directory = Path('port/build/tag-online') / label
    print(label, flush=True)
    cmd = [sys.executable, '-B', '-u', str(Path(__file__).with_name('tag_checkpoint_direct_producer.py')),
           '--data', str(args.data.resolve()), '--independent', '--manual-seat', '--demo-fighter', 'slot',
           '--end', '2400', '--port', str(args.port), '--preview-role', 'host', '--map-id', '2',
           '--label', label, '--fighters', '10', '--starting-bots', *(['idle']*10)]
    env = dict(os.environ, BT3_FFA_KO_PROBE='1', FFA_RULES=f'{args.teams},1,1'+',0'*10)
    process = subprocess.Popen(cmd, env=env)
    try:
        assert process.wait(timeout=240)==0
    finally:
        if process.poll() is None:
            (directory/'stop.request').touch()
            process.wait(timeout=55)
    assert (directory/'map.request').read_bytes()==bytes([2])
    for role in ('guest','host'):
        log = (directory/'clients'/f'bt4-{role}.log').read_text(errors='replace')
        verify(log, args.teams)
    assert log.count('FFA score frame=')==1
    credit = 2%args.teams+1 if args.teams else 0
    assert f'FFA round won actor=2 team={credit} score=1 ' in log
    print('PASS confirmed score, native winner poses and same-map restart')


if __name__=='__main__':
    main()
