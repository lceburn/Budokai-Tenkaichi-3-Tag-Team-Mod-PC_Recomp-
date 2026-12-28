"""Fresh spectator begins from a later periodic generation, with an independently checked first and subsequent source clock."""
import json,re,struct
from pathlib import Path

def validate_clocks(clocks,pubs,minimum,count,initial_tick=87):
 assert initial_tick>=31
 assert len(clocks)==count and count>=1
 assert clocks[0][0]>=minimum and clocks[0][1]>=(initial_tick if minimum==2 else initial_tick+1)
 for serial,tick,boundary in clocks:
  assert all(type(v) is int for v in (serial,tick,boundary)) and 31<=tick<=2**32-1-4096 and 0<boundary<=2**32-1-4096
  assert (serial,boundary,tick) in pubs
 for a,b in zip(clocks,clocks[1:]):
  assert b[0]>a[0] and b[1]>a[1] and b[2]>a[2] and b[2]-a[2]==2*(b[1]-a[1]), 'Wire clock and native boundary drifted'

def verify(out,minimum,repeated=False,natural=False):
 out=Path(out);logs=out.with_name(out.name+'-export');fresh=(logs/'bt4-watch1.log').read_text(errors='replace');host=(logs/'bt4-host.log').read_text(errors='replace');report=json.loads((out/'observer-verification.json').read_text())
 clocks=[tuple(map(int,x)) for x in re.findall(r'checkpoint wire clock: PASS serial=(\d+) source_tick=(\d+) boundary=(\d+)',fresh)]
 count=report.get('recovery_target',0)+1 if repeated else 1
 serial,tick,boundary=clocks[-1];first_serial,first_tick,first_boundary=clocks[0]
 pubs=[tuple(map(int,x)) for x in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',host)]
 assert (serial,boundary,tick) in pubs
 validate_clocks(clocks,pubs,minimum,count,initial_tick=pubs[0][2] if natural else 87)
 assert fresh.count('checkpoint wire: RECEIVE PASS')==count and fresh.count('checkpoint whole fresh load: PASS')==count
 assert list(map(int,re.findall(r'checkpoint whole fresh bind: PASS source_tick=(\d+)',fresh)))==[c[1] for c in clocks for _ in range(2)]
 if repeated:
  recovery=json.loads((out/'repeated-recovery-verification.json').read_text());assert recovery['passed'] and recovery['wire_clock_chain'] and recovery['recovery_count']==count-1>=3
 else:assert 'checkpoint mid reapply:' not in fresh and 'checkpoint pressure: HOLD' not in fresh and 'checkpoint repeated recovery:' not in fresh
 assert 'checkpoint whole render queue: PASS' in fresh and 'checkpoint whole native roundtrip: PASS stage=8 fault=8' in fresh
 assert report['native_both_verified'] and report['matched'] and report['later_receiver_matched'] and report['automatic_verification']
 assert report['selected_generation']==serial and report['entry_source_tick']==first_tick and report['later_source_tick']==tick and report['entry_boundary']==first_boundary
 assert report['later_continued_delta']>=2*(report['through']-tick)+600 and report['cache_rows']<=600
 assert not (out/'observer.release').exists() and not (out/'fresh-observer.release').exists()
 packet=(out/'fresh-wire.boundary').read_bytes();assert packet==(out/('source-generation-'+str(serial)+'.boundary')).read_bytes() and struct.unpack_from('<I',packet,32)[0]==boundary
 for kind in ('state','effects'):assert json.loads((out/('fresh-observer-tcp-'+kind+'-comparison.json')).read_text())['match']
 result=dict(passed=True,minimum_generation=minimum,selected_generation=serial,source_tick=tick,new_boundary=boundary,entry_generation=first_serial,entry_source_tick=first_tick,entry_boundary=first_boundary,wire_clocks=clocks,received_packets=count,recoveries=count-1,through=report['through'],continued_delta=report['later_continued_delta'],cache_rows=report['cache_rows'],scope='Fresh later-generation stock spectator with verified transfer clock; no active-player admission or arbitrary battle bootstrap')
 (out/'late-entry-verification.json').write_text(json.dumps(result,indent=2)+'\n');return result
