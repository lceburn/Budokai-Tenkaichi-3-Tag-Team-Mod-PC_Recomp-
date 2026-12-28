"""Independent on-demand receiver layer allocation and RNG witnesses."""
import json,re
from pathlib import Path

def validate(rows,actors,loads):
 assert len(rows)==loads and loads>=1 and 1<=actors<=15
 for count,before,after,added,scripted in rows:
  assert count==actors and 0<=before<=after==2*actors and added==after-before and scripted==0
 assert rows[0][3]>0, 'Cold-resource proof requires actual newly allocated storage'
 assert all(row[3]==0 for row in rows[1:]), 'Same-roster repeated preparation must reuse local storage'

def verify(out):
 out=Path(out);text=(out.with_name(out.name+'-export')/'bt4-watch1.log').read_text(errors='replace')
 rows=[tuple(map(int,x)) for x in re.findall(r'checkpoint receiver resources: READY actors=(\d+) before=(\d+) after=(\d+) added=(\d+) scripted_calls=(\d+)',text)]
 state=json.loads((out/'fresh-observer-tcp-state-comparison.json').read_text());assert state['match'];actors=state['actors']
 loads=list(re.finditer(r'checkpoint whole fresh load: PASS',text));ready=list(re.finditer(r'checkpoint receiver resources: READY',text));rng=list(re.finditer(r'checkpoint receiver resources RNG: PASS actors=(\d+)',text))
 validate(rows,actors,len(loads));assert len(rng)==len(rows) and 'checkpoint receiver resources RNG: FAIL' not in text
 for i in range(len(rows)):
  assert loads[i].start()<ready[i].start()<rng[i].start() and int(rng[i][1])==actors
  if i+1<len(rows):assert rng[i].start()<loads[i+1].start()
 report=json.loads((out/'observer-verification.json').read_text());assert report['matched'] and report['later_receiver_matched'] and report['automatic_verification']
 from tag_checkpoint_effect_audits import read_audit
 effects=read_audit(out/'export-host.effects.jsonl',report['through'],31);entry_tick=report['entry_source_tick']
 # The first whole-generation case must exercise live effect state, not just idle storage.
 activity=sum(effects[entry_tick][0]['values'][1:6]) if entry_tick in effects else None
 if report.get('entry_source_tick')==87:assert activity>0,'Expected active effects at early entry'
 result=dict(passed=True,entry_source_tick=entry_tick,entry_effect_activity=activity,actors=actors,loads=len(loads),preparation=rows,scripted_source_action_disabled=True,rng_unchanged=True,scope='Receiver-local animation storage allocated from matching local descriptors before native apply; other neutral scene/resource bootstrap still required')
 (out/'receiver-resources-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
