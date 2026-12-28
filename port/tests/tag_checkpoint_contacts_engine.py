"""Extract the verbatim native contact functions for standalone C tests.

The full effect-detection translation unit requires the game. These three
functions only depend on integer types and the real fighter-capacity constant.
No test reimplementation or mocked contact behavior is substituted.
"""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[2]
source = (root / "src/battle/eft_det_a.c").read_text()
start = source.index("#ifdef PORT\nstatic u32 tagContacts[")
end = source.index("#endif", start) + len("#endif")
block = source[start:end]
assert all(name in block for name in ("TagContact_Clear", "TagContact_Record", "TagContact_Has"))
assert "TagContact_CheckpointProbe" not in block
Path(sys.argv[1]).write_text(
    '#include <stdint.h>\n#include "battle/tag_capacity.h"\n'
    'typedef int32_t s32; typedef uint32_t u32;\n'
    '#define PORT 1\n#define PORT_FIGHTER_CAPACITY TAG_ACTOR_CAPACITY\n'
    + block + "\n"
)
