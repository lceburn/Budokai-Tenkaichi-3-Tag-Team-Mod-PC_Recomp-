"""Independent audit of delivered rolling batches; no simulation/admission claim."""
import struct
from tag_checkpoint_archive import checksum
from tag_checkpoint_input_tail import inspect as inspect_tail

def inspect_stream(data,snapshot,tail):
    initial=inspect_tail(tail,snapshot)
    snapshot_hash=checksum(snapshot)
    cursor=initial['end'];start=cursor;boundary=initial['boundary'];serial=None
    offset=0;head=0;oldest=0;first_head=None;caught=set();packets=0
    while offset<len(data):
        if len(data)-offset<4:raise ValueError('Truncated feed framing')
        size=struct.unpack_from('<I',data,offset)[0];offset+=4
        if not 112+180<=size<=112+16*180 or size>len(data)-offset:raise ValueError('Invalid feed length')
        p=data[offset:offset+size];offset+=size
        if p[:8]!=b'TCFEED01':raise ValueError('Wrong feed magic')
        total,count=struct.unpack_from('<II',p,8)
        build,assets,epoch,transfer,identity,at_boundary,first,at_oldest,at_head=struct.unpack_from('<9Q',p,16)
        mask,width=struct.unpack_from('<II',p,88);digest,reserved=struct.unpack_from('<QQ',p,96)
        if (total!=size or not 1<=count<=16 or size!=112+count*180 or not transfer or reserved or width!=180 or build!=initial['build'] or assets!=initial['data'] or epoch!=initial['epoch'] or identity!=snapshot_hash or at_boundary!=boundary or mask!=initial['mask']):raise ValueError('Invalid feed context/header')
        if digest!=checksum(p[:96]+p[104:]):raise ValueError('Corrupt feed')
        if serial is None:serial=transfer
        if transfer!=serial or first!=cursor or not boundary<at_oldest<=first<at_head or count>at_head-first or at_head-at_oldest>600 or at_head<head or at_oldest<oldest:raise ValueError('Noncontiguous/stale feed')
        cursor+=count;head=at_head;oldest=at_oldest;packets+=1
        if first_head is None:first_head=head
        if cursor==head:caught.add(head)
    if not packets:raise ValueError('Empty feed')
    return dict(rows=cursor-start,packets=packets,first=start,next=cursor,boundary=boundary,oldest=oldest,head=head,head_advance=head-first_head,caught_heads=len(caught))
