"""Exercise real stage local-address readers and codecs in a low-address fixture."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
 out=str(Path(d)/'stage-bind')
 flags=['gcc','-std=gnu11','-g','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all','-ffunction-sections','-fdata-sections','-Wl,--gc-sections']
 subprocess.run(flags+['port/tests/tag_checkpoint_stage_bind.c','port/src/gs/tag_checkpoint_stage_objects.c','port/src/gs/tag_checkpoint_stage_rigid.c','-o',out],cwd=r,check=True)
 subprocess.run([out],cwd=r,check=True)
