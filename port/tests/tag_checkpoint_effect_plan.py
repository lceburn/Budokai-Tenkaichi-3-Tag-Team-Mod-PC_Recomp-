from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'effects'
 sources=['effect_plan','impact_pool','impact','charge_graph','emitter_bundle','emitter','particles','rng']
 subprocess.run(['gcc','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined','-fno-sanitize-recover=all','port/tests/tag_checkpoint_effect_plan.c']+['port/src/gs/tag_checkpoint_'+s+'.c' for s in sources]+['-o',str(p)],cwd=r,check=True)
 subprocess.run([str(p)],check=True)
