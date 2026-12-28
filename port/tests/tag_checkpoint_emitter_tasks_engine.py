"""Real task-list insertion/init/removal, with diagnostics omitted by ED()."""
from pathlib import Path
import sys
s=(Path(__file__).resolve().parents[2]/"src/battle/eft_ae.c").read_text()
parts=[]
for key in ("void BtlTask_Init(","BtlTask *BtlTaskList_AddFirst(","BtlTask *BtlTask_AddAfter(","BtlTask *BtlTaskList_AddTail(","void BtlTask_Kill("):
    # Ignore forward declarations; the function body follows the signature.
    a=s.index(key)
    while s.find(";",a)<s.find("{",a):a=s.index(key,a+len(key))
    b=s.index("\n}",a)+2;parts.append(s[a:b])
Path(sys.argv[1]).write_text("\n".join(parts))
