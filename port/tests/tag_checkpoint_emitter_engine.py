"""Extract native emitter update and emission scheduling, with test-supplied services."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/eft_u_b.c").read_text()
parts=[]
for key in ("void EftPtcl_Emit(","void EftPtcl_Update("):
    a=s.index(key);b=s.index("\n}",a)+2;parts.append(s[a:b])
Path(sys.argv[1]).write_text("\n".join(parts))
