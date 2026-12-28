"""Offline diagnosis of trusted local checkpoint traces. Never a game importer.

Use the link map from the exact executable that produced BOTH RNG traces.
A successful analysis is not a passing battle restore. Frame-tail events absent
because the fixture aborted are reported by phase, not treated as missing effects.
"""
import argparse
import bisect
import collections
import json
import re
import struct
from pathlib import Path

EVENT = re.compile(r"^rng_event frame=(\d+) seq=(\d+) branch=(\d+) kind=(\d+) ordinal=(\d+) phase=(\d+) view=(-?\d+) actor=(-?\d+) caller=([0-9a-f]+) before=([0-9a-f]+) after=([0-9a-f]+) result=([0-9a-f]+)$")

def rng_events(text, frame):
    events = []
    for line in text.splitlines():
        if not line.startswith('rng_event '):
            continue
        match = EVENT.fullmatch(line)
        if not match:
            raise ValueError('Malformed RNG event')
        values = match.groups()
        if int(values[0]) == frame:
            events.append(dict(zip(('frame','seq','branch','kind','ordinal','phase','view','actor','caller','before','after','result'),
                [int(v, 16 if i >= 8 else 10) for i,v in enumerate(values)])))
    if not events:
        raise ValueError('Selected frame has no retained RNG events')
    branch = max(e['branch'] for e in events)
    events = sorted((e for e in events if e['branch'] == branch),key=lambda e:e['seq'])
    # Native ordinals are per RNG kind; wrappers have their own counters.
    # The global sequence still needs to be contiguous within this frame/branch.
    ordinals=collections.defaultdict(list)
    for event in events:ordinals[event['kind']].append(event['ordinal'])
    if any(values != list(range(1,len(values)+1)) for values in ordinals.values()):
        raise ValueError('Selected RNG frame is partial, duplicated, or overwritten')
    if any(b['seq'] != a['seq']+1 for a,b in zip(events,events[1:])):
        raise ValueError('RNG event sequence is not contiguous')
    return events

def symbols(text):
    result = []
    for line in text.splitlines():
        match = re.fullmatch(r'\s+(0x[0-9a-f]+)\s+([A-Za-z_]\w*)\s*',line)
        if match:
            result.append((int(match[1],16),match[2]))
    if not result:
        raise ValueError('No symbols found in executable map')
    return sorted(set(result))

def compare_rng(source, receiver, table, phase=6):
    addresses = [a for a,_ in table]
    def site(event):
        index = bisect.bisect_right(addresses,event['caller'])-1
        if index < 0:
            raise ValueError('Caller is outside the supplied executable map')
        return event['kind'], table[index][1], event['caller']-table[index][0]
    source = [e for e in source if e['phase']==phase]
    receiver = [e for e in receiver if e['phase']==phase]
    left,right = list(map(site,source)),list(map(site,receiver))
    counts_left,counts_right = collections.Counter(left),collections.Counter(right)
    gaps = [dict(kind=k[0],function=k[1],offset=k[2],source=counts_left[k],receiver=counts_right[k])
        for k in sorted(counts_left.keys()|counts_right.keys()) if counts_left[k]!=counts_right[k]]
    at = next((i for i,(a,b) in enumerate(zip(left,right)) if a!=b),min(len(left),len(right)))
    first_state = next((i for i,(a,b) in enumerate(zip(source,receiver))
        if (a['before'],a['after'],a['result'])!=(b['before'],b['after'],b['result'])),None)
    # A gap-only explanation is strong only when the entire remaining sequence
    # matches. Do not hide/relabel unrelated call-site differences.
    missing = {k for k in counts_left if counts_left[k] and not counts_right[k]}
    extra = {k for k in counts_right if counts_right[k] and not counts_left[k]}
    reduced = [k for k in left if k not in missing]
    final_source={e['kind']:e['after'] for e in source};final_receiver={e['kind']:e['after'] for e in receiver}
    return dict(phase=phase,source_events=len(left),receiver_events=len(right),caller_counts=gaps,
        first_caller_difference=at if left!=right else None,first_random_value_difference_at_equal_indices=first_state,
        ending_random_states_match=bool(source and receiver and final_source==final_receiver),
        source_only_functions=sorted({k[1] for k in missing}),receiver_only_functions=sorted({k[1] for k in extra}),
        remaining_ordered_callers_match=not extra and reduced==right,
        matching_callers_do_not_prove_matching_values=True)

def snapshots(text):
    groups=[]
    for line in text.splitlines():
        record=json.loads(line)
        if set(record)!=set(('schema','type','tick','phase','values')) or record['schema']!=1:
            raise ValueError('Unknown effect audit schema')
        if type(record['type']) is not int or not 0<=record['type']<=4 or type(record['tick']) is not int or record['tick']<0 or type(record['phase']) is not int or record['phase'] not in (0,1):
            raise ValueError('Invalid effect audit record tag')
        values=record['values']
        if not isinstance(values,list) or len(values)!=13 or any(type(v) is not int or not 0<=v<=0xffffffff for v in values):
            raise ValueError('Invalid effect audit numeric record')
        if record['type']==0:
            groups.append([record])
        elif not groups or (record['tick'],record['phase'])!=(groups[-1][0]['tick'],groups[-1][0]['phase']):
            raise ValueError('Effect record is outside its snapshot')
        else:
            groups[-1].append(record)
    if not groups:
        raise ValueError('No effect snapshots')
    result={}
    for group in groups:
        header=group[0];v=header['values'];counts=collections.Counter(r['type'] for r in group)
        if not 1<=v[0]<=15 or v[1]>150 or v[2]>32 or v[3]>512 or v[4]>60 or v[5]>500 or v[6]!=1 or v[7]>32:
            raise ValueError('Invalid effect snapshot totals or RNG preservation')
        if (counts[1],counts[3],counts[4])!=(v[1],v[2],v[3]):
            raise ValueError('Incomplete effect snapshot')
        parents={};sprites={};layers=collections.defaultdict(list);links={}
        for record in group[1:]:
            a=record['values'];key=tuple(a[:2]);kind=record['type']
            if a[0]>=v[0]:raise ValueError('Actor outside snapshot roster')
            if kind==1:
                if key in parents:raise ValueError('Duplicate parent')
                parents[key]=a
            elif kind==2:
                link_key=tuple(a[:4])
                if link_key in links or a[2]>1 or a[3]>=40 or a[6]>2:raise ValueError('Invalid or duplicate child link')
                links[link_key]=a
            elif kind==3:
                if key in sprites or a[2]>=32 or a[3]>=32 or a[4]>16:raise ValueError('Invalid or duplicate sprite')
                sprites[key]=a
            elif kind==4:
                layers[key].append(a)
        if any(tuple(a[:2]) not in parents for a in links.values()):raise ValueError('Unbound child link')
        if any(key not in sprites for key in layers):raise ValueError('Unbound animation layer')
        for key,a in sprites.items():
            if sorted(x[2] for x in layers[key])!=list(range(a[4])) or any(x[12]!=1 for x in layers[key]):
                raise ValueError('Missing/duplicate layer or wrong local definition')
        result[(header['tick'],header['phase'])]=dict(summary=v,parents=parents,sprites=sprites,links=links,layers=dict(layers))
    return result

def floating(bits):
    return struct.unpack('<f',struct.pack('<I',bits))[0]

def compare_effects(source,receiver):
    s,r=source['summary'],receiver['summary']
    missing_sprites=[]
    def origins(snapshot, sprite):
        return [link for link in snapshot['links'].values() if link[6]==2 and link[7]==sprite[2] and link[0]==sprite[0]]
    def identity(link):return tuple(link[i] for i in (0,1,2,4,5))
    receiver_origins={identity(link) for sprite in receiver['sprites'].values() for link in origins(receiver,sprite) if link[10]==1}
    for key,a in source['sprites'].items():
        owners=origins(source,a)
        verified=[link for link in owners if link[10]==1]
        missing_sprites.append(dict(actor=a[0],ordinal=a[1],layers=a[4],delay=floating(a[7]),life=floating(a[8]),
            parent_links=[dict(actor=x[0],parent=x[1],bank=x[2],absolute_part=x[3],group=x[4],part=x[5],resources_match=bool(x[10])) for x in owners],
            origin_verified=bool(verified),present_on_receiver=any(identity(link) in receiver_origins for link in verified) if verified else None))
    unresolved=[dict(actor=x[0],parent=x[1],bank=x[2],absolute_part=x[3],group=x[4],part=x[5],expected_family='billboard' if x[4]==16 else 'unclassified',active_task_verified=False) for x in source['links'].values() if x[6]==0]
    return dict(source=dict(parents=s[1],sprites=s[2],layers=s[3],emitters=s[4],particles=s[5]),
        receiver=dict(parents=r[1],sprites=r[2],layers=r[3],emitters=r[4],particles=r[5]),
        missing_parent_keys=[list(k) for k in source['parents'] if k not in receiver['parents']],
        source_sprite_inventory=missing_sprites,unresolved_source_parent_children=unresolved,
        scope='Local charged-effect inventory, not a complete battle graph or restoration proof')

def compare_at_frames(source, receiver, table, source_frame, receiver_frame):
    """Explicitly align separate battle histories; missing frames still reject."""
    if type(source_frame) is not int or type(receiver_frame) is not int or min(source_frame,receiver_frame)<0:
        raise ValueError("Invalid diagnostic frame")
    return compare_rng(rng_events(source,source_frame),rng_events(receiver,receiver_frame),table)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source-rng',type=Path,required=True);p.add_argument('--receiver-rng',type=Path,required=True)
    p.add_argument('--map',type=Path,required=True);p.add_argument('--frame',type=int)
    p.add_argument('--source-frame',type=int);p.add_argument('--receiver-frame',type=int)
    p.add_argument('--source-effects',type=Path);p.add_argument('--receiver-effects',type=Path)
    p.add_argument('--tick',type=int,default=30);p.add_argument('--phase',type=int,choices=(0,1),default=1);p.add_argument('--output',type=Path)
    a=p.parse_args();source=a.source_rng.read_text();receiver=a.receiver_rng.read_text()
    if (a.source_frame is None)!=(a.receiver_frame is None):p.error('Supply both source and receiver frames')
    if a.frame is not None and a.source_frame is not None:p.error('Choose a shared frame or separate source/receiver frames')
    frame=a.frame
    if a.source_frame is None and frame is None:
        match=re.search(r'\bcurrent_frame=(\d+)',receiver.splitlines()[0])
        if not match:p.error('Specify the diagnostic frame explicitly')
        frame=int(match[1])
    source_frame=a.source_frame if a.source_frame is not None else frame
    receiver_frame=a.receiver_frame if a.receiver_frame is not None else frame
    report={'diagnostic_source_frame':source_frame,'diagnostic_receiver_frame':receiver_frame,'analysis_only_not_a_passing_restore':True,
        'rng':compare_at_frames(source,receiver,symbols(a.map.read_text(errors='replace')),source_frame,receiver_frame)}
    if bool(a.source_effects)!=bool(a.receiver_effects):p.error('Supply both effect inventories')
    if a.source_effects:
        source=snapshots(a.source_effects.read_text());receiver=snapshots(a.receiver_effects.read_text())
        report['effects']=compare_effects(source[(a.tick,a.phase)],receiver[(a.tick,a.phase)])
    result=json.dumps(report,indent=2)
    if a.output:a.output.write_text(result+'\n')
    print(result)
if __name__=='__main__':main()
