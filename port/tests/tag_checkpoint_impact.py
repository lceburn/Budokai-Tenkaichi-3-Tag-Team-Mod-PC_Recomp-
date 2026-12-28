from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'impact'
 subprocess.run(['gcc','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined','-fno-sanitize-recover=all','port/tests/tag_checkpoint_impact.c','port/src/gs/tag_checkpoint_impact.c','-o',str(p)],cwd=r,check=True)
 subprocess.run([str(p)],check=True)
