"""Unseeded local stage and readiness-driven receiver entry witnesses."""
import json,re,struct
from pathlib import Path
from tag_checkpoint_continuation import read_stream

def validate(tick,used,active,changed,objects,rng,anchor):
 assert 1<=tick<=120 and used==active==changed==0 and objects>0 and rng==1
 assert anchor==tick+1 and 1<=anchor<=121

def verify(out):
 out=Path(out);text=(out.with_name(out.name+'-export')/'bt4-watch1.log').read_text(errors='replace');report=json.loads((out/'observer-verification.json').read_text())
 rows=[tuple(map(int,x)) for x in re.findall(r'checkpoint minimal scene: READY tick=(\d+) rigid_used=(\d+) rigid_active=(\d+) changed_objects=(\d+) objects=(\d+) rng_unchanged=(\d+)',text)]
 assert len(rows)==1 and report['minimal_scene'];anchor=report['initial_anchor'];validate(*rows[0],anchor)
 # This finite proof must actually enter sooner than the old fixed warmup.
 assert anchor<31, 'Readiness entry did not remove the former 30-tick warmup in this fixture'
 assert text.index('checkpoint minimal scene: READY')<text.index('checkpoint whole fresh load: PASS')
 assert 'checkpoint stage objects: mode=' not in text and 'checkpoint stage rigid: EXPORT PASS' not in text
 source=read_stream(out/'export-host.tail',report['through'])[1];tick=report['entry_source_tick'];assert tick in source
 rigid=source[tick][3];objects=source[tick][4];source_used=struct.unpack_from('<I',rigid,12)[0];source_active=struct.unpack_from('<I',rigid,16)[0]
 assert source_used>0 and struct.unpack_from('<I',objects,16)[0]==rows[0][4], 'Incoming stage must differ from the unseeded receiver'
 resources=json.loads((out/'receiver-resources-verification.json').read_text());assert resources['passed'] and resources['rng_unchanged']
 assert report['matched'] and report['later_receiver_matched'] and report['native_both_verified']
 result=dict(passed=True,readiness_tick=rows[0][0],initial_anchor=anchor,target_used=0,target_changed_objects=0,objects=rows[0][4],source_rigid_used=source_used,source_rigid_active=source_active,source_changed_object_states=sum(struct.unpack_from('<I',objects,32+i*80+4)[0]!=0 for i in range(rows[0][4])),rng_unchanged=True,scope='Normal loaded engine stage plus read-only readiness; no receiver fixture pose/damage/debris/shot creation, prepared producer and stock assets still required')
 (out/'minimal-scene-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
