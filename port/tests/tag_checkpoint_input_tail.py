"""Inspect the trusted-local input-tail artifact, not a room transport decoder."""
import struct
from tag_checkpoint_archive import checksum

def inspect(data,snapshot):
    if len(data)<96 or len(data)>96+600*180 or data[:8]!=b'TCLTAIL1':raise ValueError('Invalid input-tail framing')
    size,count=struct.unpack_from('<II',data,8)
    build,assets,epoch,boundary,identity=struct.unpack_from('<QQQQQ',data,16)
    mask,width=struct.unpack_from('<II',data,56)
    first,end,digest,reserved=struct.unpack_from('<QQQQ',data,64)
    if size!=len(data) or not 1<=count<=600 or size!=96+count*180 or not build or not assets or not epoch or not mask or mask>>10 or width!=180 or reserved or first!=boundary+1 or end!=first+count or end>2**64-1:raise ValueError('Invalid input-tail bounds/context')
    if len(snapshot)<280 or snapshot[:8]!=b'TCBND001' or struct.unpack_from('<II',snapshot,8)!=(len(snapshot),9) or build!=struct.unpack_from('<Q',snapshot,16)[0] or identity!=checksum(snapshot):raise ValueError('Wrong snapshot')
    if digest!=checksum(data[:80]+data[88:]):raise ValueError('Invalid input-tail checksum')
    return dict(count=count,build=build,data=assets,epoch=epoch,boundary=boundary,mask=mask,first=first,end=end)
