"""Validate captured core with a synthetic impact at one declared boundary.
Requires an existing controlled-test .boundary fixture; never uses player data.
"""
from pathlib import Path
import argparse,subprocess,tempfile,os
r=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('fixture',type=Path);a=p.parse_args()
sources=[str(s.relative_to(r)) for s in sorted((r/'port/src/gs').glob('tag_checkpoint_*.c'))
         if not any(x in s.name for x in ('probe','combined_input','disc_restore'))]
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'battle-plan'
    subprocess.run(['gcc','-no-pie','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',
                    'port/tests/tag_checkpoint_whole_scope.c',*sources,'-o',str(exe)],cwd=r,check=True)
    packet=Path(d)/'whole.packet'
    env=dict(os.environ,TC_WHOLE_PACKET_OUT=str(packet))
    sender=subprocess.run([str(exe),str(a.fixture.resolve())],cwd=r,env=env,check=True,text=True,stdout=subprocess.PIPE)
    print(sender.stdout,end='')
    stamps=[line.split()[1:] for line in sender.stdout.splitlines() if line.startswith('PACKET_STAMP ')]
    assert len(stamps)==1
    # Receiver has no capture scope or source process memory; context is supplied separately.
    subprocess.run([str(exe),'--receive',str(packet),*stamps[0]],cwd=r,check=True)
