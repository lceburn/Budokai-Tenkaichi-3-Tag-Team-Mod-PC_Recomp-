"""Extract real charge readers and read-only animation-buffer lookup for tests."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[2]
items=[("src/battle/btl_tech_b.c","s32 BtlKiBlast_GetCurrentKind("),
       ("src/battle/btl_capi_a.c","f32 BtlCharApi_GetChargeRate("),
       ("port/src/plat_game.c","void *PortGame_FindAnimationBuffer(")]
parts=[]
for path,key in items:
    s=(root/path).read_text();a=s.index(key);b=s.index("\n}",a)+2;parts.append(s[a:b])
Path(sys.argv[1]).write_text("\n".join(parts))
