"""Native starting-pose producer evidence; legacy fixture assertions stay enabled."""
import json,re
from pathlib import Path

def witness(text,actors):
 rows=[tuple(map(int,x)) for x in re.findall(r'checkpoint natural producer: SPAWN actors=(\d+) differs_from_fixture=(\d+) placement_calls=(\d+) action_requests=(\d+)',text)]
 assert rows and len(set(rows))==1, 'Starting-pose witnesses must exist and agree across replayed ticks'
 count,different,placements,actions=rows[0]
 assert count==actors and 0<different<=actors and placements==actions==0
 assert text.index('checkpoint natural producer: SPAWN')<text.index('checkpoint history:')
 assert 'checkpoint whole native roundtrip: FAIL' not in text
 return dict(actors=count,nonfixture_poses=different,placement_calls=placements,action_requests=actions)

def verify(out,actors):
 out=Path(out);logs=out.with_name(out.name+'-export')
 source={role:witness((logs/('bt4-'+role+'.log')).read_text(errors='replace'),actors) for role in ('host','guest')}
 assert source['host']==source['guest'], 'Native peers must observe matching starting-pose counts'
 observer=json.loads((out/'observer-verification.json').read_text())
 assert observer['matched'] and observer['later_receiver_matched'] and observer['native_both_verified']
 resources=json.loads((out/'receiver-resources-verification.json').read_text());assert resources['passed'] and resources['rng_unchanged']
 if observer['selected_generation']==2:assert resources['entry_effect_activity']>0, 'First-generation native-spawn test must restore active effects'
 result=dict(passed=True,source=source,through=observer['through'],scope='Native source spawn pose/action retained; directed shots, attacks, stage changes, initial archive and artificial lead-in remain')
 (out/'natural-producer-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
