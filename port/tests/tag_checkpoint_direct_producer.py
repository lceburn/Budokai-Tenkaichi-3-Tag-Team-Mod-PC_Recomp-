"""Archive-free producer and fresh whole spectator in one private native room.
No initial snapshot or future state file is supplied to the game.
"""
import argparse,json,os,re,subprocess,sys,time,uuid
from pathlib import Path
from tag_checkpoint_concurrent import read_live
from tag_checkpoint_observer import archive_published
from tag_checkpoint_continuation import read_stream,compare_observations
from tag_checkpoint_effect_audits import read_audit,compare_observations as compare_effects

def compare_impact_draws(out):
 # A rollback can replace a predicted frame. Keep its last recorded execution.
 def draws(role):
  rows={}
  for line in (out/(role+'.tail.draw')).read_text().splitlines():
   if not line.startswith('rng_event '):continue
   event=dict(re.findall(r'(\w+)=(\w+)',line))
   frame=int(event['frame'])
   if event['kind']!='1' or not 4515<=frame<4540:continue
   if event['ordinal']=='1':rows[frame]=[]
   assert frame in rows and int(event['ordinal'])==len(rows[frame])+1
   rows[frame].append((event['caller'],event['before'],event['after']))
  assert set(rows)==set(range(4515,4540,2)),(role,sorted(rows))
  return rows
 host,receiver=draws('host'),draws('watch0')
 for frame in sorted(host):
  left,right=host[frame],receiver[frame]
  for i,(x,y) in enumerate(zip(left,right)):
   assert x==y,(frame,i+1,x,y)
  assert len(left)==len(right),(frame,len(left),len(right))
 return sum(map(len,host.values()))

def validate_publications(pubs,origin,tick=1):
 assert type(origin) is int and origin>=0 and type(tick) is int and tick==1
 assert pubs and all(type(v) is int and 0<=v<2**32-4096 for row in pubs for v in row)
 assert [s for s,b,t in pubs]==list(range(1,len(pubs)+1))
 assert all(t>=31 and b==origin+2*(t-tick) for s,b,t in pubs)
 assert all(b[1]>a[1] and b[2]>a[2] for a,b in zip(pubs,pubs[1:]))

def projectile_evidence(groups,start):
 # Exclude expired effects which can linger briefly after a hit.
 counts={t:sum(1 for r in rows if r["type"]==5 and 0<r["values"][3]<2**31)
         for t,rows in groups.items() if t>=start}
 assert counts and max(counts.values())<=30*groups[min(counts)][0]["values"][0]
 active=sorted(t for t,n in counts.items() if n)
 assert active, 'No actual projectiles recorded during spectator comparison'
 return dict(first=active[0],last=active[-1],samples=len(active),peak=max(counts.values()))

def match_relay_actions(host,watch,start,end,actor="KI",guest=None):
 binds=set(re.findall(r'whole fresh bind: PASS source_tick=\d+ source_frame=(\d+) local_frame=(\d+)',watch))
 assert len(binds)==1
 source,local=map(int,binds.pop())
 def frames(log,offset):
  return {int(t)+offset for t in re.findall(rf'seat relay: {actor} ACTION frame=(\d+)',log) if start<=int(t)+offset<end}
 left,right=frames(host,0),frames(watch,source-local)
 assert left and left==right, (sorted(left-right),sorted(right-left))
 if guest is not None:assert frames(guest,0)==left, "Original guest action history differs"
 return len(left)

def short_tail_profile(out,host,overlap=False,drop=False):
 # Measure by assigned seat; the first two sockets can arrive in either order.
 result={}
 for role in ('watchEarly','watch1','watch0'):
  log=(out/'clients'/f'bt4-{role}.log').read_text(errors='replace')
  seat,=map(int,re.findall(r'dual control seat=(\d+) ',log))
  boundary=int(re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=\d+ boundary=(\d+)',log)[-1])
  proof,head=map(int,re.findall(r'adaptive seat: proof at=(\d+) head=(\d+)',log)[-1])
  assert f'FILE CONFIRMED boundary={boundary} count=16 ' in host
  if drop and role!='watch0' and seat==2:continue
  assert seat not in result and proof>=boundary and 0<head-proof<=60
  result[seat]=dict(replay_frames=proof-boundary,proof_gap=head-proof)
 complete=int(re.findall(r'FFA distribution complete frame=(\d+)',host)[-1])
 if overlap:
  (start,prior),=[tuple(map(int,m)) for m in re.findall(r'FFA capture window start=(\d+) prior=(\d+)',host)]
  (chosen,done,sent),=[tuple(map(int,m)) for m in re.findall(r'FFA capture selected boundary=(\d+) complete=(\d+) frame=(\d+)',host)]
  assert chosen==boundary and done==complete and prior<start<=chosen<done<=sent,(prior,start,chosen,done,sent)
  result[seat].update(overlap_frames=done-chosen,send_wait=sent-done)
 else:
  assert boundary>=complete
  result[seat]['post_transfer_wait']=boundary-complete
 return result

def queued_preparation(host,third,dropped=0,retry=False):
 result={}
 for ticket in range(2,4 if third else 3):
  order=ticket+dropped+int(retry and ticket==3)
  def one(pattern):
   value,=re.findall(pattern,host)
   return int(value)
  received=one(rf'FFA queued recipe order={order} frame=(\d+)')
  started=one(rf'FFA prebuild order={order} frame=(\d+)')
  promoted=one(rf'FFA queue promote order={order} frame=(\d+)')
  consumed=one(rf'FFA prebuild consumed order={order} verified={int(ticket==2)} frame=(\d+)')
  previous=one(rf'FFA confirmed ticket={ticket-1} frame=(\d+)')
  assert received<=started<promoted==consumed and received<previous
  result[order]=dict(received=received,started=started,promoted=promoted)
 return result

def fallback_profile(host,recipients,order=3,dropped=0):
 # Only the third admission in these fixtures intentionally sends a stale recipe.
 tail=host.split(f'FFA queue promote order={order} frame=')[1]
 start=int(tail.split()[0])
 verified,=map(int,re.findall(r'FFA fallback verified=1 bytes=\d+ frame=(\d+)',tail))
 done,=map(int,re.findall(r'FFA distribution complete frame=(\d+)',tail))
 assert start<=verified<=done and tail.count('FFA verified full offer')==len(recipients)+dropped
 for log in recipients:
  assert re.search(r'FFA recipe received bytes=0 frame=\d+',log)
  assert log.count('FFA fallback verified=1')==1
 return dict(total_frames=done-start,forward_frames=done-verified,recipients=len(recipients))

def verify_overlap_handoffs(host,offers,bindings):
 # Two real clients must be in the admission queue together. Native model
 # binding stays serialized. The third ticket replaces the departed seat.
 queued,=map(int,re.findall(r'FFA queue wait order=2 frame=(\d+)',host))
 rows=[tuple(map(int,m)) for m in re.findall(r'FFA handoff ticket=(\d+) confirmed=(\d+) swap=(\d+) lead=(\d+)',host)]
 assert len(rows)==3 and queued<=rows[0][1],(queued,rows)
 result=[]
 for (ticket,confirmed,swap,lead),(seat,start,number),(_,pad,bound,scheduled) in zip(rows,offers,bindings,strict=True):
  assert ticket==number and seat==pad and swap==scheduled
  assert 12<=swap-confirmed<=71 and confirmed+lead==start==swap+49 and swap<=bound<start
  result.append(dict(ticket=ticket,seat=seat,saved_frames=120-lead,ready_margin=start-bound))
 return result

def verify_custom_seats(host,guest,survivor,returning,slot,offers,recipe_edit):
 def bindings(log):
  return sorted(set(tuple(map(int,row)) for row in re.findall(r'FFA bound character=(\d+) pad=(\d+) source=(\d+) scheduled=(\d+)',log)))
 expected=bindings(host)
 assert [(id,pad) for id,pad,_,_ in expected]==[(512,2),(513,3),(514,slot)],expected
 assert bindings(guest)==expected
 for (_,pad,at,when),(seat,start,_) in zip(expected,offers,strict=True):
  assert pad==seat and when<=at<start
 for log in (host,guest,survivor):
  if recipe_edit:
   assert 'FFA fallback' not in log and 'FFA rebuild verified=1' in log.split('FFA bound character=513')[-1]
  else:assert 'FFA fallback verified=1' in log
 for log in (survivor,returning):
  boundary,=map(int,re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=\d+ boundary=(\d+)',log))
  prepared={(int(id),int(pad),int(at)) for id,pad,at in re.findall(r'FFA prepared character=(\d+) pad=(\d+) boundary=(\d+)',log)}
  assert prepared=={(id,pad,boundary) for id,pad,at,_ in expected if at<=boundary},prepared
  assert bindings(log)==[row for row in expected if row[2]>boundary]
  assert 'FFA confirmation ticket=3 match=1' in log
 assert host.count('FFA confirmed ticket=')==3
 return expected

def custom_boundaries(out):
 def log(role):return (out/f'clients/bt4-{role}.log').read_text(errors='replace')
 host=log('host')
 distributions=list(map(int,re.findall(r'FFA distribution complete frame=(\d+)',host)))
 binds=sorted({int(t) for t in re.findall(r'FFA bound character=\d+ pad=2 source=(\d+)',host)})
 assert len(distributions)==len(binds)==4
 waits={}
 for i,role in enumerate(('watchMiddle','watchFallback','watch0'),1):
  boundary,=map(int,re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=\d+ boundary=(\d+)',log(role)))
  assert binds[i-1]<boundary<binds[i],(role,binds,boundary)
  if i>=2:
   assert boundary>=distributions[i]
   waits[role]=boundary-distributions[i]
 return waits

def custom_proofs(out, fourth=True):
 runtime=(out/'runtime.log').read_text(errors='replace')
 results={}
 roles=['watchEarly','watchMiddle','watch0']
 if fourth:roles.insert(2,'watchFallback')
 for role in roles:
  log=(out/f'clients/bt4-{role}.log').read_text(errors='replace')
  proof,=re.finditer(r'adaptive seat: proof at=(\d+) head=(\d+)',log)
  verified,=re.finditer(r'AUTO VERIFIED source_frame=(\d+)',log)
  at,head=map(int,proof.groups())
  assert proof.start()<verified.start() and int(verified[1])==at and 0<head-at<=60,role
  times=re.findall(rf'Custom {role} (\w+) seconds=([\d.]+)',runtime)
  assert [key for key,_ in times]==['wire','restore','verified','fire'],(role,times)
  seconds={key:float(value) for key,value in times}
  assert list(seconds.values())==sorted(seconds.values()),role
  results[role]=dict(proof_frame=at,frames_behind=head-at,seconds=seconds)
 return results

def relay_audit(host,lead):
 # Arrival margin is relative to the first uncommitted input on the host.
 # It excludes simulation, display and controller polling latency.
 result={}
 for seat,start,ticket in re.findall(r'dual offer seat=(\d+) start=(\d+) ticket=(\d+)',host):
  rows=re.findall(rf'relay input seat={seat} ticket={ticket} at=(\d+) margin=(\d+) attack=(\d) move=(\d)',host)
  gaps=re.findall(rf'relay gap seat={seat} ticket={ticket} at=(\d+)',host)
  assert rows and len({row[0] for row in rows})==len(rows)
  margins=sorted(int(row[1]) for row in rows)
  attack=sum(int(row[2]) for row in rows)
  move=sum(int(row[3]) for row in rows)
  assert attack and move and min(int(row[0]) for row in rows)>=int(start)
  result[ticket]=dict(seat=int(seat),accepted=len(rows),attack=attack,move=move,
                      missing=len(gaps),minimum=margins[0],median=margins[len(rows)//2])
 assert result
 return dict(lead=lead,tickets=result)

def verify_motion(logs,start,end):
 # Compare the last simulation of each frame, including rollback corrections.
 bind,=set(re.findall(r'whole fresh bind: PASS source_tick=\d+ source_frame=(\d+) local_frame=(\d+)',logs['watch0']))
 offset=int(bind[0])-int(bind[1])
 def poses(role):
  return {int(t)+(offset if role=='watch0' else 0):(int(a),int(x),int(z))
          for t,a,x,z in re.findall(r'relay pose frame=(\d+) action=(\d+) x=(-?\d+) z=(-?\d+)',logs[role])}
 host,guest,watch=map(poses,('host','guest','watch0'))
 samples={t:v for t,v in host.items() if start<=t<end}
 assert samples and all(guest.get(t)==watch.get(t)==v for t,v in samples.items())
 rows=re.findall(r'relay input seat=2 ticket=1 at=(\d+) margin=\d+ attack=0 move=(\d) melee=(\d)',logs['host'])
 assert rows and any(m=='1' for _,m,_ in rows) and any(b=='1' for _,_,b in rows)
 for t,m,b in rows:
  dt=(int(t)-start)%240
  assert int(m)==(10<=dt<60) and int(b)==(100<=dt<108)
 positions={v[1:] for t,v in samples.items() if 10<=(t-start)%240<60}
 attacks={v[0] for t,v in samples.items() if 100<=(t-start)%240<130}
 assert len(positions)>5 and 0x44 in attacks,(len(positions),attacks)
 return dict(frames=len(samples),positions=len(positions),attack_states=sorted(attacks))

import functools
@functools.lru_cache(maxsize=1)
def contain_local_demo():
 # Keep a single non-inheritable job handle in this coordinator. Windows
 # closes it even if the console is closed without running Python finally.
 if sys.platform!='win32':return
 import ctypes as c
 from ctypes import wintypes as w
 class Limits(c.Structure):
  _fields_=[('times',c.c_longlong*2),('flags',w.DWORD),('working',c.c_size_t*2),
            ('active',w.DWORD),('affinity',c.c_size_t),('priority',w.DWORD),
            ('scheduling',w.DWORD),('io',c.c_ulonglong*6),('memory',c.c_size_t*4)]
 k=c.WinDLL('kernel32',use_last_error=True)
 k.CreateJobObjectW.argtypes=[c.c_void_p,w.LPCWSTR]
 k.CreateJobObjectW.restype=w.HANDLE
 k.SetInformationJobObject.argtypes=[w.HANDLE,c.c_int,c.c_void_p,w.DWORD]
 k.GetCurrentProcess.restype=w.HANDLE
 k.AssignProcessToJobObject.argtypes=[w.HANDLE,w.HANDLE]
 k.CloseHandle.argtypes=[w.HANDLE]
 job=k.CreateJobObjectW(None,None)
 if not job:raise c.WinError(c.get_last_error())
 limits=Limits(flags=0x2000) # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
 if not k.SetInformationJobObject(job,9,c.byref(limits),c.sizeof(limits)) or not k.AssignProcessToJobObject(job,k.GetCurrentProcess()):
  error=c.get_last_error()
  k.CloseHandle(job)
  raise c.WinError(error)

def preview_scores(line, board, names=None):
 """Display confirmed per-fighter totals. Unattributed deaths grant no kill."""
 names=names if names is not None else {}
 def label(i):return names.get(i,f'Fighter {i+1}')
 match=re.fullmatch(rb'FFA label seat=([0-9]) name=(.{1,127})',line.strip())
 if match:
  name=match[2].decode('utf-8','replace')
  names[int(match[1])]=''.join(ch for ch in name if ch.isprintable())
  return
 m=re.fullmatch(rb'FFA score frame=(\d+) killer=(-?\d+) victim=(\d+) kills=(\d+) deaths=(\d+)',line.strip())
 if not m:return
 frame,killer,victim,kills,deaths=map(int,m.groups())
 board.setdefault(victim,[0,0])[1]=deaths
 if killer>=0:
  board.setdefault(killer,[0,0])[0]=kills
  print(f'{label(killer)} knocked out {label(victim)}',flush=True)
 else:print(f'{label(victim)} was knocked out',flush=True)
 print('Kills / deaths   '+'   '.join(f'{label(i)}  {k}/{d}' for i,(k,d) in sorted(board.items())),flush=True)

MENU_LEVELS=('easy','normal','hard','veryhard','zhard','idle')

class PreviewConsole:
 """A nonblocking host prompt. Never pass user input to a shell."""
 def __init__(self,board,controls=None):
  self.maps=(1,2)
  self.board=board
  self.teams,self.limit,self.balance,*self.picks=map(int,os.getenv('FFA_RULES','0,0,1'+',0'*10).split(','))
  if (self.teams not in (0,2,3,4,5) or not 0<=self.limit<=999 or self.balance not in (0,1)
      or len(self.picks)!=10 or any(not 0<=t<=self.teams for t in self.picks)):
   raise ValueError('Invalid match rules')
  self.restart_at=None
  self.names={}
  self.score_names={}
  self.seats=set()
  self.command=None
  self.controls=controls
  self.count=2
  self.roster=[-1]*10
  self.live_models={}
  self.melee_only=False
  self.waiting_since=None
  self.expiry=0
  self.last_window=-600
  self.last_snapshot=0
  self.fill=False
  self.level='normal'
  self.levels={}
  self.order=[i for i in board if i not in (2,3,4)]+[i for i in (2,3,4) if i in board]
  self.teams_by_slot=dict(zip(self.order,self.picks))
  self.sync_bots()
 def sync_bots(self):
  # Keep the three joinable seats free as long as possible.
  free=[i for i in self.order if i not in self.seats]
  wanted=max(0,self.count-(len(self.seats) if self.fill else 0))
  self.bots=free[:wanted]
  if hasattr(self,'menu_file'):
   pending=self.menu_file.with_suffix('.tmp')
   pending.write_bytes(bytes([len(self.maps),*self.maps,len(self.bots),*(x for i in self.bots for x in (i,self.roster[i]%256)),*(MENU_LEVELS.index(self.levels.get(i,self.level)) for i in self.bots)]))
   try:pending.replace(self.menu_file)
   except PermissionError:pass
  if self.controls:
   mask=sum(1<<i for i in self.bots)
   part=self.controls.with_suffix('.part')
   levels=('easy','normal','hard','idle','veryhard','zhard')
   payload=bytes([mask&255,mask>>8,levels.index(self.level) | (128 if self.melee_only else 0)])
   if self.levels or self.live_models:
    payload+=bytes(levels.index(self.levels.get(i,self.level)) for i in range(10))
   if self.live_models:
    payload+=bytes(self.live_models.get(i,-1)+1 for i in range(10))
   # Keep the native bot file backward compatible and replace each rules snapshot atomically.
   rules=Path(str(self.controls)+'.rules')
   config=bytes([self.teams,self.limit&255,self.limit>>8,self.balance,mask&255,mask>>8,
                 *(self.teams_by_slot.get(i,0) for i in range(10))])
   part.write_bytes(config)
   for attempt in range(5):
    try:
     part.replace(rules)
     break
    except PermissionError:
     if attempt==4:raise
     time.sleep(.005)
   part.write_bytes(payload)
   for attempt in range(5):
    try:
     part.replace(self.controls)
     break
    except PermissionError:
     if attempt==4:raise
     time.sleep(.005)
 def bot_command(self,cmd):
  match=re.fullmatch(r'(bots|fill) ([0-9]{1,2})',cmd)
  if match:
   if int(match[2])>len(self.board):
    print('Maximum fighters',len(self.board))
    return
   self.count=int(match[2])
   self.fill=match[1]=='fill'
  elif cmd in ('addbot','removebot'):
   self.count=max(0,min(len(self.board)-len(self.seats),len(self.bots)+(1 if cmd=='addbot' else -1)))
   self.fill=False
  elif re.fullmatch(r'difficulty (easy|normal|hard|veryhard|zhard|idle)',cmd):
   self.level=cmd.split()[1]
   self.levels.clear()
  elif re.fullmatch(r'difficulty [0-9]{1,2} (easy|normal|hard|veryhard|zhard|idle)',cmd):
   slot=int(cmd.split()[1])-1
   if slot not in self.bots:
    print('Choose an active bot slot.');return
   self.levels[slot]=cmd.split()[2]
  elif re.fullmatch(r'removebot [0-9]{1,2}',cmd):
   slot=int(cmd.split()[1])-1
   if slot not in self.bots:
    print('Choose an active bot slot.');return
   self.order.remove(slot)
   self.order.append(slot)
   self.count=len(self.bots)-1
   self.fill=False
  elif cmd!='bots':
   print('Unknown command. Press ~ to see commands.',flush=True)
   return
  self.sync_bots()
  print('Native bots',len(self.bots),self.level,'fill target' if self.fill else 'requested bots',self.count,
        'active slots',', '.join(f'{i+1} ({self.levels.get(i,self.level)})' for i in self.bots) or 'none',flush=True)
 def menu(self,data):
  if data==bytes([8,0]):return 'restart'
  if len(data)==3 and data[0]==9:
   value=int.from_bytes(data[1:],'little')
   if value<=999:
    self.limit=value
    self.sync_bots()
   return
  if len(data)==4 and data[0]==10:
   _,slot,fighter,team=data
   if (self.teams and slot in self.bots and slot not in self.seats and
       self.roster[slot]%256==fighter and 1<=team<=self.teams):
    self.teams_by_slot[slot]=team
    self.sync_bots()
   return
  direct={b'2':'addbot',b'3':'removebot',b'4':'difficulty idle',b'5':'difficulty normal'}
  if data in direct:
   self.bot_command(direct[data])
   return
  if len(data)==4 and data[0]==7:
   _,slot,fighter,level=data
   if slot in self.bots and slot not in self.seats and self.roster[slot]%256==fighter and level<len(MENU_LEVELS):
    self.bot_command(f'difficulty {slot+1} {MENU_LEVELS[level]}')
   return
  if len(data)!=2:return
  kind,value=data
  if kind==6 and value in self.maps:return ('map',value)
  if kind==3 and value in self.bots:self.bot_command(f'removebot {value+1}')
  if kind==2 and value in self.names and len(self.bots)+len(self.seats)<len(self.board):
   slot=next(i for i in self.order if i not in self.seats and i not in self.bots)
   self.roster[slot]=self.live_models[slot]=value
   self.levels[slot]='normal'
   self.bot_command('addbot')
 def tick(self):
  if self.melee_only and time.monotonic()>=self.expiry:
   self.melee_only=False
   self.sync_bots()
 def event(self,line):
  # Only delay new bot projectiles. Existing attacks keep moving and
  # human relay inputs never pass through the bot generator.
  if line.startswith((b'FFA queue promote ',b'FFA distribution complete ')):
   self.waiting_since=int(line.split(b'frame=')[1].split()[0])
  elif line.startswith(b'checkpoint fresh wire: PUBLISHED '):
   self.last_snapshot=int(line.split(b'boundary=')[1].split()[0])
   if self.waiting_since is not None and self.last_snapshot>=self.waiting_since:
    self.melee_only=False
    self.waiting_since=None
    self.sync_bots()
  # Global-effect eligibility can skip the refusal report completely.
  # Drive the same bounded assist from frame progress in that case.
  elif line.startswith((b'checkpoint periodic refusal: PASS frame=',b'tagnet: frame ')) and self.waiting_since is not None:
   frame=int(line.split(b'frame ')[1].split(b',')[0] if line.startswith(b'tagnet:') else line.split(b'frame=')[1].split()[0])
   if self.melee_only and frame-self.last_window>=180:
    self.melee_only=False
    self.sync_bots()
   elif frame-self.last_window>=480 and frame-self.last_snapshot>=300 and self.bots:
    self.last_window=frame
    self.expiry=time.monotonic()+3
    self.melee_only=True
    self.sync_bots()
    print('Bots switching to melee briefly for a waiting connection.',flush=True)
  match=re.match(rb'dual (offer|drop) seat=(\d+) ',line)
  if match:
   seat=int(match[2])
   if match[1]==b'offer':
    self.waiting_since=None
    self.melee_only=False
    self.seats.add(seat)
   else:self.seats.discard(seat)
   self.sync_bots()
 def key(self,key):
  if key in ('~','`','\x1b'):
   self.command='' if self.command is None and key!='\x1b' else None
   print('\nServer commands   players | scores | maps | map ID (restarts) | restart | frags N | team SLOT TEAM | stop\nBots   fighters | fighter SLOT ID (active bot) | bots [N] | addbot | removebot [slot] | fill N | difficulty [slot] idle/easy/normal/hard/veryhard/zhard\n> ' if self.command is not None else '\nConsole closed.',end='',flush=True)
  elif self.command is None:
   if key.lower()=='q':return 'stop'
  elif key=='\r':
   cmd=self.command.strip().lower()
   self.command=None
   print()
   if cmd in ('restart','stop'):return cmd
   rule=re.fullmatch(r'frags ([0-9]{1,3})',cmd)
   if rule:
    self.limit=int(rule[1])
    self.sync_bots()
    return
   rule=re.fullmatch(r'team ([0-9]{1,2}) ([1-5])',cmd)
   if rule:
    slot,team=int(rule[1])-1,int(rule[2])
    if slot in self.bots and team<=self.teams:
     self.teams_by_slot[slot]=team
     self.sync_bots()
    return
   if cmd=='fighters':
    for i,name in getattr(self,'names',{}).items():print(i,name)
    return
   pick=re.fullmatch(r'fighter ([0-9]{1,2}) ([0-9]{1,3})',cmd)
   if pick:
    n,id=map(int,pick.groups())
    if n-1 in self.bots and id in getattr(self,'names',{}):
     self.roster[n-1]=self.live_models[n-1]=id
     self.sync_bots()
     print('Changing bot',n,self.names[id],flush=True)
     return
    print('Use an active bot slot and an ID from fighters.')
    return
   if cmd=='maps':
    print('Available map IDs:',*self.maps,flush=True)
    return
   match=re.fullmatch(r'map ([0-9]{1,2})',cmd)
   if match and int(match[1]) in self.maps:return ('map',int(match[1]))
   if cmd=='players':
    print('Assigned fighter slots:',', '.join(str(s+1) for s in sorted(self.seats)) or 'none',flush=True)
   elif cmd=='scores':
    for i,(k,d) in sorted(self.board.items()):print(f'{self.score_names.get(i, f"Fighter {i+1}")}   {k} kills   {d} deaths' ,flush=True)
   elif cmd:self.bot_command(cmd)
  elif key=='\b' and self.command:
   self.command=self.command[:-1]
   print('\b \b',end='',flush=True)
  elif key.isprintable() and len(self.command)<32:
   self.command+=key
   print(key,end='',flush=True)

def preview_settings(path):
 """Copy supported native options only. The runtime writes its own settings file."""
 limits = {key: (0,1) for key in (
  'tag_charge_guard_cancel','tag_transform_burst','tag_super_guard_cancel',
  'tag_super_deflect','tag_keep_nonult_camera','tag_shared_special','tag_lockoff')}
 limits.update(game_speed=(50,200),tag_cinematic_pause=(0,2),tag_camera_distance=(70,180),tag_giant_camera=(100,250),
               tag_target_stick=(0,2),tag_lockoff_button=(0,15),tag_lockoff_hold=(0,1000),
               tag_free_look_x=(25,300),tag_free_look_y=(25,300))
 if not path.is_file():return {}
 values={}
 for line in path.read_text(encoding='utf-8-sig',errors='replace').splitlines():
  key,_,raw=line.partition('=')
  key,raw=key.strip(),raw.strip()
  if key in limits and re.fullmatch('[0-9]{1,4}',raw):
   lo,hi=limits[key]
   if lo<=int(raw)<=hi:values[key]=int(raw)
 return values

def retryable_join(trace):
 return ('checkpoint observer: AUTO VERIFY REJECT host state mismatch/stale boundary' in trace
         and 'AUTO VERIFIED source_frame=' not in trace
         and 'manual relay: device read seat=' not in trace)

class RejectedJoin(RuntimeError):
 pass

def run(a):
 # Retry only an explicit pre-admission proof mismatch. A new native
 # process gets a separate directory, socket and proof. Never resume
 # a rejected simulation, or reconnect an active player on disconnect.
 try:
  return run_session(argparse.Namespace(**vars(a)))
 except RejectedJoin:
  print('Match changed during verification. Retrying once with a new session.',flush=True)
  time.sleep(1)
  return run_session(a,retry=True)

def run_session(a,retry=False):
 if a.stress_lag:assert a.manual_seat
 if a.motion_probe:assert a.manual_seat and not a.pad_probe
 if a.pad_probe:assert a.manual_seat
 if a.demo_fighter:assert a.manual_seat
 if a.manual_seat:
  assert a.independent
  if not retry:contain_local_demo()
 assert re.fullmatch(r'[A-Za-z0-9_-]+',a.label) and 1<=a.port<=65535
 root=Path(sys.executable).resolve().parents[1] if getattr(sys,'frozen',False) else Path(__file__).resolve().parents[2]
 session=root/'port/build/tag-online'/a.label
 label=a.label+('/retry' if retry else '')
 out=root/'port/build/tag-online'/label
 if retry and (session/'stop.request').exists():return
 out.mkdir(parents=True,exist_ok=bool(getattr(sys,'frozen',False)) and not retry)
 nonce=uuid.uuid4().hex[:16];finish=out/'direct.finish';logpath=out/'runtime.log'
 cmd=[sys.executable,'-u',str(root/'port/tests/tag_online_runtime.py'),'--bt4','--exe',str((root/'port/build/bt3.exe').resolve()),'--data',str(a.data.resolve()),'--players','2','--spectators','1','--size','2,2' if a.fighters==4 else '2,3' if a.fighters==5 else '5,5','--case','103','--frames','18000','--timeout','260','--checkpoint-watch','--checkpoint-watch-apply','--checkpoint-watch-follow','--checkpoint-direct-source','--checkpoint-direct-entry',str(a.entry),'--checkpoint-verify-end',str(a.end),'--finish-file',str(finish),'--label',label+'/clients','--port',str(a.port),'--lag','--input','--input-spread']
 flags=['DISC_BUILD_TEST','BOUNDARY_ONLY','WHOLE_LIVE_TEST','WIRE_CLOCK_TEST','DIRECT_PRODUCER_TEST','NATURAL_PRODUCER_TEST','ROSTER','CONTROL_TEST','STAGE_RIGID','AURA_RESTORE','DISC_POOL_TEST','FRAME_AUDIT','BATTLE_PLAN_TEST','WHOLE_APPLY_TEST','COMBINED_IMPACT_RESTORE_TEST','EFFECT_PLAN_TEST','PARTICLE_POOL_TEST','EMITTER_RUNTIME_TEST','EMITTER_LIVE_TEST','AUTO_VERIFY','WHOLE_REFRESH_TEST','STREAM_RECOVERY_TEST']
 if a.preview_role and (getattr(sys,'frozen',False) or os.environ.get('BT3_FFA_TEST_SETTINGS')):
  path=root/'settings.txt' if getattr(sys,'frozen',False) else Path(os.environ['BT3_FFA_TEST_SETTINGS'])
  for key,value in preview_settings(path).items():
   if key=='game_speed':
    if a.preview_role=='host':cmd+=['--host-speed',str(value),'--guest-speed',str(value)]
   else:cmd+=['--setting',f'{key}={value}']
  if a.preview_role=='host':cmd+=['--env','BT3_FFA_HOST_SETTINGS='+str(path)]
 if getattr(sys,'frozen',False):
  assert a.preview_role
  cmd[1:3]=['--runtime']
  cmd[cmd.index('--exe')+1]=str(root/'engine/PreviewGame.exe')
  cmd+=['--env','BT3_PREVIEW_ADDRESS='+a.preview_address,'--env','BT3_DEMO_FULL_ONLY=1']
 if a.preview_role:
  assert a.manual_seat and not a.preview_server and sys.platform=='win32'
  import msvcrt
  cmd+=['--preview-role',a.preview_role]
  cmd+=['--env','BT3_FFA_RESTART_FILE='+str(session/'map.request')]
  if a.preview_role=='host':cmd+=['--paced']
  else:
   cmd+=['--client-env','watch0:BT3_FFA_LEAVE_FILE='+str(session/'stop.request')]
   if not getattr(sys,'frozen',False) and os.environ.get('BT3_FFA_STICK_PROBE'):
    cmd+=['--client-env','watch0:BT3_STICK_TEST=26000,0,0,0,0,0']
   if os.environ.get('FFA_ADMIN_PATH'):
    cmd+=['--client-env','watch0:BT3_FFA_ADMIN_FILE='+os.environ['FFA_ADMIN_PATH']]
   if os.environ.get('BT3_TAG_PHYSICS_TRACE')=='1':
    cmd+=['--client-env','watch0:BT3_TAG_PHYSICS_TRACE=1']
   if os.environ.get('FFA_PARENT_WINDOW'):
    cmd+=['--client-env','watch0:BT3_FFA_PARENT='+os.environ['FFA_PARENT_WINDOW']]
   if getattr(sys,'frozen',False):
    cmd+=['--client-env','watch0:BT3_MODS='+os.getenv('BT3_MODS',str(root/'mods')),
          '--client-env','watch0:BT3_MODS_SETTINGS='+os.getenv('BT3_MODS_SETTINGS',str(root/'mods-settings.txt'))]
   if getattr(sys,'frozen',False) or os.environ.get('BT3_FFA_TEST_SETTINGS'):
    cmd+=['--client-env','watch0:BT3_FFA_LOCAL_SETTINGS='+str(path)]
  cmd+=['--env','BT3_PERSISTENT_FFA=1','--env','BT3_CHECKPOINT_PRELOAD_QUEUE=1']
  if not getattr(sys,'frozen',False) and os.environ.get('BT3_FFA_STOCK_R3_TEST')=='1':
   cmd+=['--env','BT3_DEMO_FULL_ONLY=1']
  if not getattr(sys,'frozen',False) and os.environ.get('BT3_FFA_KO_PROBE') in ('1','2'):
   cmd+=['--env','BT3_FFA_KO_PROBE='+os.environ['BT3_FFA_KO_PROBE'],'--env','BT3_DEMO_FULL_ONLY=1']
  if a.fighters>=5 and not getattr(sys,'frozen',False):
   cmd+=['--env','BT3_TAG_HIT_TRACE=1']
  if a.fighters>=5:
   cmd+=['--env','BT3_CHECKPOINT_THIRD_SEAT=1']
   # Preload waiting connections and overlap verified transfer with capture.
   # All parties still verify the same checkpoint before taking control.
   for option in ('SHORT_TAIL_TEST','EARLY_UPLOAD','OVERLAP_CAPTURE','PARALLEL_FILES','SWAP_WINDOW'):
    cmd+=['--env','BT3_CHECKPOINT_'+option+'=1']
  score_offset=0
  waiting_announced=False
  board={i:[0,0] for i in range(a.fighters)}
  controls=out/'bots.bin' if a.preview_role=='host' else None
  console=PreviewConsole(board,controls)
  if controls:
   roster=[-1]*a.fighters
   console.names={int(line.split('\t')[0]):line.partition('\t')[2].strip().replace('\t',' ')
                  for line in (a.data/'native-roster.tsv').read_text(encoding='utf-8-sig').splitlines()
                  if line.split('\t')[0].isdigit() and int(line.split('\t')[0])<250}
   for i,raw in zip(console.order,os.environ.get('FFA_BOT_CHOICES','').split(',')):
    if raw and int(raw) in console.names:roster[i]=int(raw)
   cmd+=['--env','BT3_FFA_BOT_ROSTER='+','.join(map(str,roster))]
  if controls and os.environ.get('FFA_STAGE_GRID'):
   console.maps=tuple(map(int,os.environ['FFA_STAGE_GRID'].split(',')))
   if a.map_id not in console.maps:raise ValueError('Unavailable map')
  if controls and getattr(a,'starting_bots',None) is not None:
   console.count=len(a.starting_bots)
   console.levels=dict(zip(console.order,a.starting_bots))
   console.sync_bots()
  if controls and os.environ.get('FFA_CONTROL_PATH'):
   console.menu_file=Path(os.environ['FFA_CONTROL_PATH']+'.list')
   console.roster=roster
   console.sync_bots()
  if controls and not getattr(sys,'frozen',False) and os.getenv('BT3_FFA_TEST_FILL')=='1':
   console.bot_command('fill 10')
  if controls:cmd+=['--env','BT3_FFA_BOTS='+str(controls),'--env','BT3_FFA_MAP='+str(a.map_id)]
  if a.preview_role=='host':print('Press ~ in this console for server commands.',flush=True)
  print('Starting '+a.preview_role+' on this PC. Press Q in this console to stop.',flush=True)
 if a.preview_server:
  assert a.manual_seat and sys.platform=='win32'
  import msvcrt
  cmd+=['--preview-server']
  ready=out/'clients/server.ready'
  join=out/'clients/join.request'
  opened=None
  print('Starting local server. Wait for the join prompt.',flush=True)
 if a.pad_lead and not a.manual_seat:
  assert a.dual_custom and a.dual_sustain
  cmd+=['--env','BT3_CHECKPOINT_PAD_AUDIT=1','--env',f'BT3_CHECKPOINT_PAD_LEAD={a.pad_lead}']
 if a.cold:
  assert not a.reserved and bool(a.original)==a.rejoin and a.recipe and a.independent
  for flag in ('COLD_TEST','SWAP_TEST','BOLT_TEST'):
   cmd+=['--env','BT3_CHECKPOINT_'+flag+'=1']
 if a.original:
  assert (a.reserved or a.cold) and a.original.is_file() and a.original.read_bytes()!=a.warrior.read_bytes()
  cmd+=['--env','BT3_CHECKPOINT_SWAP_TEST=1']
 if a.reserved:
  cmd+=['--env','BT3_CHECKPOINT_BOLT_TEST=1']
  assert a.recipe and a.warrior
  cmd+=['--env','BT3_CHECKPOINT_RESERVED_PACKAGE='+str((a.original or a.warrior).resolve())]
 if a.recipe:
  assert a.warrior and a.recipe.is_file() and not a.mismatch
  cmd+=['--env','BT3_CHECKPOINT_LIVE_RECIPE=1','--env','BT3_WARRIOR_NATIVE_HEAD_TEST=1','--env','BT3_WARRIOR_NATIVE_BODY_TEST=1','--client-env','watch0:BT3_CHECKPOINT_RECIPE_PATH='+str(a.recipe.resolve())]
 if a.fallback:assert a.recipe
 if a.mismatch:assert a.warrior and a.mismatch.is_file()
 if a.warrior:
  assert a.independent and (not a.rejoin or a.reserved or a.cold) and a.warrior.is_file()
  for role in ('host','guest','watch0'):
   if a.recipe and role!='watch0':continue
   local=out/(role+'.wnp')
   local.write_bytes((a.mismatch if a.mismatch and role=='watch0' else a.warrior).read_bytes())
   cmd+=['--client-env',role+':BT3_CHECKPOINT_WARRIOR_FILE='+str(local)]
 if a.rejoin:
  assert a.end in (2400,3000,3600,4800) and a.entry==1
  a.independent=True
  cmd+=['--checkpoint-rejoin']
 if a.independent:
  a.seat=True
  cmd+=['--env','BT3_CHECKPOINT_INDEPENDENT_SEAT=1']
 if a.seat:
  a.combat=True
  cmd+=['--env','BT3_CHECKPOINT_SEAT_TEST=1']
  if a.manual_seat:
   assert a.independent and not (a.dual or a.warrior or a.rejoin)
   a.adaptive=a.lean=a.fast_prepare=a.recent=True
   if not a.stress_lag:
    cmd.remove('--lag')
    cmd+=['--env','BT3_RELAY_RESPONSIVE=1','--client-env','watch0:BT3_RELAY_TIMING=1']
    if a.view_pacing=='tight':cmd+=['--client-env','watch0:BT3_RELAY_TIGHT_VIEW=1']
   lead=a.pad_lead or (24 if a.stress_lag else 12 if a.preview_role else 16)
   cmd+=['--client-env',f'watch0:BT3_CHECKPOINT_PAD_LEAD={lead}']
   if a.motion_probe:cmd+=['--env','BT3_CHECKPOINT_MOTION_PROBE=1']
   if a.pad_probe:
    buttons=','.join(f'{t}:triangle' for t in range(120,6000,120))
    if a.preview_role and a.fighters>=5 and not getattr(sys,'frozen',False):
     # Leave the join period lightly loaded, then alternate charge and fire.
     events=[(t,'triangle') for t in range(180,1800,240)]
     for start in range(1800,13000,800):
      events.extend((start+i,'l2') for i in range(0,48,4))
      events.extend([(start+36,'triangle'),(start+320,'triangle'),(start+480,'triangle')])
     if os.environ.get('BT3_FFA_MIXED_INPUT')=='1':
      buttons=','.join(f'{t}:{key}' for t,key in sorted(events))
     else:
      buttons=','.join(f'{t}:triangle' for t in range(180,int(os.environ.get('BT3_FFA_VOLLEY_END','6300')),24))
    if not getattr(sys,'frozen',False) and os.environ.get('BT3_FFA_STOCK_R3_TEST')=='1':
     cmd+=['--client-env','watch0:BT3_CHECKPOINT_FORM_PROBE=1']
     if os.environ.get('BT3_FFA_FORM_CHARGE'):
      cmd+=['--client-env','watch0:BT3_CHECKPOINT_FORM_CHARGE=1']
     buttons='0:r3'
    cmd+=['--client-env','watch0:BT3_PAD='+buttons]
   cmd+=['--env','BT3_LOCAL_RELAY_DEMO=1','--gpu-client','watch0','--env','BT3_CHECKPOINT_PAD_AUDIT=1','--env','BT3_CHECKPOINT_DUAL_SEAT=1']
  else:cmd+=['--client-env','watch0:BT3_CHECKPOINT_SEAT_SCRIPT=1']
 if a.preview_role and not getattr(sys,'frozen',False) and os.environ.get('BT3_FFA_TRACE_JOIN')=='1':
  cmd+=['--env','BT3_FFA_TRACE_JOIN=1','--env','BT3_NET_DIAG=1','--env','BT3_CHECKPOINT_TRACE_FRAME=4294967295']
 if a.combat:cmd+=['--env','BT3_CHECKPOINT_COMBAT_INPUT=1']
 for flag in flags:cmd+=['--env','BT3_CHECKPOINT_'+flag+'=1']
 # A backfilled transfer can still be replaying at the old fixed
 # diagnostic endpoint. Keep measuring live proofs every 30 ticks and
 # leave the lead limit intact, but allow time to drain older input.
 audit_end=4800 if a.preview_role and a.fighters>=5 else a.end
 for k,v in {'BT3_CHECKPOINT_STAGE_OBJECTS':'1','BT3_CHECKPOINT_HISTORY_FRAMES':'0','BT3_CHECKPOINT_CONTINUE_UNTIL':str(audit_end),'BT3_WARRIOR_MODELS':'1' if a.reserved or a.cold else '0','BT3_MODS':str(root/'port/build/checkpoint-probe/no-camera-mods'),'BT3_MODS_SETTINGS':''}.items():cmd+=['--env',k+'='+v]
 for role in ('host','guest','watch0'):
  settings={'BT3_CHECKPOINT_CONTINUATION_OUT':str(out/(role+'.tail')),'BT3_CHECKPOINT_EFFECT_AUDIT':str(out/(role+'.effects.jsonl'))}
  if role=='host':settings.update(BT3_CHECKPOINT_OBSERVER_HOST='1',BT3_CHECKPOINT_WIRE_SEND='1',BT3_CHECKPOINT_FEED_SEND='1',BT3_CHECKPOINT_FRESH_TAIL='1',BT3_CHECKPOINT_FRESH_PUBLISH='1',BT3_CHECKPOINT_WHOLE_OUT=str(out/'fresh-host.boundary'),BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST='1',BT3_CHECKPOINT_PERIODIC_INTERVAL='256' if a.rapid_capture or (a.preview_role and a.fighters>=5) else '300' if a.recent else '512',BT3_CHECKPOINT_PERIODIC_LIMIT='4',BT3_CHECKPOINT_LIVE_OUT=str(out/'source.live'),BT3_CHECKPOINT_RUN_NONCE=nonce)
  if role=='watch0':settings.update(BT3_CHECKPOINT_OBSERVER='1',BT3_CHECKPOINT_OBSERVER_APPLY='1',BT3_CHECKPOINT_OBSERVER_FOLLOW='1',BT3_CHECKPOINT_APPLY_FEED='1',BT3_CHECKPOINT_WIRE_RECEIVE=str(out/'received'),BT3_CHECKPOINT_FEED_RECEIVE=str(out/'received.feed'),BT3_CHECKPOINT_FEED_COUNT='1024',BT3_CHECKPOINT_FEED_DELAY_FRAMES='0',BT3_CHECKPOINT_WHOLE_FRESH_IN='@tcp',BT3_CHECKPOINT_LATER_RESTORE='1',BT3_CHECKPOINT_SELF_PREPARE_TEST='1',BT3_CHECKPOINT_MINIMAL_SCENE_TEST='1',BT3_CHECKPOINT_OBSERVER_RELEASE=str(out/'unused.release'))
  for k,v in settings.items():cmd+=['--client-env',role+':'+k+'='+v]
 if a.fast_prepare and a.cold:
  assert a.rejoin and not a.warm_delay and not a.adaptive and not a.dual
  cmd+=['--client-env','watch0:BT3_CHECKPOINT_FAST_PREPARE_TEST=1',
        '--client-env','watch0:BT3_CHECKPOINT_LEAN_RECEIVER_TEST=1']
 if a.rejoin:
  for item in cmd.copy():
   if item.startswith('watch0:'):
    if a.original and ':BT3_CHECKPOINT_WARRIOR_FILE=' in item:
     cmd+=['--client-env','watchEarly:BT3_CHECKPOINT_WARRIOR_FILE='+str(a.original.resolve())]
     continue
    if a.original and ':BT3_CHECKPOINT_RECIPE_PATH=' in item:
     cmd+=['--client-env','watchEarly:BT3_CHECKPOINT_RECIPE_PATH='+str(a.original.with_suffix('.wnr').resolve())]
     continue
    cmd+=['--client-env',(item.replace('watch0:', 'watchEarly:', 1) if ':BT3_CHECKPOINT_WARRIOR_FILE=' in item or ':BT3_CHECKPOINT_RECIPE_PATH=' in item else item.replace('watch0','watchEarly').replace('received','early-received'))]
  cmd+=['--client-env','watchEarly:BT3_CHECKPOINT_CONTINUE_UNTIL=1200']
 if a.dual_sustain:
  assert a.dual and a.reclaim
  cmd+=['--dual-sustain']
 if a.vacate_first:
  assert a.reclaim
  cmd+=['--checkpoint-vacate-first']
 if a.reclaim:
  assert a.dual and a.end in ((3000,3600) if a.repeat_seat else (2100,2400))
  a.drop_second=True
  cmd+=['--checkpoint-reclaim']
 if a.drop_second:
  assert a.dual
  cmd+=['--checkpoint-drop-second']
 if a.dual:
  assert a.independent and not a.warrior and not a.rejoin
  cmd+=['--checkpoint-dual','--env','BT3_CHECKPOINT_DUAL_SEAT=1']
  for item in cmd.copy():
   if item.startswith('watch0:'):cmd+=['--client-env',item.replace('watch0','watch1').replace('received','second-received')]
 if a.reclaim:
  for item in cmd.copy():
   if item.startswith('watch0:'):cmd+=['--client-env',item.replace('watch0','watchEarly').replace('received','early-received')]
  for client in ('watchEarly','watch1'):cmd+=['--client-env',client+':BT3_CHECKPOINT_CONTINUE_UNTIL=1200']
  cmd+=['--client-env','watchEarly:BT3_CHECKPOINT_KEEP_SEAT_TEST=1','--client-env','watch1:BT3_CHECKPOINT_KEEP_SEAT_TEST=1','--client-env','watch0:BT3_CHECKPOINT_STALE_PAD_TEST=1']
 if a.trace_frame:
  assert a.fast_prepare and a.repeat_seat and a.trace_frame==4540 and a.fighters==4 and a.repeat_at==4700 and a.recent
  cmd+=['--env','BT3_NET_DIAG=1','--env',f'BT3_CHECKPOINT_TRACE_FRAME={a.trace_frame}']
 if a.repeat_at==4820:
  assert a.repeat_seat and a.recent and a.fighters==10 and a.vacate_first
  cmd+=['--client-env','host:BT3_CHECKPOINT_RELEASE_BOUNDARY_TEST=1']
 if a.recent:
  assert a.fast_prepare
  cmd+=['--client-env','host:BT3_CHECKPOINT_RECENT_TEST=1']
 if a.fast_prepare and not a.cold:
  assert a.lean
  cmd+=['--client-env','watch0:BT3_CHECKPOINT_FAST_PREPARE_TEST=1']
 if a.lean:
  assert a.adaptive
  cmd+=['--client-env','watch0:BT3_CHECKPOINT_LEAN_RECEIVER_TEST=1']
 if a.adaptive:
  assert a.reclaim or a.manual_seat
  cmd+=['--client-env','watch0:BT3_CHECKPOINT_ADAPTIVE_TEST=1']
 if a.repeat_seat:
  assert a.fast_prepare and a.reclaim
  cmd+=['--repeat-seat','--repeat-at',str(a.repeat_at),'--env','BT3_CHECKPOINT_REPEAT_SEAT_TEST=1']
  for item in cmd.copy():
   if item.startswith('watch0:'):
    cmd+=['--client-env',item.replace('watch0','watchMiddle').replace('received','middle-received')]
 if a.overlap:
  assert a.cold and a.rejoin and not a.fourth and a.original
  cmd+=['--checkpoint-overlap']
 if a.fourth:assert a.third_package and a.end==4800
 if a.third_package:
  assert a.third and a.original and a.warrior and a.third_package.is_file()
  assert a.third_package.read_bytes() not in (a.original.read_bytes(),a.warrior.read_bytes())
 if a.third:
  assert a.cold and a.original and a.end==(4800 if a.fourth else 3600) and bool(a.third_package)==a.fallback
  # A separate final package intentionally uses the original stale recipe.
  final_package=a.third_package or a.original
  final_id=514 if a.third_package else 512
  cmd+=['--checkpoint-third']
  for i,item in enumerate(cmd.copy()):
   if not item.startswith('watch0:'):continue
   if ':BT3_CHECKPOINT_WARRIOR_FILE=' in item or ':BT3_CHECKPOINT_RECIPE_PATH=' in item:
    cmd+=['--client-env',item.replace('watch0:', 'watchMiddle:',1)]
    cmd[i]=item.split('=')[0]+'='+str((final_package if 'WARRIOR_FILE' in item else a.original.with_suffix('.wnr')).resolve())
   else:cmd+=['--client-env',item.replace('watch0','watchMiddle').replace('received','middle-received')]
  cmd+=['--client-env','watchMiddle:BT3_CHECKPOINT_CONTINUE_UNTIL=2400']
  a.recipe=a.original.with_suffix('.wnr')
  expected_ids=[512,513,final_id]
  if a.fourth:
   cmd+=['--checkpoint-fourth']
   for i,item in enumerate(cmd.copy()):
    if not item.startswith('watch0:'):continue
    mid=item.replace('watch0:', 'watchFallback:',1)
    if ':BT3_CHECKPOINT_WARRIOR_FILE=' in item:cmd[i]=item.split('=')[0]+'='+str(a.original.resolve())
    else:mid=mid.replace('received','fallback-received')
    cmd+=['--client-env',mid]
   cmd+=['--client-env','watchFallback:BT3_CHECKPOINT_CONTINUE_UNTIL=3600']
   final_id=512
   expected_ids.append(final_id)
 if a.post_swap:
  assert a.third and not a.fourth and not a.fallback and a.fighters==10
  cmd+=['--env','BT3_CHECKPOINT_POST_SWAP_TEST=1']
 if a.warm_delay:
  assert a.cold and a.rejoin and a.end>=3000
  cmd+=['--client-env','watch0:BT3_CHECKPOINT_WARM_DELAY_TEST=1']
 if a.drop_confirmation:a.drop_recipient=True
 if a.drop_recipient or a.unchanged:
  assert a.dual_custom and a.vacate_first and not (a.dual_edit or a.third_custom or (a.drop_recipient and a.unchanged))
 if a.swap_window:
  assert a.parallel_files
  cmd+=['--env','BT3_CHECKPOINT_SWAP_WINDOW=1']
 if a.drop_parallel:
  assert a.parallel_files and not a.drop_upload
  cmd+=['--drop-parallel']
 if a.parallel_files:
  assert a.overlap_capture
  cmd+=['--env','BT3_CHECKPOINT_PARALLEL_FILES=1']
 if a.overlap_capture:
  assert a.early_upload and a.recent and a.rapid_capture
  cmd+=['--env','BT3_CHECKPOINT_OVERLAP_CAPTURE=1']
 if a.early_upload:
  assert a.short_tail and a.concurrent_third
  cmd+=['--env','BT3_CHECKPOINT_EARLY_UPLOAD=1']
 if a.drop_upload:
  assert a.early_upload and not a.drop_prebuild
  cmd+=['--drop-upload']
 if a.rapid_capture:assert a.short_tail
 if a.short_tail:
  assert a.preload_queue and a.recent
  cmd+=['--env','BT3_CHECKPOINT_SHORT_TAIL_TEST=1']
 if a.drop_prebuild:
  assert a.preload_queue and a.concurrent_third
  cmd+=['--ordered-custom','--drop-prebuild']
 if a.preload_queue:
  assert a.concurrent_third or a.verify_overlap
  cmd+=['--env','BT3_CHECKPOINT_PRELOAD_QUEUE=1']
 if a.concurrent_third:assert a.third_custom and not (a.unchanged or a.drop_recipient)
 if a.third_custom:assert a.dual_custom and not a.dual_edit and a.fighters==10
 if a.verify_overlap:assert a.dual_custom and not (a.dual_edit or a.unchanged or a.third_custom or a.drop_recipient)
 if a.dual_edit:assert a.dual_custom and a.vacate_first
 if a.dual_custom:
  assert a.dual_sustain and a.recent and not a.repeat_seat
  # The first two arrivals verify early. Keep the surviving controller
  # active through the final audit using the existing 6000-frame script.
  for role in ('watchEarly','watch1'):
   cmd+=['--client-env',role+':BT3_CHECKPOINT_REPEAT_SEAT_TEST=1']
  for flag in ('DUAL_CUSTOM','COLD_TEST','SWAP_TEST','BOLT_TEST','LIVE_RECIPE'):
   cmd+=['--env','BT3_CHECKPOINT_'+flag+'=1']
  cmd+=['--env','BT3_WARRIOR_NATIVE_HEAD_TEST=1','--env','BT3_WARRIOR_NATIVE_BODY_TEST=1']
  cmd[cmd.index('BT3_WARRIOR_MODELS=0')]='BT3_WARRIOR_MODELS=1'
  cmd=[item.replace(':BT3_CHECKPOINT_CONTINUE_UNTIL=1200',f':BT3_CHECKPOINT_CONTINUE_UNTIL={a.end}') for item in cmd]
  cases=[('watchEarly','slot','slot'),('watch1','simple','simple'),('watch0','edited','slot')]
  if a.drop_recipient:
   assert a.fighters==10
   if a.drop_confirmation:cmd+=['--drop-confirmation','--env','BT3_CHECKPOINT_TEST_HOLD_ACK=1']
   cmd+=['--drop-recipient','--env','BT3_CHECKPOINT_THIRD_SEAT=1']
  if a.unchanged:
   cmd+=['--ordered-custom']
   cases[-1]=('watch0','slot','slot')
  if a.third_custom:
   cmd+=['--concurrent-third' if a.concurrent_third else '--interrupt-third','--env','BT3_CHECKPOINT_THIRD_SEAT=1']
   if not a.concurrent_third:cases[0]=('watchEarly','simple','simple')
  if a.dual_edit:
   # The simple fixture has no body lightning. Return with the effect
   # fixture and its edited display name, using a current matching recipe.
   cases=[('watchEarly','simple','simple'),('watch1','slot','slot'),('watch0','edited','edited')]
   cmd+=['--ordered-custom']
   raw=(a.dual_custom/'slot.wnr').read_bytes()
   assert raw.count(b'Slot 01')==2
   (out/'edited.wnr').write_bytes(raw.replace(b'Slot 01',b'Slot 02'))
  for role,package,recipe in cases:
   for key,file in [('WARRIOR_FILE',package+'.wnp'),('RECIPE_PATH',recipe+'.wnr')]:
    path=((out if file=='edited.wnr' else a.dual_custom)/file).resolve()
    assert path.is_file()
    cmd+=['--client-env',role+':BT3_CHECKPOINT_'+key+'='+str(path)]
   if role!='watch0':
    cmd+=['--client-env',role+':BT3_CHECKPOINT_FAST_PREPARE_TEST=1','--client-env',role+':BT3_CHECKPOINT_LEAN_RECEIVER_TEST=1']
 if a.spectate:
  assert a.preview_role=='player' and not a.demo_fighter
  cmd+=['--client-env','watch0:BT3_FFA_WATCH_ONLY=1']
 if a.spectate or a.demo_fighter or (a.preview_role=='host' and getattr(sys,'frozen',False)):
  for flag in ('DUAL_CUSTOM','COLD_TEST','SWAP_TEST','BOLT_TEST','LIVE_RECIPE'):
   cmd+=['--env','BT3_CHECKPOINT_'+flag+'=1']
  cmd+=['--env','BT3_WARRIOR_NATIVE_HEAD_TEST=1','--env','BT3_WARRIOR_NATIVE_BODY_TEST=1']
  cmd[cmd.index('BT3_WARRIOR_MODELS=0')]='BT3_WARRIOR_MODELS=1'
 if a.demo_fighter:
  folder=root/'port/build/checkpoint-probe'
  package=a.demo_fighter
  recipe='slot' if package=='edited' else package
  if package=='library':
   from tag_demo_library import choose,pack
   folder=pack(a.library,a.fighter_index,out,loadout=getattr(a,'loadout',None)) if a.library else choose(out)
   if folder is None:return
   package=recipe='selected'
  for key,file in [('WARRIOR_FILE',package+'.wnp'),('RECIPE_PATH',recipe+'.wnr')]:
   if key=='RECIPE_PATH' and package=='selected' and not (folder/file).exists():
    cmd+=['--env','BT3_DEMO_FULL_ONLY=1']
    continue
   assert (folder/file).is_file()
   cmd+=['--client-env','watch0:BT3_CHECKPOINT_'+key+'='+str(folder/file)]
 if a.edit_demo_copy:
  assert a.original and a.cold and a.third and not (a.third_package or a.overlap)
  cmd+=['--edit-demo-copy',str(a.edit_demo_copy.resolve())]
 (out/'command.json').write_text(json.dumps(cmd,indent=2)+'\n')
 with logpath.open('w') as log:
  proc=subprocess.Popen(cmd,cwd=root,stdout=log,stderr=subprocess.STDOUT,
                        creationflags=subprocess.CREATE_NO_WINDOW if os.environ.get('FFA_PARENT_WINDOW') and sys.platform=='win32' else 0)
  try:
   def transition(action):
    if action=='restart' or isinstance(action,tuple):
     # Notify connected game clients before the host process is torn down.
     request=session/'map.request'
     tmp=request.with_suffix('.tmp')
     tmp.write_bytes(bytes([action[1] if isinstance(action,tuple) else a.map_id]))
     tmp.replace(request)
     time.sleep(1.2)
     picks=[console.teams_by_slot.get(i,0) for i in console.bots]
     os.environ['FFA_RULES']=','.join(map(str,[console.teams,console.limit,console.balance,*picks,*([0]*(10-len(picks)))]))
     if os.environ.get('FFA_CONTROL_PATH'):
      os.environ['FFA_NEXT_BOTS']=','.join(f'{console.roster[i]}:{console.levels.get(i,console.level)}' for i in console.bots)
    return action
   startup_deadline=time.monotonic()+(650 if a.preview_role else 60)
   deadline=time.monotonic()+700;last=None;report=None;compared=False;announced=False
   while a.preview_role or time.monotonic()<deadline:
    if a.preview_role:
     if (session/"stop.request").is_file():return
     if a.preview_role=='player' and (session/'map.request').exists():return 'rejoin'
     if proc.poll() is not None:
      if a.preview_role=='player' and proc.returncode==0 and announced:return
      if a.preview_role=='player' and not announced and not retry:
       failed_log=out/'clients/bt4-watch0.log'
       trace=failed_log.read_text(errors='replace') if failed_log.is_file() else ''
       if retryable_join(trace):
        raise RejectedJoin(str(logpath))
      raise RuntimeError('Preview stopped. Check '+str(logpath))
     server=a.preview_role=='host'
     if server and os.environ.get('FFA_CONTROL_PATH'):
      request=Path(os.environ['FFA_CONTROL_PATH'])
      try:
       data=request.read_bytes()
       if data:
        request.unlink()
        action=console.menu(data)
        if action:return transition(action)
      except OSError:pass
     while (sys.stdin and sys.stdin.isatty()) and msvcrt.kbhit():
      key=msvcrt.getwch()
      if key in ('\0','\xe0'):
       msvcrt.getwch()
       continue
      if not server:
       if key.lower()=='q':return
       continue
      action=console.key(key)
      if action:return transition(action)
     path=out/'clients'/('bt4-host.log' if server else 'bt4-watch0.log')
     if server:
      console.tick()
      if console.restart_at is not None and time.monotonic()>=console.restart_at:return transition('restart')
     if server and path.exists():
      with path.open('rb') as events:
       events.seek(score_offset)
       for line in events:
        if not line.endswith(b'\n'):break
        score_offset+=len(line)
        if line.startswith(b'FFA round won ') and console.restart_at is None:
         print(line.decode('ascii',errors='replace').strip(),flush=True)
         console.restart_at=time.monotonic()+10
        if line.startswith((b'FFA score ',b'FFA label ')):preview_scores(line,board,console.score_names)
        elif line.startswith((b'FFA queue promote ',b'FFA distribution complete ',b'checkpoint fresh wire: PUBLISHED ',b'checkpoint periodic refusal: PASS frame=',b'tagnet: frame ')):
         console.event(line)
        elif line.startswith((b'dual offer ',b'dual drop ')):
         console.event(line)
         print(line.decode('ascii',errors='replace').strip(),flush=True)
     marker='checkpoint fresh wire: PUBLISHED serial=' if server else 'checkpoint observer: AUTO VERIFIED source_frame=' if a.spectate else 'manual relay: device read seat='
     progress=path.read_text(errors='replace') if not announced and path.exists() else ''
     if not server and not announced and any(reason in progress for reason in
        ('Could not reach the host.', 'Could not connect to the host.', 'Connection to the host was lost.')):
      raise SystemExit(17)
     if not waiting_announced and 'FFA group waiting' in progress:
      print('Fighter verified. Waiting for the other starting players (up to 120 simulation seconds for large groups, 60 for smaller ten-fighter groups, 15 otherwise).',flush=True)
      waiting_announced=True
     if marker in progress:
      announced=True
      print(f'Server ready. {8 if a.fighters==10 else 3 if a.fighters==5 else 2} player seats. Press Q to stop.' if server else 'Spectator active. F6 shows standings.' if a.spectate else 'Player seat active. Focus the game window.',flush=True)
     if not announced and time.monotonic()>startup_deadline:raise RuntimeError('Startup timed out. Check '+str(path))
     time.sleep(.15)
     continue
    if proc.poll()==22 and a.manual_seat and not (a.pad_probe or a.motion_probe):
     print('Demo closed early. You can restart it now.',flush=True)
     return
    assert proc.returncode is None, 'Runtime exited; inspect '+str(logpath)
    logs={r:(out/'clients'/('bt4-'+r+'.log')).read_text(errors='replace') if (out/'clients'/('bt4-'+r+'.log')).exists() else '' for r in ('host','guest','watch0')}
    if a.preview_server and ready.exists() and not join.exists():
     if opened is None:
      opened=time.monotonic()
      print('Battle running. Press J to join within 30 seconds or Q to stop.',flush=True)
     key=msvcrt.getwch().lower() if (sys.stdin and sys.stdin.isatty()) and msvcrt.kbhit() else ''
     if key=='q' or time.monotonic()-opened>=30:
      print('Closing local server.',flush=True)
      return
     if key=='j':
      join.touch()
      print('Joining the running match. Wait for Player seat active.',flush=True)
    if a.manual_seat and not announced and 'seat relay: ACTIVE' in logs['host']:
     announced=True
     print('Player seat active. Focus the game window to play.',flush=True)
    if a.manual_seat:assert 'checkpoint feed: REJECT' not in logs['watch0'], 'Manual receiver lost feed'
    if a.repeat_seat or (a.cold and a.fast_prepare):
     assert 'AUTO VERIFY REJECT' not in logs['watch0'], 'Second seat proof rejected'
     midlog=out/'clients/bt4-watchMiddle.log'
     if midlog.exists():assert 'AUTO VERIFY REJECT' not in midlog.read_text(errors='replace'), 'First seat proof rejected'
    archive_published(out,logs['host'],16 if a.short_tail else 64 if a.recent else 256)
    assert not any('tagnet test: FAIL' in text or 'checkpoint native feed: REJECT' in text or 'checkpoint whole retained: FAIL' in text for text in logs.values()),'Native restore failure'
    live=read_live(out/'source.live',nonce)
    if live and last is None:last=live;deadline=time.monotonic()+180
    clocks=[tuple(map(int,x)) for x in re.findall(r'checkpoint wire clock: PASS serial=(\d+) source_tick=(\d+) boundary=(\d+)',logs['watch0'])]
    if live and clocks and 'checkpoint observer: AUTO VERIFIED' in logs['watch0'] and not compared:
     assert 1<=len(clocks)<=3 and (a.cold or len(clocks)==1)
     for old,new in zip(clocks,clocks[1:]):
      assert all(i<j for i,j in zip(old,new)) and new[2]-old[2]==2*(new[1]-old[1])
     serial,tick,boundary=clocks[-1];assert serial>=a.entry
     if a.post_swap:assert (serial,tick,boundary)==(11,2591,6241)
     if a.warm_delay:
      assert len(clocks)>1 and 'checkpoint warm recovery: PASS' in logs['watch0']
      assert logs['watch0'].index('checkpoint warm recovery: PASS')<logs['watch0'].index('checkpoint observer: AUTO VERIFIED')
     target=boundary+2*(a.end-tick)+1
     if live['head']<target+13:time.sleep(.02);continue
     streams={r:read_stream(out/(r+'.tail'),a.end,31 if r!='watch0' else tick) for r in logs}
     states=[compare_observations(streams['host'],streams[r],a.end,out/(r+'-state-comparison.json'),from_tick=31 if r=='guest' else tick) for r in ('guest','watch0')]
     fx={r:read_audit(out/(r+'.effects.jsonl'),a.end,31,31 if r!='watch0' else tick) for r in logs}
     effects=[compare_effects(fx['host'],fx[r],a.end,out/(r+'-effect-comparison.json'),from_tick=31 if r=='guest' else tick) for r in ('guest','watch0')]
     assert all(v['match'] for v in states+effects),(states,effects)
     report=dict(passed=True,received_clocks=clocks,through=a.end,entry_generation=serial,entry_tick=tick,boundary=boundary,states=states,effects=effects,source_frame_at_comparison=live['frame'],combat_inputs=a.combat,scope='Direct producer with scheduled pad controls and one stock spectator' if a.combat else 'Live archive-free native producer and one stock spectator; supported idle scene, no active-player admission or arbitrary attack coverage')
     if a.combat:report['projectiles']=projectile_evidence(fx['watch0'],tick)
     compared=True;print('PASS independent direct producer state/effects through',a.end,flush=True)
    if compared:
     progress=re.findall(r'checkpoint observer: FOLLOW PROGRESS consumed_delta=(\d+).*?cache_rows=(\d+)',logs['watch0'])
     if progress:
      delta,cache=map(int,progress[-1]);assert delta>=2*(a.end-report['entry_tick'])+600 and cache<=600
      pubs=[tuple(map(int,x)) for x in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',logs['host'])]
      starts=[tuple(map(int,x)) for x in re.findall(r'checkpoint direct producer: START epoch=(\d+) boundary=(\d+) tick=(\d+) archive=0 history_wait=0',logs['host'])];assert len(starts)==1
      validate_publications(pubs,starts[0][1],starts[0][2]);assert len(pubs)>=3 and (report['entry_generation'],report['boundary'],report['entry_tick']) in pubs
      if a.cold and a.recent:
       assert 'interval=300' in logs['host']
       tails=set(map(int,re.findall(r'FILE CONFIRMED boundary=(\d+) count=64 ',logs['host'])))
       assert all(bound in tails for _,bound,_ in pubs)
       report['custom_checkpoint_rows']=64
      assert live and live['frame']>report['source_frame_at_comparison'] and live['head']-live['oldest']<=600
      assert (out/'received.boundary').read_bytes()==(out/('source-generation-'+str(report['entry_generation'])+'.boundary')).read_bytes()
      for role in ('host','guest'):
       assert 'checkpoint history: battleTick=1 boundaryBattleTick=30 logicalTick=1' in logs[role] and 'archive=0 history_wait=0' in logs[role]
       assert 'checkpoint disc build: EXPORT PASS' not in logs[role] and 'checkpoint live capture: candidate' not in logs[role] and 'checkpoint stage rigid: EXPORT PASS' not in logs[role]
      assert not (out/'unused.release').exists()
      rollbacks={r:max(map(int,re.findall(r'rollbacks (\d+)',logs[r])),default=0) for r in ('host','guest')}
      if not a.manual_seat or a.stress_lag:assert all(v>0 for v in rollbacks.values()), 'Changing-input native run must actually roll back on both peers'
      report.update(publications=pubs,consumed_delta=delta,cache_rows=cache,source_advancement=live['frame']-report['source_frame_at_comparison'],rollbacks=rollbacks)
      if a.mismatch:
       assert all('FFA package verified bytes=' in v for v in logs.values())
       assert 'FFA confirmation ticket=1 match=1' in logs['guest']
       assert 'FFA confirmation ticket=1 match=0' in logs['watch0']
       denied,=map(int,re.findall(r'FFA confirmation rejected frame=(\d+)',logs['host']))
       assert live['frame']>denied+120
       assert all(s not in logs['host'] for s in ('FFA confirmed','seat relay: OFFER','seat relay: ACTIVE'))
       report.update(rejection_frame=denied,continued=live['frame']-denied,scope='Mismatched preloaded package kept spectator out of control')
      elif a.third_custom:
       host=logs['host']
       if a.concurrent_third:
        partial=None
        first=int(re.search(r'FFA confirmed ticket=1 frame=(\d+)',host)[1])
        waiting={int(i):int(t) for i,t in re.findall(r'FFA queue wait order=(\d+) frame=(\d+)',host)}
        if a.drop_prebuild:
         for order in (2,3):
          assert f'FFA prebuild disconnect order={order} running=1 ' in host
          assert f'FFA retired prebuild order={order} ' in host
          assert f'FFA prebuild consumed order={order} ' not in host
          assert f'FFA queue promote order={order} ' not in host
         report['interrupted_builds']=[2,3]
        if a.drop_upload:
         assert set(waiting)=={2,3,4} and max(waiting[2],waiting[3])<first,waiting
         assert 'FFA retired prebuild order=3 ' in host and 'FFA queue promote order=3 ' not in host
         assert 'FFA prebuild consumed order=3 ' not in host
         partials=re.findall(r'FFA queued progress order=3 bytes=(\d+) total=(\d+)',host)
         assert len(partials)==1 and 0<int(partials[0][0])<int(partials[0][1])
         report['aborted_upload']=partials[0]
        else:
         assert set(waiting)==({2,3,4,5} if a.drop_prebuild else {2,3}) and max(waiting.values())<first,waiting
        if a.early_upload:
         last=5 if a.drop_prebuild else 4 if a.drop_upload else 3
         sent,=map(int,re.findall(rf'FFA queued upload order={last} frame=(\d+)',host))
         (promoted,received,total),=[tuple(map(int,m)) for m in re.findall(rf'FFA prebuild consumed order={last} verified=0 frame=(\d+) queued_bytes=(\d+) total=(\d+)',host)]
         assert sent<promoted and 0<received<=total
         report['upload_overlap']=dict(frames=promoted-sent,received=received,total=total)
        report['queued_before_confirmation']=waiting
       else:
        partial,=re.findall(r'FFA partial upload discarded received=(\d+) total=(\d+)',host)
        assert 0<int(partial[0])<int(partial[1])
        forward,=re.findall(r'FFA abandoned forwarding offset=(\d+) size=(\d+)',host)
        assert 0<int(forward[0])<int(forward[1])
        before,after=host.split('FFA abandoned stream drained')
        assert 'FFA staged replacement character=513' not in before and 'dual offer seat=4' not in before
        assert after.count('FFA staged replacement character=513')==1
        report['abandoned_forward']=forward
       assert host.count('FFA confirmed ticket=')==3 and 'seat relay: FAIL' not in host
       offers=[tuple(map(int,m)) for m in re.findall(r'dual offer seat=(\d+) start=(\d+) ticket=(\d+)',host)]
       final_slot=2 if a.drop_parallel else 4
       assert [(slot,ticket) for slot,_,ticket in offers]==[(2,1),(3,2),(final_slot,3)]
       if a.swap_window:
        origin=int(re.search(r'checkpoint direct producer: START epoch=\d+ boundary=(\d+) tick=1 ',host)[1])-2
        rows=re.findall(r'FFA handoff ticket=(\d+) confirmed=(\d+) swap=(\d+) lead=(\d+)',host)
        advances={}
        for offer,row in zip(offers,rows,strict=True):
         pad,start,ticket=offer
         number,confirmed,swap,lead=map(int,row)
         earliest=confirmed+12
         old=earliest+(origin+4-earliest)%60
         assert number==ticket and confirmed+lead==start==swap+49
         assert earliest<=swap<=old and (swap-origin)%60 in range(4,15,2)
         assert swap==min(t for t in range(earliest,old+1) if (t-origin)%60 in range(4,15,2))
         if old>swap:advances[ticket]=old-swap
         for peer in (host,logs['guest']):
          matches=re.findall(rf'FFA bound character=\d+ pad={pad} source=(\d+) scheduled={swap}\b',peer)
          assert matches and all(swap<=int(t)<start for t in matches),(offer,matches)
        assert advances=={int(i):int(n) for i,n in re.findall(r'FFA earlier swap ticket=(\d+) saved=(\d+)',host)}
        report['earlier_swaps']=advances
       start=offers[2][1];leave=start+360
       assert re.findall(r'dual leave seat=(\d+) at=(\d+)',host)==[(str(final_slot),str(leave))]
       clients=[logs['watch0']]
       for role in ('watchEarly','watch1'):
        log=(out/f'clients/bt4-{role}.log').read_text(errors='replace')
        if a.drop_parallel and 'dual control seat=2 ' in log:
         assert 'FFA confirmation ticket=3 ' not in log
         continue
        clients.append(log)
        entry,=map(int,re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=(\d+)',log))
        states=compare_observations(streams['host'],read_stream(out/(role+'.tail'),a.end,entry),a.end,from_tick=entry)
        effects=compare_effects(fx['host'],read_audit(out/(role+'.effects.jsonl'),a.end,31,entry),a.end,from_tick=entry)
        assert states['match'] and effects['match'],(states,effects)
        report[role]=[states,effects]
       if a.concurrent_third:
        report['fallback_profile']=fallback_profile(host,[logs['guest']]+clients[1:],5 if a.drop_prebuild else 4 if a.drop_upload else 3,int(a.drop_parallel))
       for log in [host,logs['guest']]+clients:
        if not a.concurrent_third:assert 'FFA reused verified character=512' in log
        assert f'FFA bound character={514 if a.concurrent_third else 513} pad={final_slot} ' in log
        for seat in (2,3):
         fighter=513 if a.concurrent_third and seat==3 else 512
         assert re.search(rf'FFA (?:prepared|bound|unchanged) character={fighter} pad={seat} ',log)
        if log!=host:assert 'FFA confirmation ticket=3 match=1' in log
        if log!=logs['watch0']:assert 'FFA fallback verified=1' in log
       actions={}
       actors=[(2,'KI'),(3,'SECOND')]
       if not a.drop_parallel:actors.append((4,'THIRD'))
       for seat,actor in actors:
        shots=list(map(int,re.findall(rf'dual shot seat={seat} at=(\d+)',host)))
        if a.drop_parallel and seat==2:
         lost,=map(int,re.findall(r'dual drop seat=2 frame=(\d+)',host))
         assert lost<start and any(start<=t<leave for t in shots)
         assert not any(lost+60<=t<start or t>=leave for t in shots)
        elif seat==4:assert min(shots)>=start and max(shots)<leave
        else:assert min(shots)<start and max(shots)>leave
        actions[seat]=[match_relay_actions(host,log,start,leave+40,actor,logs['guest']) for log in clients]
       report.update(partial=partial,offers=offers,actions=actions,scope='Three overlapping custom clients with full fallback' if a.concurrent_third else 'Three independent custom seats with duplicate selection and interrupted upload retry')
      elif a.reclaim:
       host=logs['host']
       early,dead=[(out/f'clients/bt4-{name}.log').read_text(errors='replace') for name in ('watchEarly','watch1')]
       assert all('AUTO VERIFIED' in log and 'FAIL' not in log for log in (early,dead))
       assert host.count('ACCEPT role=10 mask=31' if a.drop_recipient else 'ACCEPT role=10 mask=15')==(4 if a.repeat_seat else 3) and 'seat relay: FAIL' not in host
       offers=[tuple(map(int,m)) for m in re.findall(r'dual offer seat=(\d+) start=(\d+) ticket=(\d+)',host)]
       assert [t for _,_,t in offers]==([1,2,3,4] if a.repeat_seat else [1,2,3]) and {o[0] for o in offers[:2]}=={2,3}
       (lost,drop),=[tuple(map(int,m)) for m in re.findall(r'dual drop seat=(\d+) frame=(\d+)',host)]
       slot,start,_=offers[-1]
       if a.adaptive:
        (proof,head),=[tuple(map(int,m)) for m in re.findall(r'adaptive seat: proof at=(\d+) head=(\d+)',logs['watch0'])]
        assert 0<head-proof<=60 and proof<start<target
        assert (proof<drop<start if a.drop_confirmation else drop<proof)
        assert f'AUTO VERIFIED source_frame={proof} ' in logs['watch0']
        if a.recent:
         assert f'FILE CONFIRMED boundary={boundary} count=64 ' in host
         assert 'interval=300' in host
         if a.trace_frame:
          assert report['entry_tick']==1741,report['entry_tick']
          report['matched_impact_draws']=compare_impact_draws(out)
         if a.repeat_at==4820:
          assert report['entry_tick']==1846,report['entry_tick']
        report.update(proof=proof,head=head,frames_to_control=start-drop,replayed=proof-boundary)
        if a.lean:
         faults=re.findall(r'whole native roundtrip: PASS stage=\d+ fault=(\d+) actors=\d+ frame=(\d+)',logs['watch0'])
         assert faults==[(str(i),str(boundary)) for i in range(1,9)],faults
         assert 'whole native roundtrip: FAIL' not in logs['watch0']
         report['restore_fault_checks']=len(faults)
       if a.dual_sustain:
        # Require both controllers to produce distinct fire cycles before
        # disconnect. Rollbacks may repeat an input within the same cycle.
        spans={}
        for seat,begin,_ in offers[:2]:
         hits={int(t) for t in re.findall(rf'dual shot seat={seat} at=(\d+)',host.split('dual drop seat=')[0]) if int(t)<drop}
         # Ignore already queued future input beyond the disconnect.
         assert hits and begin<=min(hits) and max(hits)<drop and max(hits)-min(hits)>=120
         assert all(10<=(t-begin+(60 if seat==3 else 0))%120<22 for t in hits)
         spans[seat]=[min(hits),max(hits)]
        report['pre_disconnect_shots']=spans
       survivor=5-slot
       if f'dual control seat={slot} ' in early:early,dead=dead,early
       assert slot==lost==(2 if a.vacate_first else 3) and offers[1][1]<drop<start
       for log,seat in [(dead,lost),(early,survivor),(logs['watch0'],lost)]:
        assert f'dual control seat={seat} ' in log
       assert f'dual stale probe seat={slot} frame={start}' in logs['watch0']
       leave=start+(480 if slot==3 else 360)
       assert f'dual leave seat={slot} at={leave}' in host and f'dual leave seat={survivor} ' not in host
       after=host.split('dual drop seat=')[1]
       if a.repeat_seat:
        first_slot,first_start,_=offers[2]
        first_end=first_start+(480 if slot==3 else 360)
        assert first_slot==slot and drop<first_start<first_end<start and start>a.repeat_at
        assert re.findall(rf'dual leave seat={slot} at=(\d+)',host)==[str(first_end),str(leave)]
        before,after=after.split(f'dual leave seat={slot} at={first_end}')
        first_shots=list(map(int,re.findall(rf'dual shot seat={slot} at=(\d+)',before)))
        assert first_shots and all(first_start<=t<first_end and 10<=(t-first_start+(60 if slot==3 else 0))%120<22 for t in first_shots)
        mid=(out/'clients/bt4-watchMiddle.log').read_text(errors='replace')
        assert 'FAIL' not in mid and f'dual stale probe seat={slot} frame={first_start}' in mid
        (serial1,tick1,bound1),=[tuple(map(int,m)) for m in re.findall(r'checkpoint wire clock: PASS serial=(\d+) source_tick=(\d+) boundary=(\d+)',mid)]
        assert serial1<serial and bound1<boundary and (serial1,bound1,tick1) in pubs
        assert (out/'middle-received.boundary').read_bytes()==(out/f'source-generation-{serial1}.boundary').read_bytes()
        assert f'whole native roundtrip: PASS stage=8 fault=8 actors={a.fighters} frame={bound1}' in mid
        (mid_proof,mid_head),=[tuple(map(int,m)) for m in re.findall(r'adaptive seat: proof at=(\d+) head=(\d+)',mid)]
        assert 0<mid_head-mid_proof<=60 and drop<mid_proof<first_start
        assert f'AUTO VERIFIED source_frame={mid_proof} ' in mid
        assert f'dual stale probe seat={slot} frame={first_start}' in mid
        assert re.findall(r'whole native roundtrip: PASS stage=\d+ fault=(\d+) actors=\d+ frame=(\d+)',mid)==[(str(i),str(bound1)) for i in range(1,9)]
        report['frames_to_control']=first_start-drop
        report['second_control_after_leave']=start-first_end
        mid_states=compare_observations(streams['host'],read_stream(out/'watchMiddle.tail',a.end,tick1),a.end,from_tick=tick1)
        mid_fx=compare_effects(fx['host'],read_audit(out/'watchMiddle.effects.jsonl',a.end,31,tick1),a.end,from_tick=tick1)
        assert mid_states['match'] and mid_fx['match']
        first_actions=[match_relay_actions(host,log,first_start,first_end+40,'KI' if slot==2 else 'SECOND',logs['guest']) for log in (early,mid)]
        report.update(first_start=first_start,first_end=first_end,first_actions=first_actions,first_states=mid_states,first_effects=mid_fx)
       shots=[int(t) for t in re.findall(rf'dual shot seat={slot} at=(\d+)',after)]
       assert shots and all(start<=t<leave and 10<=(t-start+(60 if slot==3 else 0))%120<22 for t in shots)
       kept=[int(t) for t in re.findall(rf'dual shot seat={survivor} at=(\d+)',after)]
       assert min(kept)<start and max(kept)>leave
       actions={}
       for seat in (slot,survivor):
        actor='KI' if seat==2 else 'SECOND'
        actions[seat]=[match_relay_actions(host,log,start,leave+40,actor,logs['guest']) for log in (early,logs['watch0'])]
       if a.dual_custom:
        if a.drop_confirmation:
         assert 'FFA test withholding confirmation ticket=3' in dead
         assert host.index('FFA challenge ticket=3')<host.index('FFA confirmation member removed ticket=3')<host.index('dual drop seat=2')<host.index('FFA confirmed ticket=3')
         report['confirmation_loss']=True
        elif a.drop_recipient:
         sent,size=map(int,re.findall(r'FFA recipient left seat=2 current=1 offset=(\d+) total=(\d+)',host)[0])
         assert 0<sent<size
         report['recipient_partial']=[sent,size]
        if a.unchanged:
         unchanged=set()
         for text in (host,logs['guest'],early,logs['watch0']):
          assert 'FFA reused verified character=512' in text
          assert 'FFA fallback' not in text
          times=set(map(int,re.findall(r'FFA unchanged character=512 pad=2 source=(\d+)',text)))
          assert len(times)==1 and drop<min(times)<start
          unchanged.update(times)
          assert not any(int(at)>=drop for at in re.findall(r'FFA bound character=\d+ pad=2 source=(\d+)',text))
         assert len(unchanged)==1
         report['unchanged_frame']=unchanged.pop()
        else:
         report['custom_bindings']=verify_custom_seats(host,logs['guest'],early,logs['watch0'],slot,offers,a.dual_edit)
         if a.verify_overlap:
          report['fallback_profile']=fallback_profile(host,[logs['guest'],early])
          report['handoffs']=verify_overlap_handoffs(host,offers,report['custom_bindings'])
        name='watchEarly' if 'dual control seat='+str(survivor)+' ' in (out/'clients/bt4-watchEarly.log').read_text(errors='replace') else 'watch1'
        entry,=map(int,re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=(\d+)',early))
        report['survivor_states']=compare_observations(streams['host'],read_stream(out/(name+'.tail'),a.end,entry),a.end,from_tick=entry)
        report['survivor_effects']=compare_effects(fx['host'],read_audit(out/(name+'.effects.jsonl'),a.end,31,entry),a.end,from_tick=entry)
        assert report['survivor_states']['match'] and report['survivor_effects']['match'],(report['survivor_states'],report['survivor_effects'])
       report.update(reclaimed=slot,dropped_at=drop,started=start,left=leave,actions=actions,scope='Custom seat reclaimed with surviving player active' if a.dual_custom else 'Stock seat reclaimed with surviving player active')
      elif a.dual:
       second=(out/'clients/bt4-watch1.log').read_text(errors='replace')
       if not a.drop_second and 'checkpoint observer: FOLLOW PROGRESS' not in second:time.sleep(.05);continue
       host=logs['host']
       assert 'AUTO VERIFIED' in second and host.count('ACCEPT role=10 mask=15')==2
       assert 'FAIL' not in second and 'seat relay: FAIL' not in host
       starts={int(k):int(t) for k,t in re.findall(r'dual offer seat=(\d+) start=(\d+)',host)}
       leaves={int(k):int(t) for k,t in re.findall(r'dual leave seat=(\d+) at=(\d+)',host)}
       dropped=None
       if a.drop_second:
        dropped=int(re.search(r'dual control seat=(\d+)',second)[1])
        drop,=map(int,re.findall(rf'dual drop seat={dropped} frame=(\d+)',host))
        assert dropped not in leaves and drop<starts[dropped]+360
        leaves[dropped]=drop
        assert host.index('dual drop seat=')<host.index('dual leave seat=')
        assert f'dual shot seat={dropped} ' not in host.split('dual drop seat=')[1]
        report['dropped']=dropped
       assert set(starts)==set(leaves)=={2,3} and max(starts.values())<min(leaves.values())
       assert sorted(int(re.search(r'dual control seat=(\d+)',log)[1]) for log in (logs['watch0'],second))==[2,3]
       other_tick=int(re.findall(r'checkpoint wire clock: PASS serial=\d+ source_tick=(\d+)',second)[-1])
       for source,reader,suffix,compare in [(streams['host'],read_stream,'.tail',compare_observations),(fx['host'],read_audit,'.effects.jsonl',compare_effects)]:
        other=reader(out/('watch1'+suffix),a.end,from_tick=other_tick,**({'start':31} if suffix!='.tail' else {}))
        assert compare(source,other,a.end,from_tick=other_tick)['match']
       controls={}
       for slot,actor,duration in [(2,'KI',360),(3,'SECOND',480)]:
        shots=[int(t) for t in re.findall(rf'dual shot seat={slot} at=(\d+)',host)]
        if slot==dropped:
         assert shots and max(shots)<=drop+6
         controls[slot]=[match_relay_actions(host,logs['watch0'],min(shots),drop+60,actor,logs['guest'])]
         continue
        assert leaves[slot]==starts[slot]+duration and shots
        assert all(starts[slot]<=t<leaves[slot] and 10<=(t-starts[slot]+(60 if slot==3 else 0))%120<22 for t in shots)
        if dropped:
         assert max(shots)>drop+60
         controls[slot]=[match_relay_actions(host,logs['watch0'],drop+60,leaves[slot]+40,actor,logs['guest'])]
         continue
        if slot==3:assert max(shots)>leaves[2]
        controls[slot]=[match_relay_actions(host,log,min(shots),leaves[slot]+40,actor,logs['guest']) for log in (logs['watch0'],second)]
       report.update(starts=starts,leaves=leaves,actions=controls,scope='Two simultaneous stock newcomers on separate input streams')
      elif a.manual_seat:
       host=logs['host']
       start,=re.findall(r'seat relay: ACTIVE at=(\d+)',host)
       assert 'manual relay: device read seat=2 start='+start in logs['watch0']
       views=re.findall(r'online-view role=10 actor=(\d+)',logs['watch0'].split('manual relay: device read')[-1])
       rows=re.findall(r'relay input seat=2 ticket=1 at=(\d+) margin=\d+ attack=(\d) move=(\d)',host)
       assert views and rows and min(int(row[0]) for row in rows)>=int(start)
       assert set(views)=={'2'},views
       margins=sorted(map(int,re.findall(r'relay input seat=2 ticket=1 at=\d+ margin=(\d+)',host)))
       timing=dict(lead=lead,forced_lag=a.stress_lag,minimum=margins[0],median=margins[len(margins)//2],gaps=host.count('relay gap seat=2 '))
       if not a.stress_lag:
        edges=[tuple(map(int,m)) for m in re.findall(r'relay edge sample=(\d+) apply=(\d+) margin=(\d+)',host)]
        if a.motion_probe or a.pad_probe:assert edges
        if edges:
         assert all(int(start)<=applied<sample for sample,applied,_ in edges)
         # Both timestamps come from the joining process. Match by the
         # actual committed frame, excluding incomplete rows at shutdown.
         watch=logs['watch0']
         sends={int(t):int(ms) for t,ms in re.findall(r'relay send sample=(\d+) ms=(\d+)',watch)}
         reads={int(t):int(ms) for t,ms in re.findall(r'relay read source=(\d+) ms=(\d+)',watch)}
         # Fighters poll every other blank. Match the first poll on or
         # after application, before a subsequent edge replaces it.
         elapsed=[]
         for t,u,_ in edges:
          if u+1>target:continue
          poll=u if u in reads else u+1
          assert t in sends and poll in reads,(t,u)
          elapsed.append(reads[poll]-sends[t])
         elapsed.sort()
         if a.motion_probe:assert len(elapsed)>=10 and min(elapsed)>=0
         if elapsed:
          timing.update(view=a.view_pacing,samples=len(elapsed),median_ms=elapsed[len(elapsed)//2],
                        p95_ms=elapsed[(len(elapsed)*95-1)//100],peak_ms=elapsed[-1],
                        catchups=watch.split('manual relay: device read')[-1].count('presentation: CATCHUP'))
         timing.update(changes=len(edges),immediate=sum(m==0 for _,_,m in edges),
                       median_saved=sorted(t-u for t,u,_ in edges)[len(edges)//2])
       report['timing']=timing
       print('Input delivery',timing,flush=True)
       assert not timing['gaps'],timing
       if a.pad_probe:
        assert any(int(row[1]) for row in rows)
        report['matched_attack_frames']=match_relay_actions(host,logs['watch0'],int(start),target,guest=logs['guest'])
       report.update(scope='Rendered local relay with injected Triangle' if a.pad_probe else 'Rendered local relay with unscripted pad polling',manual=dict(start=start,views=sorted(set(views)),rows=len(rows),attack=sum(int(row[1]) for row in rows),move=sum(int(row[2]) for row in rows),gaps=host.count('relay gap seat=2 ')))
       if a.demo_fighter:
        bindings=[]
        for role,text in logs.items():
         bound=set(re.findall(r'FFA bound character=512 pad=2 source=(\d+)',text))
         assert len(bound)==1,(role,bound)
         bindings.append(int(bound.pop()))
        assert len(set(bindings))==1 and bindings[0]<int(start)
        assert 'FFA confirmed ticket=1' in host
        fallback='FFA fallback verified=1' in host
        assert fallback or 'FFA rebuild verified=1' in host
        if a.demo_fighter!='library':assert fallback==(a.demo_fighter=='edited')
        report['full_transfer']=fallback
        report['fighter']=dict(selection=a.demo_fighter,bound=bindings[0])
       if a.motion_probe:
        report['scope']='Rendered local relay with injected stick and Square'
        report['motion']=verify_motion(logs,int(start),target)
      elif a.seat:
       host=logs['host']
       if a.warrior:
        ticket=4 if a.fourth else 3 if a.third else 2 if a.rejoin else 1
        if a.rejoin:
         early=(out/'clients/bt4-watchEarly.log').read_text(errors='replace')
         assert 'FFA confirmation ticket=1 match=1' in early
         assert 'FFA controlled attack character=512 ' in early
         assert host.count('FFA distribution complete')==ticket
         if a.overlap:
          waiting=re.findall(r'FFA queue wait order=(\d+) frame=(\d+)',host)
          promoted=re.findall(r'FFA queue promote order=(\d+) frame=(\d+)',host)
          drops=list(map(int,re.findall(r'checkpoint observer: DETACHED mask=7 frame=(\d+)',host)))
          assert len(promoted)==ticket and len(waiting)==ticket-1 and len(drops)>=ticket-1
          assert [int(k) for k,_ in promoted]==list(range(1,ticket+1))
          assert [int(k) for k,_ in waiting]==list(range(2,ticket+1))
          for i,(_,at) in enumerate(waiting):
           assert int(promoted[0][1])<=int(at)<drops[0]<=drops[i]<=int(promoted[i+1][1])
          assert host.split('checkpoint observer: DETACHED')[0].count('FFA recipe received')==1
          report['waiting_frames']=[int(t)-int(w) for (_,t),(_,w) in zip(promoted[1:],waiting)]
        if a.recipe:
         assert 'FFA distribution complete' in host and 'FFA package verified bytes=' in logs['watch0']
         for r in ('host','guest'):
          if not a.reserved:assert 'FFA package verified bytes=' not in logs[r]
          assert logs[r].count('FFA recipe received bytes=')==ticket and 'FFA recipe received bytes='+str(a.recipe.stat().st_size) in logs[r]
          results=re.findall(r'FFA rebuild verified=([01])',logs[r])
          assert len(results)==ticket and results[-1]==str(int(a.fourth or not a.fallback)),(r,results)
          assert ('FFA fallback verified=1' in logs[r])==a.fallback
          if a.third:
           assert results[:2]==['1','1'] and logs[r].count('FFA fallback verified=1')==int(a.fallback)
         report['recipe_bytes']=a.recipe.stat().st_size
         report['fallback']=a.fallback
        else:assert all('FFA package verified bytes=' in v for v in logs.values())
        assert all(f'FFA confirmation ticket={ticket} match=1' in logs[r] for r in ('guest','watch0'))
        before,=map(int,re.findall(rf'FFA challenge ticket={ticket} frame=(\d+)',host))
        after,=map(int,re.findall(rf'FFA confirmed ticket={ticket} frame=(\d+)',host))
        assert after>=before and host.index(f'FFA confirmed ticket={ticket} ')<host.rindex('seat relay: OFFER')
        report['package_ack_frames']=[before,after]
        if a.third:
         middle=(out/'clients/bt4-watchMiddle.log').read_text(errors='replace')
         assert 'FFA confirmation ticket=2 match=1' in middle and 'FFA controlled attack character=513 ' in middle
         if a.fourth:
          fallback=(out/'clients/bt4-watchFallback.log').read_text(errors='replace')
          assert 'FFA confirmation ticket=3 match=1' in fallback and 'FFA controlled attack character=514 ' in fallback
          assert 'FFA verified history character=514 ' in logs['watch0']
         assert f'FFA history installed previous={514 if a.fourth else 513} selected={final_id}' in logs['watch0']
         schedule=list(map(int,re.findall(r'FFA scheduled replacement frame=(\d+)',host)))
         assert len(schedule)==ticket and schedule==sorted(set(schedule))
         events={}
         for role,log in logs.items():
          if a.third_package:
           assert 'FFA staged replacement character=514 ' in log and ('FFA reused verified character=512' in log)==a.fourth
          else:
           assert 'FFA reused verified character=512' in log and 'FFA staged replacement character=514' not in log
          assert f'FFA confirmation ticket={ticket} match=1' in log or role=='host'
          swaps=set(re.findall(r'FFA bound character=(\d+) pad=2 source=(\d+) scheduled=(\d+)',log))
          events[role]=sorted((int(target),int(at),int(f)) for f,at,target in swaps)
          if role=='watch0':
           before=[event for event in events['host'] if event[1]<=report['boundary']]
           assert before
           prepared=before[-1][2]
           assert any(int(t)==report['boundary'] for t in re.findall(rf'FFA prepared character={prepared} pad=2 boundary=(\d+)',log))
           assert events[role]==events['host'][len(before):]
           if a.fourth:assert prepared==514
           report['prepared_before_restore']=prepared
          else:
           assert [(t,f) for t,at,f in events[role]]==list(zip(schedule,expected_ids))
           assert events[role]==events['host']
          attacks=re.findall(r'FFA controlled attack character=(\d+)',log)
          assert attacks and attacks[-1]==str(final_id)
         parts=host.split('checkpoint observer: DETACHED mask=7')
         assert len(parts)==ticket
         for i,part in enumerate(parts):
          start,=map(int,re.findall(r'seat relay: OFFER start=(\d+)',part))
          assert schedule[i]<=events['host'][i][1]<start
          assert 'seat relay: ACTIVE at='+str(start) in part and 'FFA confirmed ticket='+str(i+1)+' ' in part
          gap=part.split('seat relay: OFFER')[0]
          assert 'seat relay: TRIANGLE' not in gap
          if i:
           drop=int(re.match(r' frame=(\d+)',gap).group(1))
           assert all(int(t)<=drop+60 for t in re.findall(r'seat relay: KI ACTION frame=(\d+)',gap))
          assert set(re.findall(r'FFA controlled attack character=(\d+)',part.split('seat relay: OFFER')[1]))=={str(expected_ids[i])}
         report['transitions']=events
         report['controlled_session_character']=final_id
         # Each detached interval was checked above, including residual animation.
         host=parts[-1][parts[-1].index('seat relay: OFFER start='):]
        elif a.reserved or a.cold:
         expected=513 if a.original else 512
         for r,log in logs.items():
          assert ('FFA reserved custom forms=' in log)==a.reserved,r
          if a.cold:assert 'FFA staged replacement character=512 ' in log,r
          assert re.findall(r'FFA controlled attack character=(-?\d+)',log),r
          attacks=re.findall(r'FFA controlled attack character=(-?\d+)',log)
          if a.original:
           assert 'FFA staged replacement character=513' in log and attacks[-1]=='513',r
           assert all(c=='513' for c in attacks[attacks.index('513'):]),r
          else:assert set(attacks)=={'512'},r
         if a.original or a.cold:
          schedule=list(map(int,re.findall(r'FFA scheduled replacement frame=(\d+)',host)))
          history=a.cold and a.rejoin
          assert len(schedule)==1+int(history)
          scheduled=schedule[-1]
          if history:assert 'FFA history installed previous=512 selected=513' in logs['watch0']
          prior={}
          bound={}
          for role,log in logs.items():
           events=set(re.findall(r'FFA bound character=(-?\d+) pad=(-?\d+) source=(\d+) scheduled=(\d+)',log))
           if history and role=='watch0' and report['boundary']>=schedule[0]:
            prepared,=re.findall(r'FFA prepared character=512 pad=2 boundary=(\d+) warmup=\d+',log)
            assert int(prepared) in [c[2] for c in clocks] and int(prepared)>=schedule[0]
            report['prepared_before_restore']=512
           elif history:
            old={e for e in events if e[0]=='512'}
            assert len(old)==1,(role,events)
            events-=old
            _,controller,loaded,when=map(int,old.pop())
            assert controller==2 and when==schedule[0] and when<=loaded<int(host.split('seat relay: OFFER start=',1)[1].split()[0])
            prior[role]=loaded
           assert len(events)==1,(role,events)
           fighter,pad,at,target=map(int,events.pop())
           assert fighter==expected and pad==2 and scheduled==target and scheduled<=at<int(host.rsplit('seat relay: OFFER start=',1)[1].split()[0]),(role,fighter,at,target)
           bound[role]=(pad,at)
          assert len(set(bound.values()))==1,bound
          if history:
           assert len(set(prior.values()))==1,prior
           report['prior_loaded']=prior
          report['replacement_bound']=bound
         report['controlled_session_character']=expected
       if a.rejoin and not a.third:
        first,host=host.split('checkpoint observer: DETACHED mask=7')
        assert 'seat relay: ACTIVE' in first and 'seat relay: KI ACTION' in first and 'seat relay: LEAVE' not in first
        assert report['entry_generation']>1 and 'ticket=1' in first and 'ticket=2' in host
        detached=int(re.match(r' frame=(\d+)',host).group(1))
        gap,offer=host.split('seat relay: OFFER start=')
        # The shot already fired may finish its animation after disconnect.
        # No further pad events or new sustained actions before a new ticket.
        assert 'seat relay: TRIANGLE' not in gap
        assert all(int(t)<=detached+60 for t in re.findall(r'seat relay: KI ACTION frame=(\d+)',gap))
        host='seat relay: OFFER start='+offer
        report['rejoin']=dict(detached=detached,prior_ticket=1,new_ticket=2)
       starts=re.findall(r'seat relay: OFFER start=(\d+)',host)
       assert len(starts)==1 and re.findall(r'seat relay: ACTIVE at=(\d+)',host)==starts
       shots=list(map(int,re.findall(r'seat relay: TRIANGLE at=(\d+)',host)))
       assert shots and min(shots)>=int(starts[0])+10
       matched=match_relay_actions(host,logs['watch0'],min(shots),report['boundary']+delta,guest=logs['guest'] if a.independent else None)
       report['seat']=dict(start=int(starts[0]),first_triangle=min(shots),triangle_frames=len(shots),matched_action_frames=matched)
       report['scope']='Verified remote controls on reserved host fighter, scripted input'
       if a.independent:
        start=int(starts[0]);end=report['boundary']+delta
        assert logs['host'].count('ACCEPT role=10 mask=7')==(4 if a.fourth else 3 if a.third else 2 if a.rejoin else 1)
        leave,=map(int,re.findall(r'seat relay: LEAVE at=(\d+)',host))
        assert max(shots)<leave and leave==start+360 and end>leave+60
        assert not any(int(t)<start or int(t)>leave+60 for t in re.findall(r'seat relay: KI ACTION frame=(\d+)',host))
        original=match_relay_actions(host,logs['watch0'],start,end,"HOST",logs["guest"])
        report['seat'].update(leave=leave,host_frames=original,continued=end-leave)
        report['scope']='Stock seat to live custom fighter' if a.cold else 'Reserved custom fighter, scripted release' if a.reserved else 'Independent third input stream on a preallocated fighter, scripted release'
      finish.write_text(nonce);proc.wait(timeout=40);assert proc.returncode==0
      assert 'checkpoint native feed: REJECT' not in (out/'clients/bt4-watch0.log').read_text(errors='replace')
      if a.cold and a.recent and a.fourth:report['distribution_to_capture']=custom_boundaries(out)
      if a.cold and a.fast_prepare and (a.fourth or a.edit_demo_copy):report['custom_proofs']=custom_proofs(out,a.fourth)
      if a.parallel_files:
       host=logs['host']
       if a.drop_parallel:
        (offset,total,lost),=[tuple(map(int,m)) for m in re.findall(r'FFA parallel drop index=1 offset=(\d+) total=(\d+) frame=(\d+)',host)]
        assert 0<offset<total
        report['dropped_recipient']=[offset,total,lost]
       def parallel_events(event):
        rows=re.findall(rf'FFA parallel {event} index=(\d+) frame=(\d+)',host)
        assert sorted(int(i) for i,t in rows)==([0,2] if a.drop_parallel and event=='ack' else [0,1,2]),rows
        return {int(i):int(t) for i,t in rows}
       requests,acks=parallel_events('request'),parallel_events('ack')
       done=int(re.findall(r'FFA distribution complete frame=(\d+)',host)[-1])
       assert max(requests.values())<min(acks.values()) and max(acks.values())==done,(requests,acks,done)
       if a.drop_parallel:assert max(parallel_events('started').values())<=lost<min(acks.values())
       report['parallel_files']=dict(requests=requests,acks=acks)
      if a.short_tail and a.concurrent_third:report['catchup']=short_tail_profile(out,logs['host'],a.overlap_capture,a.drop_parallel)
      if a.preload_queue:report['preparation']=queued_preparation(logs['host'],a.concurrent_third,2 if a.drop_prebuild else 0,a.drop_upload)
      if a.pad_lead and not a.manual_seat:
       audit=relay_audit((out/'clients/bt4-host.log').read_text(errors='replace'),a.pad_lead)
       (out/'relay-audit.json').write_text(json.dumps(audit,indent=2))
       assert not any(t['missing'] for t in audit['tickets'].values()),audit
       report['relay_audit']=audit
      (out/'direct-verification.json').write_text(json.dumps(report,indent=2)+'\n')
      print('PASS direct producer native run:',json.dumps(report),flush=True);return
    time.sleep(.02)
   if a.preview_role:return
   raise AssertionError('Direct producer endpoint deadline')
  finally:
   if proc.poll() is None:
    # The harness owns all native processes and cleans them up on this signal.
    finish.write_text(nonce)
    try:proc.wait(timeout=35)
    except subprocess.TimeoutExpired:proc.terminate();proc.wait(timeout=10)

def main():
 p=argparse.ArgumentParser();p.add_argument('--library',type=Path);p.add_argument('--loadout',type=int,nargs=9);p.add_argument('--fighter-index',type=int,default=0);p.add_argument('--demo-fighter',choices=('slot','simple','edited','library'));p.add_argument('--view-pacing',choices=('baseline','tight'),default='tight');p.add_argument('--stress-lag',action='store_true');p.add_argument('--motion-probe',action='store_true');p.add_argument('--pad-probe',action='store_true');p.add_argument('--manual-seat',action='store_true');p.add_argument('--pad-lead',type=int,choices=range(6,25));p.add_argument("--trace-impact",dest="trace_frame",action="store_const",const=4540);p.add_argument('--warrior',type=Path);p.add_argument('--original',type=Path);p.add_argument('--warm-delay',action='store_true');p.add_argument('--post-swap',action='store_true');p.add_argument('--repeat-at',type=int,choices=(4700,4820,5300),default=5300);p.add_argument('--repeat-seat',action='store_true');p.add_argument('--recent',action='store_true');p.add_argument('--fast-prepare',action='store_true');p.add_argument('--lean',action='store_true');p.add_argument('--adaptive',action='store_true');p.add_argument('--vacate-first',action='store_true');p.add_argument('--reclaim',action='store_true');p.add_argument('--drop-second',action='store_true');p.add_argument('--drop-confirmation',action='store_true');p.add_argument('--drop-recipient',action='store_true');p.add_argument('--unchanged',action='store_true');p.add_argument('--preview-address',default='127.0.0.1');p.add_argument('--preview-role',choices=['host','player']);p.add_argument('--preview-server',action='store_true');p.add_argument('--swap-window',action='store_true');p.add_argument('--drop-parallel',action='store_true');p.add_argument('--parallel-files',action='store_true');p.add_argument('--overlap-capture',action='store_true');p.add_argument('--early-upload',action='store_true');p.add_argument('--drop-upload',action='store_true');p.add_argument('--drop-prebuild',action='store_true');p.add_argument('--rapid-capture',action='store_true');p.add_argument('--short-tail',action='store_true');p.add_argument('--preload-queue',action='store_true');p.add_argument('--concurrent-third',action='store_true');p.add_argument('--third-custom',action='store_true');p.add_argument('--verify-overlap',action='store_true');p.add_argument('--dual-edit',action='store_true');p.add_argument('--dual-custom',type=Path);p.add_argument('--dual-sustain',action='store_true');p.add_argument('--dual',action='store_true');p.add_argument('--overlap',action='store_true');p.add_argument('--fourth',action='store_true');p.add_argument('--third-package',type=Path);p.add_argument('--third',action='store_true');p.add_argument('--cold',action='store_true');p.add_argument('--reserved',action='store_true');p.add_argument('--recipe',type=Path);p.add_argument('--fallback',action='store_true');p.add_argument('--mismatch',type=Path);p.add_argument('--edit-demo-copy',type=Path);p.add_argument('--rejoin',action='store_true');p.add_argument('--independent',action='store_true');p.add_argument('--seat',action='store_true');p.add_argument('--combat',action='store_true');p.add_argument('--data',type=Path,required=True);p.add_argument('--label',required=True);p.add_argument('--spectate',action='store_true');p.add_argument('--map-id',type=int,choices=[i for i in range(99) if i!=35],default=2);p.add_argument('--fighters',type=int,choices=(4,5,10),default=4);p.add_argument('--end',type=int,choices=(900,1200,2100,2400,3000,3600,4800),default=1200);p.add_argument('--entry',type=int,choices=(1,3,4,6),default=1);p.add_argument('--port',type=int,default=19201);p.add_argument('--starting-bots',nargs='*',choices=('idle','easy','normal','hard','veryhard','zhard'));args=p.parse_args()
 if args.starting_bots is not None and len(args.starting_bots)>args.fighters:p.error('Too many bots')
 return run(args)
if __name__=='__main__':main()
