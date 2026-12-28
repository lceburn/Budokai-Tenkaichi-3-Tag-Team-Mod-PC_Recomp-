"""Validate captured core with a synthetic impact at one declared boundary.
Requires an existing controlled-test .boundary fixture; never uses player data.
"""
from pathlib import Path
import argparse,subprocess,tempfile
r=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('fixture',type=Path);a=p.parse_args()
sources=[str(s.relative_to(r)) for s in sorted((r/'port/src/gs').glob('tag_checkpoint_*.c'))
         if not any(x in s.name for x in ('probe','combined_input','disc_restore'))]
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'battle-plan'
    subprocess.run(['gcc','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections','-Wl,--gc-sections',
                    'port/tests/tag_checkpoint_battle_plan.c',*sources,'-o',str(exe)],cwd=r,check=True)
    subprocess.run([str(exe),str(a.fixture.resolve())],cwd=r,check=True)
