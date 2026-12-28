"""Independent autonomous source-attempt and delivered-generation checks."""
import json,re
from pathlib import Path
def validate_events(attempts,pubs,refusals,blocked=False,pending_frame=None,initial_tick=87):
 assert initial_tick>=31
 assert pubs and pubs[0][0]==2 and pubs[0][2]==initial_tick
 assert [p[0] for p in pubs]==list(range(2,2+len(pubs)))
 assert all(a[1]<b[1] and a[2]<b[2] for a,b in zip(pubs,pubs[1:]))
 assert attempts and all(b[0]-a[0]>=30 for a,b in zip(attempts,attempts[1:]))
 success={p[1]:p for p in pubs[1:]};rejected={r[0]:r for r in refusals}
 assert len(success)==len(pubs)-1 and len(rejected)==len(refusals) and not (success.keys() & rejected.keys())
 missing={a[0] for a in attempts}-(success.keys() | rejected.keys())
 assert missing==({pending_frame} if pending_frame is not None else set()), 'Unaccounted capture attempt'
 if pending_frame is not None:assert attempts[-1][0]==pending_frame
 assert success.keys() | rejected.keys() <= {a[0] for a in attempts}
 for frame,tick,previous,interval in attempts:
  older=[p for p in pubs if p[1]<frame];assert older
  prior=older[-1];assert interval==512 and previous==prior[1] and frame-previous>=interval
  assert tick==prior[2]+(frame-previous)//2 and (frame-previous)%2==0
  if frame in success:assert success[frame][2]==tick
  elif frame!=pending_frame:
   _,serial,boundary,oldest,head=rejected[frame]
   assert serial==prior[0] and boundary==prior[1] and oldest<=head and head-oldest<=600
 if blocked:
  assert len(refusals)>=3 and attempts[0][1]==343 and pubs[1][2]>343
  assert all(b[4]>a[4] for a,b in zip(refusals,refusals[1:])), 'Source input history must advance through refusals'
 else:assert not refusals

def verify(out,repeated=False,extended=False,streaming=False,entry=False,natural=False):
 out=Path(out);log=(out.with_name(out.name+'-export')/'bt4-host.log').read_text(errors='replace')
 attempts=[tuple(map(int,x)) for x in re.findall(r'checkpoint periodic: ATTEMPT frame=(\d+) tick=(\d+) previous=(\d+) interval=(\d+)',log)]
 pubs=[tuple(map(int,x)) for x in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',log)]
 initial_tick=pubs[0][2] if natural and pubs else 87
 if natural:
  from tag_checkpoint_concurrent import read_live
  live=read_live(out/'source.live',(out/'observer.finish').read_text().strip());assert live
  assert pubs[0][1]==live['boundary']+2*(initial_tick-30)
 blocked='checkpoint capture blocker: PASS' in log
 assert len(attempts)>=2 and [p[0] for p in pubs]==(list(range(2,pubs[-1][0]+1)) if streaming else [2,3] if blocked else [2,3,4,5,6] if repeated and extended else [2,3,4,5] if repeated else [2,3,4]) and pubs[0][2]==initial_tick
 if streaming:assert pubs[-1][0]>10 and pubs[-1][2]>1800
 report=json.loads((out/('late-entry-verification.json' if entry else 'repeated-recovery-verification.json' if repeated else 'mid-refresh-verification.json')).read_text());assert report['passed']
 selected=[p for p in pubs if p[1]==report['new_boundary']];assert len(selected)==1 and report['source_tick']==selected[0][2]
 if not repeated and not entry:assert selected[0]==pubs[-1]
 assert 'checkpoint whole refresh: CAPTURE' not in log
 refusals=[tuple(map(int,x)) for x in re.findall(r'checkpoint periodic refusal: PASS frame=(\d+) serial=(\d+) boundary=(\d+) oldest=(\d+) head=(\d+)',log)]
 assert 'checkpoint periodic refusal: FAIL' not in log
 # Publication needs 256 subsequent confirmed input rows. A fixture may end
 # with one terminal attempt still collecting that tail; do not count it as a
 # success or silently excuse any earlier gap.
 outcomes={p[1] for p in pubs[1:]} | {r[0] for r in refusals}
 pending=[a[0] for a in attempts if a[0] not in outcomes]
 assert len(pending)<=1
 if pending:
  from tag_checkpoint_concurrent import read_live
  live=read_live(out/'source.live',(out/'observer.finish').read_text().strip());assert live
  frame=pending[0];assert frame==attempts[-1][0] and frame<=live['frame'] and live['head']<=frame+256
  observer=json.loads((out/'observer-verification.json').read_text())
  assert live['boundary']==observer['next']-2*(observer['through']-30)-1
  assert re.search(r'checkpoint whole battle preflight: PASS frame='+str(frame)+r' actors=',log)
  assert re.search(r'checkpoint whole native roundtrip: PASS stage=7 fault=0 actors=\d+ frame='+str(frame)+r';',log)
 validate_events(attempts,pubs,refusals,blocked,pending[0] if pending else None,initial_tick=initial_tick)
 if blocked:
  assert 'checkpoint global eligibility: REJECT' in log
  for frame,serial,boundary,oldest,head in refusals:
   assert re.search(r'checkpoint whole battle preflight: UNSUPPORTED frame='+str(frame)+r' actors=',log)
 result=dict(passed=True,refusals=refusals,attempts=attempts,publications=pubs,source_tick=report['source_tick'],blocked=blocked,pending_unconfirmed=pending,scope='Autonomous eligible publication and refusal retention in controlled stock combat; finite proof, not arbitrary-state support')
 (out/'periodic-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
