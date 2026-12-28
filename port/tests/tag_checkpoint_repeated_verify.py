"""Repeated native recovery transactions and comparison windows on the same socket."""
import json,re,struct
from pathlib import Path
def verify(out):
 out=Path(out);report=json.loads((out/'observer-verification.json').read_text());n=report.get('recovery_target',2);streaming=report.get('streaming_recovery',False);assert (n>=3 if streaming else n==2)
 logs=out.with_name(out.name+'-export');host=(logs/'bt4-host.log').read_text(errors='replace');fresh=(logs/'bt4-watch1.log').read_text(errors='replace')
 loads=[tuple(map(int,x)) for x in re.findall(r'checkpoint whole fresh load: PASS source_frame=(\d+) local_frame=(\d+)',fresh)]
 holds=[tuple(map(int,x)) for x in re.findall(r'checkpoint pressure: HOLD tick=(\d+) read=(\d+) cached_next=(\d+) oldest=(\d+) head=(\d+) age_ms=(\d+)',fresh)]
 ticks=list(map(int,re.findall(r'checkpoint whole fresh bind: PASS source_tick=(\d+)',fresh)))[::2]
 stages=[tuple(map(int,x)) for x in re.findall(r'checkpoint mid refresh: STAGED serial=(\d+) boundary=(\d+)',fresh)]
 done=[tuple(map(int,x)) for x in re.findall(r'checkpoint repeated recovery: PASS ordinal=(\d+) serial=(\d+) local=(\d+) boundary=(\d+)',fresh)]
 expired=[tuple(map(int,x)) for x in re.findall(r'checkpoint refresh: EXPIRED peer=10 missing=(\d+) oldest=(\d+) head=(\d+)',host)]
 world_reads=list(map(int,re.findall(r'checkpoint mid refresh: STAGED serial=\d+ boundary=\d+ world_read=(\d+)',fresh)));assert len(world_reads)==n
 assert len(loads)==n+1 and len(holds)==len(stages)==len(done)==len(expired)==n and len(ticks)==n+1 and ticks[0]==report.get('entry_source_tick',87) and all(a<b for a,b in zip(ticks,ticks[1:])) and ticks[-1]<=report["through"]
 pubs={int(a):(int(b),int(c)) for a,b,c in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',host)}
 assert 2<stages[0][0] and all(a[0]<b[0] for a,b in zip(stages,stages[1:]))
 for i,(serial,boundary) in enumerate(stages):assert (boundary,ticks[i+1])==pubs[serial] and boundary==loads[i+1][0]
 assert host.count('checkpoint observer: ACCEPT role=10')==2 and fresh.count('checkpoint wire: RECEIVE PASS')==n+1
 assert fresh.count('checkpoint mid binding undo: PASS')==n and fresh.count('old replay checksum retained until native transaction')==n
 assert fresh.count('checkpoint whole render queue: PASS')==n+1 and 'checkpoint repeated recovery: FAIL' not in fresh
 anchor=report.get('initial_anchor',31);anchors=[anchor]
 for i,(hold,stage,commit,expiry) in enumerate(zip(holds,stages,done,expired)):
  tick,read,cached,old,head,age=hold;missing,oldest,live=expiry
  assert read>loads[i][0] and head-read-1>=480 and cached-read-1>=8 and cached<=head and head-old<=600 and age<=1000
  assert missing<oldest<=live and stage[1]>=world_reads[i]>=read and world_reads[i]<missing and missing<stage[1]+257
  assert ("boundary="+str(stage[1])+" count=256") in host
  next_anchor=anchor+tick-ticks[i]+1;assert loads[i+1][1]-loads[i][1]==2*(next_anchor-anchor)
  assert ('source_tick='+str(ticks[i+1])+' local_anchor='+str(next_anchor)) in fresh
  assert commit==(i+1,stage[0],loads[i+1][1],stage[1]);anchor=next_anchor;anchors.append(anchor)
 assert 'pacing=80ms consumer only' in fresh and 'pacing=off' in fresh
 report=json.loads((out/'observer-verification.json').read_text());windows=[[ticks[i],holds[i][0]-1] for i in range(n)]+[[ticks[n],report['through']]]
 assert report['matched'] and report['later_receiver_matched'] and report['automatic_verification'] and report['recovery_windows']==windows
 assert report['selected_generation']==stages[-1][0] and report['later_source_tick']==ticks[-1] and report['later_continued_delta']>=2*(report['through']-ticks[-1])+600 and report['cache_rows']<=600
 for kind in ('state','effects'):assert json.loads((out/('fresh-observer-tcp-'+kind+'-comparison.json')).read_text())['match']
 packet=(out/'fresh-wire.boundary').read_bytes();assert packet==(out/('source-generation-'+str(stages[-1][0])+'.boundary')).read_bytes() and struct.unpack_from('<I',packet,32)[0]==loads[-1][0]
 assert not (out/'fresh-observer.release').exists()
 if streaming:
  assert report.get('native_both_verified') and report['diagnostic_source_advance']>=0 and not (out/'observer.release').exists()
  live=re.search(r'checkpoint recovery follow: LIVE ordinal=(\d+) read=(\d+) head=(\d+) age_ms=(\d+)',fresh);assert live
  ordinal,read,head,age=map(int,live.groups());assert ordinal==n and 0<=head-read-1<8 and age<=1000
  rolled=re.search(r'checkpoint recovery cache: ROLLED ordinal=(\d+) first=(\d+) boundary=(\d+) rows=(\d+)',fresh);assert rolled
  ordinal,first,boundary,rows=map(int,rolled.groups());assert ordinal==n and boundary==loads[-1][0] and first>boundary+1 and rows<=600
  rearmed=[tuple(map(int,x)) for x in re.findall(r'checkpoint recovery: REARMED ordinal=(\d+) serial=(\d+) read=(\d+) head=(\d+) age_ms=(\d+)',fresh)];assert len(rearmed)==n
  pressure_positions=[m.start() for m in re.finditer(r'checkpoint pressure: HOLD',fresh)]
  rearm_positions=[m.start() for m in re.finditer(r'checkpoint recovery: REARMED',fresh)]
  commit_positions=[m.start() for m in re.finditer(r'checkpoint repeated recovery: PASS ordinal=',fresh)]
  for i,(ordinal,serial,read,head,age) in enumerate(rearmed):
   assert ordinal==i+1 and serial==stages[i][0] and read>stages[i][1] and 0<=head-read-1<=report.get("rearm_max_lead",120) and age<=1000
   assert commit_positions[i]<rearm_positions[i]
   if i+1<n:assert rearm_positions[i]<pressure_positions[i+1]
  budgets=[tuple(map(int,x)) for x in re.findall(r'checkpoint recovery budget: RESET ordinal=(\d+) attempts=(\d+)',fresh)];assert budgets==[(i,1) for i in range(1,n+1)]
 if report.get('wire_clock_chain'):
  witness=re.search(r'checkpoint recovery entry: OBSERVED source_tick=(\d+) tick=(\d+) read=(\d+) boundary=(\d+)',fresh);assert witness
  source,observed,read,boundary=map(int,witness.groups());assert source==ticks[0] and observed>=source+64 and boundary==loads[0][0] and read-boundary>=128
 result=dict(passed=True,entry_source_tick=ticks[0],wire_clock_chain=report.get('wire_clock_chain',False),recovery_count=n,streaming=streaming,rearmed=(rearmed if streaming else []),source_tick=ticks[-1],new_boundary=loads[-1][0],loads=loads,source_ticks=ticks,holds=holds,anchors=anchors,expired=expired,commits=done,windows=windows,world_reads=world_reads,same_connection=True,scope='Repeated pressure recoveries with deliberate consumer pacing; observed source/restore counts are finite proof, not indefinite or arbitrary battle coverage')
 (out/'repeated-recovery-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
