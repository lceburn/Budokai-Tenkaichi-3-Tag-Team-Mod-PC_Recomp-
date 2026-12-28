"""Compare canonical trusted-local continuation observations. Never a game importer."""
import json
import struct
from pathlib import Path
MAGIC={1:b"TCROST08",2:b"TCCTRL01",3:b"TCRD0001",4:b"TCSO0001",5:b"TCAU0001",6:b"TCTDISC1",7:b"TCRNG001"}
NAMES={1:"fighters",2:"controls",3:"rigid",4:"objects",5:"aura/glow",6:"projectiles",7:"rng"}
def aura_glow_framing(data,actors):
    if len(data)<32 or struct.unpack_from("<I",data,12)[0]!=actors:return False
    a,g=struct.unpack_from("<II",data,16)
    base=64+actors*(1240+50*196+18*164)
    if a not in (base,base+8+actors*(0xea4+100*52)) or g!=32+86*actors+64+actors*(672+70*180) or len(data)!=32+a+g or any(data[24:32]):return False
    left,right=data[32:32+a],data[32+a:]
    return left[:8]==b"TCAU0001" and right[:8]==b"TCGF0002" and struct.unpack_from("<II",left,8)==(a,actors) and struct.unpack_from("<II",right,8)==(g,actors)

def schedule(end,start=121):
    if start not in (31,121) or not ((120 if start==31 else 121)<=end<=1200 or end in (1800,2100,2400,3000,3600,4800)):raise ValueError("Invalid continuation end")
    return {tick for tick in range(start,end+1) if tick<=start+59 or (end==4800 and (3945<=tick<=3970 or 4043<=tick<=4055 or 4223<=tick<=4235 or 4125<=tick<=4150)) or tick%30==0 or tick==end}
def read_stream(path,end,from_tick=None,windows=None):
    p=Path(path).read_bytes()
    if len(p)>(352 if end==4800 else 192 if end==3600 else 160 if end in (2100,2400,3000) else 128 if end==1800 else 96)*1024*1024:raise ValueError("Continuation exceeds bound")
    at=0;next_kind=1;groups={};current={};context=None;group_tick=0
    while at<len(p):
        if len(p)-at<40 or p[at:at+8]!=b"TCTAIL01":raise ValueError("Truncated or unknown record")
        n,kind,tick,actors,build,stage,reserved=struct.unpack_from("<IIIIQII",p,at+8)
        if n<56 or n>4*1024*1024+40 or n>len(p)-at or kind!=next_kind or not 1<=actors<=15 or stage>=65536 or reserved not in (0,1) or tick not in schedule(end,31 if reserved else 121):raise ValueError("Invalid continuation record")
        ctx=(build,stage,actors,reserved)
        if context is None:context=ctx
        if context!=ctx:raise ValueError("Changing continuation context")
        if kind==1:group_tick=tick;current={}
        elif tick!=group_tick:raise ValueError("Mixed tick inside observation")
        data=p[at+40:at+n]
        if data[:8] not in ((MAGIC[kind],b"TCCTRL02",b"TCCTRL03") if kind==2 else (MAGIC[kind],b"TCAV0001") if kind==5 else (MAGIC[kind],)) or (kind!=7 and struct.unpack_from("<I",data,8)[0]!=len(data)) or (kind==7 and len(data)!=2528):raise ValueError("Invalid typed payload")
        if kind==5 and data[:8]==b"TCAV0001" and not aura_glow_framing(data,actors):raise ValueError("Invalid aura/glow framing")
        current[kind]=data;at+=n;next_kind=1 if kind==7 else kind+1
        # Each complete replay supersedes its previous observation. An incomplete
        # last group is rejected, never silently replaced by an earlier pass.
        if kind==7:groups[tick]=current
    required=schedule(end,31 if context and context[3] else 121)
    if windows is not None:
        from tag_checkpoint_observation_windows import select
        if from_tick is not None:raise ValueError("Ambiguous observation selection")
        required=select(required,windows,end);groups={t:g for t,g in groups.items() if t in required}
    if from_tick is not None:
        if type(from_tick) is not int or not min(required)<=from_tick<=end:raise ValueError("Invalid later observation start")
        required={t for t in required if t>=from_tick}
        groups={t:g for t,g in groups.items() if t>=from_tick}
    if next_kind!=1 or set(groups)!=required:raise ValueError("Missing or incomplete observation groups")
    return context,groups

def compare_streams(source,receiver,end,output=None,from_tick=None):
    return compare_observations(read_stream(source,end),read_stream(receiver,end,from_tick),end,output,from_tick)

def compare_observations(source,receiver,end,output=None,from_tick=None):
    """Compare already fully validated read_stream results; no file cache."""
    (a,left),(b,right)=source,receiver
    if from_tick is not None:left={t:g for t,g in left.items() if t>=from_tick}
    if a!=b:raise ValueError("Source/receiver build, map or actor count differs")
    report=dict(match=True,through=end,samples=len(left),groups_per_sample=7,first_tick=min(left),boundary_only=bool(a[3]),build=f"{a[0]:016x}",stage=a[1],actors=a[2],scope="Exact supported canonical observations; not complete arbitrary battle or live join proof")
    for tick in sorted(left):
        for kind in range(1,8):
            x,y=left[tick][kind],right[tick][kind]
            if x==y:continue
            first=next((i for i,(v,w) in enumerate(zip(x,y)) if v!=w),min(len(x),len(y)))
            report.update(match=False,tick=tick,group=NAMES[kind],byte=first,source_bytes=len(x),receiver_bytes=len(y))
            if kind==5:
                from tag_checkpoint_aura_diff import describe
                report['aura_glow_difference']=describe(x,y)
            if kind==1:
                from tag_checkpoint_roster_diff import compare
                report["fighter_difference"]=compare(x,y)
            if output:
                stem=Path(output);stem.with_suffix(".source.bin").write_bytes(x);stem.with_suffix(".receiver.bin").write_bytes(y)
            break
        if not report["match"]:break
    if output:Path(output).write_text(json.dumps(report,indent=2)+"\n")
    return report
