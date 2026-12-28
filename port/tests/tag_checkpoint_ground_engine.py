"""Extract the real landing/impact routine; tests supply controlled services."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[2]
s=(root/"src/battle/btl_char_coll_b.c").read_text()
a=s.index("void BtlColl_UpdateGround(")
b=s.index("/* Begin-frame reset",a)
Path(sys.argv[1]).write_text(s[a:b])
