"""Run from the dedicated worktree with the Windows preview built and BT4 data installed."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import uuid


def verify(host, guest):
    schedule = re.findall(r'FFA KO slot=(\d+) body=(\d+) hide=(\d+)', host)
    assert [(slot, ticks) for slot, ticks, _ in schedule] == [('3','0'), ('3','600'), ('3','600')], schedule
    scores = re.findall(r'FFA score frame=(\d+) killer=2 victim=3 kills=(\d+) deaths=(\d+)', host)
    assert [row[1:] for row in scores] == [('1','1'),('2','2'),('3','3')], scores
    for (_, ticks, hide), (ko, _, _) in zip(schedule, scores):
        assert 0 <= int(hide)-int(ko)-int(ticks) <= 12
    for log in (host, guest):
        changes = re.findall(r'FFA vacant actors mask=(\d+) frame=(\d+)', log)
        assert len(changes) == 7 and changes[0][0] == '0', changes
        for (_, _, hide), (mask, start), (clear, end) in zip(schedule, changes[1::2], changes[2::2]):
            assert (mask, clear) == ('8','0')
            assert int(start) == int(hide)+1 and int(end)-int(start) == 600, changes
        voices = re.findall(r'FFA defeat voice actor=3 chara=31 line=42 status=(\d+) frame=(\d+)',log)
        assert len(voices)==2 and all(status=='3' and 45<=int(tick)-int(score[0])<105
                                      for (status,tick),score in zip(voices,scores[1:])), voices
        assert 'desync at' not in log.lower()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--port', default=19375, type=int)
    args = parser.parse_args()
    label = 'ffa-ko-' + uuid.uuid4().hex[:8]
    directory = Path('port/build/tag-online') / label
    print(directory, flush=True)
    cmd = [sys.executable, '-B', '-u', str(Path(__file__).with_name('tag_checkpoint_direct_producer.py')),
           '--data', str(args.data.resolve()), '--independent', '--manual-seat', '--demo-fighter', 'slot',
           '--end', '2400', '--port', str(args.port), '--preview-role', 'host', '--map-id', '2',
           '--label', label, '--starting-bots', 'idle', 'idle', 'idle', 'idle']
    job = subprocess.Popen(cmd, env=dict(os.environ, BT3_FFA_KO_PROBE='2'))
    try:
        for _ in range(320):
            if job.poll() is not None:
                raise RuntimeError(job.returncode)
            files = [directory/'clients'/f'bt4-{role}.log' for role in ('host','guest')]
            logs = [f.read_text(errors='replace') if f.exists() else '' for f in files]
            if all('tagnet: frame 6600,' in log for log in logs):
                verify(*logs)
                break
            time.sleep(1)
        else:
            raise TimeoutError(label)
    finally:
        if directory.exists():
            (directory/'stop.request').touch()
        status = job.wait(timeout=55)
    assert status == 0
    print('PASS one beam KO, two delayed KOs, single scores, matching 600-tick absences')


if __name__ == '__main__':
    main()
