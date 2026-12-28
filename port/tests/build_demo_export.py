"""Build in the Windows cross-compiler container from the project root."""
from pathlib import Path
import subprocess
out=Path('port/build/checkpoint-probe')
objects=[]
for name in ('plat_game','plat_warriors','gs/warrior_net_transfer','../third_party/monocypher/monocypher'):
 obj=out/('demo-'+Path(name).name+'.o')
 subprocess.run(['x86_64-w64-mingw32-gcc','-std=gnu99','-O2','-Iport/include','-c','port/src/'+name+'.c','-o',obj],check=True)
 objects.append(obj)
subprocess.run(['x86_64-w64-mingw32-g++','-std=c++17','-O2','-static','port/tests/tag_demo_export.cpp','port/src/gs/warrior_net_pack.cpp',*objects,'-o',out/'demo-export.exe'],check=True)
