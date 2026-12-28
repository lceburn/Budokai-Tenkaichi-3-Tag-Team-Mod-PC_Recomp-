"""Read-only diagnosis of trusted TCROST08 fixture outputs, never an importer."""
import argparse
import json
import re
import struct
from pathlib import Path

def u32(p,at):
    if at<0 or at+4>len(p):raise ValueError("Truncated roster word")
    return struct.unpack_from("<I",p,at)[0]

def packet(p):
    if len(p)<32 or p[:8]!=b"TCROST08" or u32(p,8)!=len(p) or u32(p,24)!=8 or u32(p,28):raise ValueError("Unknown roster packet")
    count,end,contacts=u32(p,12),u32(p,16),u32(p,20)
    if not 1<=count<=15 or not 32<=end<=len(p) or contacts!=len(p)-end:raise ValueError("Invalid roster bounds")
    actors=[];at=32
    for actor in range(count):
        if at+32>end or u32(p,at)!=actor:raise ValueError("Invalid actor header")
        size=u32(p,at+24);stop=at+size;sections={};pos=at+32
        if size<32 or stop>end:raise ValueError("Invalid actor bounds")
        for name in ("core","action","flags","body","ground","volumes","cut","blink","look","animation","pose"):
            tags={"core":b"TCFC0001","action":b"TCAC0004","flags":b"TCFL0001","body":b"TCBODY02","ground":b"TCGRND01","volumes":b"TCVOL001","cut":b"TCCUT001","blink":b"TCBLNK01","look":b"TCLOOK01","animation":b"TCANI001","pose":b"TCPOSE01"}
            v3=name=="core" and p[pos:pos+8]==b"TCFC0003"
            v2=name=="core" and p[pos:pos+8]==b"TCFC0002"
            if not v3 and not v2 and p[pos:pos+8]!=tags[name]:raise ValueError("Unknown typed section")
            n=(1372 if v3 else 1364 if v2 else 648) if name=="core" else u32(p,pos+8)
            if n<16 or pos+n>stop:raise ValueError("Invalid section bounds")
            sections[name]=(pos,p[pos:pos+n]);pos+=n
        if pos!=stop:raise ValueError("Actor sections do not fill record")
        actors.append(sections);at=stop
    if at!=end:raise ValueError("Actor group does not fill roster")
    return actors,(end,p[end:])

def describe(name,offset):
    if name=="action" and 120<=offset<176:
        lanes=(0,1,2,3,4,6,12,13,14,15,16,17,18,19);lane=lanes[(offset-120)//4]
        return dict(field="action scratch",lane=lane,native_offset=hex(0x3d0+lane*4))
    if name=="core" and 1364<=offset<1372:
        return dict(field="requested animation" if offset<1368 else "animation blend",native_offset=hex((0x978 if offset<1368 else 0x984)+offset%4))
    if name=="core" and 648<=offset<1364:
        return dict(field="input history",native_offset=hex(0x5fc+offset-648 if offset<1356 else 0x940+offset-1356))
    if name=="core" and 32<=offset<648:
        word=(offset-32)//4
        if word==114:return dict(field="gameplay camera yaw",native_offset="0x4a0")
        return dict(field="fighter core word",word=word)
    return dict(field=name,section_byte=offset)

def audit(text):
    rows={}
    pattern=r"checkpoint history audit: role=(?:import|export) tick=30 phase=1 actor=(\d+) target=(\d+) memberA0=(\d+) flag3=(\d+) flagB1=(\d+)"
    for match in re.finditer(pattern,text):
        actor,*v=map(int,match.groups());rows[actor]=dict(zip(("target","memberA0","flag3","flagB1"),v))
    return rows

def compare(source,receiver,source_log=None,receiver_log=None):
    left,lc=packet(source);right,rc=packet(receiver)
    if len(left)!=len(right):raise ValueError("Actor counts differ")
    result={"analysis_only_not_a_passing_restore":True,"packets_match":source==receiver,"actors":[]}
    for actor,(a,b) in enumerate(zip(left,right)):
        changes=[]
        for name in a:
            offset,x=a[name];_,y=b[name]
            if x==y:continue
            first=next((i for i,(l,r) in enumerate(zip(x,y)) if l!=r),min(len(x),len(y)))
            word=(first//4)*4
            row=dict(section=name,source_packet_byte=offset+first,first_section_byte=first,source_bytes=len(x),receiver_bytes=len(y),different_bytes=sum(l!=r for l,r in zip(x,y))+abs(len(x)-len(y)),description=describe(name,first))
            if word+4<=min(len(x),len(y)):row.update(source_word=u32(x,word),receiver_word=u32(y,word))
            changes.append(row)
        if changes:result["actors"].append(dict(actor=actor,changes=changes))
    result["contacts_match"]=lc[1]==rc[1]
    if source_log is not None and receiver_log is not None:
        a,b=audit(source_log),audit(receiver_log)
        if set(a)!=set(range(len(left))) or set(b)!=set(range(len(right))):raise ValueError("Missing tick-30 after-apply audit rows")
        result["runtime_audit_differences"]=[dict(actor=i,source=a[i],receiver=b[i]) for i in a if a[i]!=b[i]]
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source-trace",type=Path,required=True);p.add_argument("--receiver-packet",type=Path,required=True)
    p.add_argument("--step",type=int,choices=range(10),default=1)
    p.add_argument("--source-log",type=Path);p.add_argument("--receiver-log",type=Path);p.add_argument("--output",type=Path)
    a=p.parse_args();trace=a.source_trace.read_bytes()
    if len(trace)<112 or trace[:8]!=b"TCRF0002" or u32(trace,8)!=len(trace) or u32(trace,12)!=10:raise ValueError("Invalid source trace")
    at,n=u32(trace,32+a.step*8),u32(trace,36+a.step*8)
    if at<112 or n>len(trace)-at:raise ValueError("Invalid trace section")
    if bool(a.source_log)!=bool(a.receiver_log):p.error("Supply both audit logs")
    report=compare(trace[at:at+n],a.receiver_packet.read_bytes(),a.source_log.read_text(errors="replace") if a.source_log else None,a.receiver_log.read_text(errors="replace") if a.receiver_log else None)
    text=json.dumps(report,indent=2)+"\n"
    if a.output:a.output.write_text(text)
    print(text)
if __name__=="__main__":main()
