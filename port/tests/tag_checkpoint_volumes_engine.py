"""Extract the real sphere/sphere and sphere/OBB query functions verbatim."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/col_b.c").read_text()
chunks=[]
for name in ("ColSphere_TestSphere","ColSphere_ContactObb"):
 a=s.index("s32 "+name+"(");b=s.index("\n}",a)+2;chunks.append(s[a:b])
Path(sys.argv[1]).write_text("\n".join(chunks))
