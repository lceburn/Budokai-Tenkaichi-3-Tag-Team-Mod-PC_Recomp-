"""Normal Host/Join: leave, edit the local library, rejoin the same host.
Uses the existing socket harness's process setup; admission remains production code.
"""
import argparse,hashlib,pathlib,subprocess,sys,time
p=argparse.ArgumentParser();p.add_argument('--exe',required=True);p.add_argument('--data',required=True);p.add_argument('--host-data',required=True);p.add_argument('--before',required=True);p.add_argument('--after',required=True);p.add_argument('--port',type=int,default=18331);p.add_argument('--label',default='recipe-edit-rejoin');a=p.parse_args()
original=pathlib.Path(__file__).with_name('tag_online_runtime.py');source=original.read_text();cut=source.index('\ntry:\n    roles=')
argv=[str(original),'--bt4','--exe',a.exe,'--data',a.data,'--client-data','host='+a.host_data,'--client-data','guest='+a.before,'--custom','host:0','--custom','guest:0','--custom-exit-after','2','--client-env','guest:BT3_TAG_CUSTOM_TEST_EXIT_AFTER=1','--rounds','2','--case','8','--size','2,2','--input','--input-spread','--lag','--port',str(a.port),'--label',a.label]
for k in ('BT3_WARRIOR_MODELS','BT3_WARRIOR_NATIVE_HEAD_TEST','BT3_WARRIOR_NATIVE_HAND_TEST','BT3_WARRIOR_NATIVE_BODY_TEST'):argv+=['--env',k+'=1']
sys.argv=argv;scope={'__file__':str(original),'__name__':'recipe_rejoin_harness'};exec(compile(source[:cut],str(original),'exec'),scope)
spawn=scope['spawn'];jobs=scope['jobs'];host=None;complete=False
try:
 host,hostlog=spawn('host');end=time.monotonic()+180
 while host.poll() is None and 'Room open.' not in hostlog.read_text(errors='replace') and time.monotonic()<end:time.sleep(.1)
 assert 'Room open.' in hostlog.read_text(errors='replace')
 guest,guestlog=spawn('guest');end=time.monotonic()+180
 while time.monotonic()<end and 'custom assets: restored local registry and removed temporary room' not in guestlog.read_text(errors='replace'):
  assert host.poll() is None,'Host stopped before rejoining';time.sleep(.1)
 assert 'custom assets: restored local registry and removed temporary room' in guestlog.read_text(errors='replace')
 guest.wait(timeout=20);assert guest.returncode==0
 # A new process sees the edited saved files, while the original host keeps its room/catalog.
 args=scope['a'];args.client_data.append('replacement='+a.after);args.custom.append('replacement:0')
 replacement,replog=spawn('replacement');end=time.monotonic()+180
 while time.monotonic()<end:
  if all('custom assets: restored local registry and removed temporary room' in log.read_text(errors='replace') for log in (hostlog,replog)):complete=True;break
  if host.poll() is not None and replacement.poll() is not None:break
  time.sleep(.1)
 assert complete,'Second match/room cleanup did not finish'
 text=hostlog.read_text(errors='replace');assert 'first=514 forms=1' in text and 'first=515 forms=1' in text,'Edited family did not receive a fresh catalog identity'
 assert text.count('Loading the match...')>=2 and text.count('Back in the room.')>=2
 for name,proc,_,log in jobs:
  proc.wait(timeout=20);content=log.read_text(errors='replace');assert proc.returncode==0 and 'FAIL' not in content and 'went out of sync' not in content,log
  assert 'custom assets: restored local registry and removed temporary room' in content,log
 for library,before in scope['libraries'].items():assert scope['library_hashes'](library)==before,library
 print('PASS edited-character rejoin: same host room, fresh family identity, two matches, verified recipe rebuilds, cleanup and byte-identical saved libraries',flush=True)
finally:
 for name,proc,stream,log in jobs:
  if proc.poll() is None:proc.terminate()
  proc.wait(timeout=20);stream.close()
