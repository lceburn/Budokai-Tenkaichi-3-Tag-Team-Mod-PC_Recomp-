"""Package one prepared boundary. Runtime C performs full schema validation."""
import struct
from tag_checkpoint_archive import checksum
LIMIT=48*1024*1024

def parts(data,magic,count):
    if len(data)>LIMIT or len(data)<64+24*count or data[:8]!=magic or struct.unpack_from('<II',data,8)!=(len(data),count):raise ValueError('Invalid archive framing')
    result=[];at=64+24*count
    for i in range(count):
        kind,n,offset,reserved,digest=struct.unpack_from('<IIIIQ',data,64+24*i)
        if kind!=i+1 or offset!=at or reserved or n>len(data)-at:raise ValueError('Invalid section framing')
        value=data[at:at+n]
        if checksum(value)!=digest:raise ValueError('Invalid section checksum')
        result.append(value);at+=n
    if at!=len(data):raise ValueError('Trailing archive data')
    return result

def encode(data):
    outer=parts(data,b'TCBTTL02',5);core=parts(outer[0],b'TCCOMB01',5)
    if data[16:36]!=outer[0][16:36]:raise ValueError('Changing boundary context')
    raw=[core[0][32:32+struct.unpack_from('<I',core[0],24)[0]]]
    for section in core[1:4]:
        n=struct.unpack_from('<I',section,8)[0];raw.append(section[24:24+n])
    start,n=struct.unpack_from('<II',core[4],32);raw.append(core[4][start:start+n]);raw+=outer[1:]
    total=280+sum(map(len,raw))
    if any(len(x)<32 for x in raw) or total>LIMIT:raise ValueError('Invalid boundary size')
    out=bytearray(total);out[:8]=b'TCBND001';struct.pack_into('<II',out,8,total,9);out[16:36]=data[16:36];struct.pack_into('<II',out,36,511,1)
    at=280
    for i,value in enumerate(raw):
        struct.pack_into('<IIIIQ',out,64+24*i,i+1,len(value),at,0,checksum(value));out[at:at+len(value)]=value;at+=len(value)
    return bytes(out)
