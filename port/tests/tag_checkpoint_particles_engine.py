"""Extract the real particle allocation/unlink/free routines, without task/render stubs."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/eft_u_b.c").read_text()
parts=[]
for key in ("EftUPtcl *EftPtcl_AllocPtcl(","void EftPtcl_UnlinkPtcl(","void EftPtcl_FreePtcls(","void EftPtcl_StepPtcls("):
    a=s.index(key);b=s.index("\n}",a)+2;parts.append(s[a:b])
t=(Path(__file__).resolve().parents[2]/"src/battle/eft_a.c").read_text()
a=t.index("f32 EftMath_WrapAngle(");b=t.index("\n}",a)+2
Path(sys.argv[1]).write_text(t[a:b]+"\n"+"\n".join(parts))
