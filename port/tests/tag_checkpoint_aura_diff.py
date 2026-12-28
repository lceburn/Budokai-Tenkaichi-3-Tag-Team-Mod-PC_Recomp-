"""Locate the first aura/glow mismatch without excluding any compared bytes."""
import struct

def describe(left,right):
 if len(left)!=len(right) or left[:8]!=b'TCAV0001' or right[:8]!=b'TCAV0001':return None
 actors,aura,glow=struct.unpack_from('<III',left,12)
 if not 1<=actors<=15 or right[12:24]!=left[12:24] or len(left)!=32+aura+glow:return None
 differences=[i for i,(a,b) in enumerate(zip(left,right)) if a!=b]
 if not differences:return None
 at=differences[0];start=32+aura+32+68*actors;relative=at-start
 if not 0<=relative<18*actors:return dict(section='aura/glow',byte=at)
 actor,request=divmod(relative,18);previous=request>=9;slot=request%9
 return dict(section='fighter effect requests',actor=actor,history='previous' if previous else 'current',byte_in_requests=slot,native_offset=hex(0x1262+request),source=left[at],receiver=right[at],different_effect_bits=[slot*8+b for b in range(8) if (left[at]^right[at])&(1<<b)],total_differing_bytes=len(differences))
