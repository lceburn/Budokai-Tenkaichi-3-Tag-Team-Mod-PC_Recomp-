"""Extract the native blink routine; the C fixture supplies minimal typed views."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/bobj_a.c").read_text()
a=s.index("void BtlObjFace_StepBlink(");b=s.index("\n}",a)+2
Path(sys.argv[1]).write_text(s[a:b])
