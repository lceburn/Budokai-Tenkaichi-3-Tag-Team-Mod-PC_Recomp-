"""Fresh native receiver from a trusted whole packet and confirmed source inputs.
Offline preparation/continuation proof only; no admission or live publication.
"""
from pathlib import Path
import argparse,json,struct,subprocess,sys
from tag_checkpoint_archive import checksum
from tag_checkpoint_input_tail import inspect as inspect_tail
from tag_checkpoint_feed import inspect_stream
from tag_checkpoint_continuation import compare_streams
from tag_checkpoint_effect_audits import compare_audits
r=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('--label',default='whole-fresh');p.add_argument('--end',type=int,default=900);p.add_argument('--prepare-only',action='store_true');a=p.parse_args()
assert a.label.replace('-','').replace('_','').isalnum()
source=a.source.resolve();out=r/'port/build/tag-online'/a.label;out.mkdir(parents=True,exist_ok=True)
proof=json.loads((source/'whole-transfer-verification.json').read_text());assert proof['passed'] and proof['compared_through']>=a.end
packet=(source/'whole.packet').read_bytes();assert packet[:8]==b'TCBP0001' and struct.unpack_from('<I',packet,8)[0]==len(packet)
build,stage,actors,frame,phase,parts=struct.unpack_from('<QIIIII',packet,16);assert phase==1 and parts==7 and actors in (4,10)
snapshot=(source/'host.live.boundary').read_bytes();initial=(source/'host.inputs').read_bytes();feed=(source/'host.feed').read_bytes()
ctx=inspect_tail(initial,snapshot);audit=inspect_stream(feed,snapshot,initial);assert ctx['build']==build and (frame-ctx['boundary'])%2==0
source_tick=30+(frame-ctx['boundary'])//2;assert 30<source_tick<a.end and source_tick==87
# Copy exact confirmed rows, changing only their enclosing checkpoint context.
rows=bytearray(initial[96:]);offset=0
while offset<len(feed):
 n=struct.unpack_from('<I',feed,offset)[0];part=feed[offset+4:offset+4+n];offset+=4+n;rows.extend(part[112:])
first=ctx['first'];end=first+len(rows)//180;assert end==audit['next'] and frame>=first and end>frame+2*(a.end-source_tick)+16
rows=bytes(rows[(frame+1-first)*180:]);identity=checksum(packet);count=256
h=bytearray(96);h[:8]=b'TCLTAIL1';struct.pack_into('<II5QII4Q',h,8,96+count*180,count,build,ctx['data'],ctx['epoch'],frame,identity,ctx['mask'],180,frame+1,frame+1+count,0,0)
tail=h+rows[:count*180];struct.pack_into('<Q',tail,80,checksum(tail[:80]+tail[88:]));(out/'whole.inputs').write_bytes(tail)
batches=bytearray();cursor=frame+1+count;payload=rows[count*180:]
while payload:
 n=min(16,len(payload)//180);data=payload[:n*180];payload=payload[n*180:];head=cursor+n
 h=bytearray(112);h[:8]=b'TCFEED01';struct.pack_into('<II9QIIQQ',h,8,112+n*180,n,build,ctx['data'],ctx['epoch'],1,identity,frame,cursor,max(frame+1,head-600),head,ctx['mask'],180,0,0)
 part=h+data;struct.pack_into('<Q',part,96,checksum(part[:96]+part[104:]));batches.extend(struct.pack('<I',len(part)));batches.extend(part);cursor=head
(out/'whole.feed').write_bytes(batches);(out/'whole.packet').write_bytes(packet)
context=dict(build=build,stage=stage,actors=actors,source_frame=frame,source_tick=source_tick,first_compare=source_tick,rows=len(rows)//180,scope='Fresh receiver, trusted offline whole packet and original confirmed inputs; not live joining')
(out/'fresh-context.json').write_text(json.dumps(context,indent=2)+'\n');print('Prepared fresh receiver inputs:',context,flush=True)
if a.prepare_only:raise SystemExit(0)
flags={'BT3_WARRIOR_MODELS':'0','BT3_MODS':str(r/'port/build/checkpoint-probe/no-camera-mods'),'BT3_MODS_SETTINGS':'',
'BT3_CHECKPOINT_DISC_BUILD_TEST':'1','BT3_CHECKPOINT_DISC_POOL_TEST':'1','BT3_CHECKPOINT_DISC_BUILD_PREROLL':'2','BT3_CHECKPOINT_AURA_RESTORE':'1','BT3_CHECKPOINT_STAGE_RIGID':'1','BT3_CHECKPOINT_STAGE_OBJECTS':'1' if actors==4 else '3','BT3_CHECKPOINT_ROSTER':'1','BT3_CHECKPOINT_SOURCE_ATTACK':'175','BT3_CHECKPOINT_CONTROL_TEST':'1',
'BT3_CHECKPOINT_DISC_BUILD_COUNT':'0','BT3_CHECKPOINT_HISTORY_FRAMES':'0','BT3_CHECKPOINT_CONTINUE_UNTIL':str(a.end),'BT3_CHECKPOINT_BOUNDARY_ONLY':'1','BT3_CHECKPOINT_LATER_RESTORE':'1','BT3_CHECKPOINT_DISC_BUILD_VIEW':'0' if actors==4 else '1',
'BT3_CHECKPOINT_BATTLE_PLAN_TEST':'1','BT3_CHECKPOINT_WHOLE_APPLY_TEST':'1','BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST':'1',
'BT3_CHECKPOINT_WHOLE_FRESH_IN':str(out/'whole.packet'),'BT3_CHECKPOINT_WHOLE_SOURCE_FRAME':str(frame),'BT3_CHECKPOINT_WHOLE_SOURCE_TICK':str(source_tick),
'BT3_CHECKPOINT_TAIL_IN':str(out/'whole.inputs'),'BT3_CHECKPOINT_TAIL_EPOCH':str(ctx['epoch']),'BT3_CHECKPOINT_TAIL_BOUNDARY':str(frame),'BT3_CHECKPOINT_APPLY_FEED':'1','BT3_CHECKPOINT_REPLAY_FEED':str(out/'whole.feed'),'BT3_CHECKPOINT_REPLAY_SERIAL':'1'}
cmd=[sys.executable,'-u','port/tests/tag_online_runtime.py','--bt4','--exe','port/build/bt3.exe','--data','port/build/checkpoint-probe/editor-data','--players','2','--size','2,2' if actors==4 else '5,5','--case','103','--frames','4000','--timeout','180','--input','--input-spread','--lag','--port','19241','--label',a.label+'-native']
for key,value in flags.items():cmd+=['--env',key+'='+value]
for role in ('host','guest'):
 for key,value in {'BT3_CHECKPOINT_DISC_BUILD_OUT':str(out/(role+'.trace')),'BT3_CHECKPOINT_CONTINUATION_OUT':str(out/(role+'.tail')),'BT3_CHECKPOINT_EFFECT_AUDIT':str(out/(role+'.effects.jsonl'))}.items():cmd+=['--client-env',role+':'+key+'='+value]
 for event in ('checkpoint whole fresh load: PASS','checkpoint whole fresh bind: PASS','checkpoint whole retained: PASS','tagnet test: PASS 7340','checkpoint continuation: CAPTURE PASS through='+str(a.end),'checkpoint native feed: APPLY PASS'):cmd+=['--expect',role+':'+event]
 for event in ('checkpoint whole native roundtrip: FAIL','checkpoint whole fresh load: FAIL','checkpoint whole retained: FAIL','checkpoint native feed: REJECT'):cmd+=['--reject',role+':'+event]
result=subprocess.run(cmd,cwd=r);assert result.returncode==0,'Native fresh restore failed; inspect client logs'
comparisons={}
for role in ('host','guest'):
 state=compare_streams(source/'export-host.tail',out/(role+'.tail'),a.end,out/(role+'-state.json'),from_tick=source_tick);assert state['match'],state
 fx=compare_audits(source/'export-host.effects.jsonl',out/(role+'.effects.jsonl'),a.end,out/(role+'-effects.json'),start=31,from_tick=source_tick);assert fx['match'],fx
 comparisons[role]=dict(state=state,effects=fx)
(out/'fresh-verification.json').write_text(json.dumps(dict(context=context,passed=True,comparisons=comparisons),indent=2)+'\n')
print('PASS fresh native whole-plan restore and short confirmed-input catch-up; offline source artifact, no live admission',flush=True)
