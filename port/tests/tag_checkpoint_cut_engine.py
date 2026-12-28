"""Extract native cut ownership/end functions without replacing their logic."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/btl_char_cam_modes.c").read_text()
chunks=[]
for signature in ("void ChrCam_EndCut(","s32 ChrCam_IsCutActive("):
 a=s.index(signature);b=s.index("\n}",a)+2;chunks.append(s[a:b])
Path(sys.argv[1]).write_text("\n".join(chunks))
