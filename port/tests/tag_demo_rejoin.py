"""Run from Tenkaichi on the Windows demo PC with demo-export.exe built."""
from pathlib import Path
import _winapi, argparse
import sys,tempfile,shutil,subprocess
from tag_demo_library import pack,edit_test_copy
parser=argparse.ArgumentParser()
parser.add_argument('--fighters',choices=('4','10'),default='4')
args=parser.parse_args()
base=Path('port/build/checkpoint-probe')
data=base/'editor-data'
d=Path(tempfile.mkdtemp(prefix='edit-demo-',dir=base)).resolve()
shutil.copytree(data/'mods',d/'mods')
def files(folder):
 for sub in data.glob("native-*"): shutil.copy2(sub,folder)
 for sub in data.iterdir():
  if sub.is_junction(): _winapi.CreateJunction(str(sub.resolve()),str(folder/sub.name))
files(d)
orig=pack(d,0,d,'Slot 01')
e=d/'expected'
shutil.copytree(d/'mods',e/'mods')
files(e)
new=edit_test_copy(e)
subprocess.run([sys.executable,'-B','port/tests/tag_checkpoint_direct_producer.py','--data',data,'--independent','--cold','--fast-prepare','--recent','--rejoin','--original',orig/'selected.wnp','--warrior',new/'selected.wnp','--recipe',new/'selected.wnr','--edit-demo-copy',d,'--fighters',args.fighters,'--port','19358','--end','3600','--third','--label',d.name],check=True)
