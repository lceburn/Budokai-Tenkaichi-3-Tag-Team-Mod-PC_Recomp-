"""Wrap all supported fixture inputs in one checked archive. Not join transport."""
import struct
from pathlib import Path
from tag_checkpoint_archive import encode as core_encode,checksum

def encode(base):
    parts=[core_encode(base)]+[Path(str(base)+suffix).read_bytes() for suffix in ('.emitres','.emitbundle','.chargegraph','.control')]
    build,=struct.unpack_from('<Q',parts[0],16)
    stage,actors,tick=struct.unpack_from('<III',parts[0],24)
    total=184+sum(map(len,parts))
    assert total<=48*1024*1024
    result=bytearray(total);result[:8]=b'TCBTTL02'
    struct.pack_into('<IIQIIIII',result,8,total,5,build,stage,actors,tick,511,2)
    at=184
    for i,part in enumerate(parts):
        struct.pack_into('<IIIIQ',result,64+24*i,i+1,len(part),at,0,checksum(part))
        result[at:at+len(part)]=part;at+=len(part)
    return bytes(result)
