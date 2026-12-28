"""Extract the native held-disc algorithms verbatim for standalone tests.

Flight, rendering and task construction are outside this test. The test provides
only a vector copy and an observable fallback when no releasable disc exists.
"""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[2]
source = (root / "src/battle/eft_p.c").read_text()
names = ("EftDiscMgr_Unlink", "EftDisc_SetHeldAtk", "EftDiscMgr_PushHeld",
         "EftDiscMgr_PopHeld", "EftDiscMgr_AllocNode", "EftDisc_Throw")
functions = []
for name in names:
    match = re.search(r"(?m)^(?:static\s+)?(?:void|s32|EftDiscNode\s*\*)\s*" + name + r"\(", source)
    assert match, name
    opening = source.index("{", match.start())
    depth = 1
    end = opening + 1
    while depth:
        assert end < len(source), name
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    functions.append(source[match.start():end])
Path(sys.argv[1]).write_text(
    '#include <stddef.h>\n#include "battle/eft_p.h"\nvoid Vec4_Copy(void *,const void *);\n'
    + "\n\n".join(functions)
    + '\nvoid CheckpointQueue_TestUnlink(int owner,EftPTask *task){EftDiscMgr_Unlink(owner,task);}\n'
)
