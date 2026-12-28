"""Extract native head offset smoothing; the fixture supplies vector services."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/btl_char_ctl_c.c").read_text()
a=s.index("void BtlChar_UpdateLookOffset(");b=s.index("\n}",a)+2
Path(sys.argv[1]).write_text(s[a:b])
