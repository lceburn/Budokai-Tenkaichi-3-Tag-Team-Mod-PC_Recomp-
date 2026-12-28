"""Resolve local task-inventory class addresses using the SAME build's link map."""
import argparse,json,re
from pathlib import Path
def report(log,mapfile):
    if Path(log).stat().st_size>8*1024*1024:raise ValueError('Inventory log exceeds bound')
    names={int(a,16):n for a,n in re.findall(r'^\s*(0x[0-9a-fA-F]+)\s+(\w+)\s*$',Path(mapfile).read_text(errors='replace'),re.M)}
    text=Path(log).read_text(errors='replace')
    summaries=[tuple(map(int,m)) for m in re.findall(r'checkpoint task inventory: PASS frame=(\d+) lists=(\d+) tasks=(\d+) groups=(\d+) rng_unchanged=1',text)]
    if 'checkpoint task inventory: REJECT' in text or not summaries:raise ValueError('Incomplete or rejected inventory')
    if len(summaries)>64 or any(a[0]>=b[0] for a,b in zip(summaries,summaries[1:])):raise ValueError('Unexpected sample order/budget')
    rows={t[0]:[] for t in summaries};classes={}
    for frame,layer,depth,cls,parent,child,bits,count in re.findall(r'checkpoint task class: frame=(\d+) layer=(\d+) depth=(\d+) class=([0-9a-f]+) parent=([0-9a-f]+) child=(\d+) bits=(\d+) count=(\d+)',text):
        frame,layer,depth,child,bits,count=map(int,(frame,layer,depth,child,bits,count));key=int(cls,16)
        if frame not in rows:raise ValueError('Class row outside sample')
        rows[frame].append((key,count));c=classes.setdefault(key,dict(address=cls,name=names.get(key,'UNRESOLVED'),layers=set(),depths=set(),parents=set(),frames=set(),child_states=set()))
        c['layers'].add(layer);c['depths'].add(depth);c['parents'].add(names.get(int(parent,16),parent));c['frames'].add(frame);c['child_states'].add(child)
    for frame,lists,tasks,groups in summaries:
        if len(rows[frame])!=groups or sum(n for _,n in rows[frame])!=tasks:raise ValueError('Missing class groups or tasks')
    coverage=[(int(f),int(n)) for f,n in re.findall(r'checkpoint task inventory: PASS frame=(\d+)[^\n]*unsupported_live=(\d+) coverage_complete=0',text)]
    if coverage and {f for f,_ in coverage}!=set(rows):raise ValueError('Missing coverage markers')
    baseline={key for key,_ in rows[summaries[0][0]]};result=[]
    for key,c in sorted(classes.items()):
        c['max_tasks']=max(sum(n for k,n in a if k==key) for a in rows.values())
        for field in ('layers','depths','parents','frames','child_states'):c[field]=sorted(c[field])
        c['appeared_after_opening']=key not in baseline;result.append(c)
    return dict(coverage_complete=False,known_blocked_samples=sum(n>0 for _,n in coverage) if coverage else None,max_known_unsupported=max((n for _,n in coverage),default=0) if coverage else None,samples=len(summaries),first_frame=summaries[0][0],last_frame=summaries[-1][0],max_lists=max(t[1] for t in summaries),max_tasks=max(t[2] for t in summaries),classes=result,scope='Read-only local effect-scene inventory. Class presence does not prove checkpoint coverage. Link map must match executable.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('log');p.add_argument('map');p.add_argument('output');a=p.parse_args();data=report(a.log,a.map);Path(a.output).write_text(json.dumps(data,indent=2)+'\n');print('PASS inventory report',data['samples'],'samples,',len(data['classes']),'classes, peak',data['max_tasks'],'tasks')
