"""Verify measured or directed active-replay recovery with supported scheduled captures."""
import argparse,json,re,struct
from pathlib import Path

def verify(out):
 out=Path(out);logs=out.with_name(out.name+'-export');host=(logs/'bt4-host.log').read_text(errors='replace');fresh=(logs/'bt4-watch1.log').read_text(errors='replace')
 loads=[tuple(map(int,x)) for x in re.findall(r'checkpoint whole fresh load: PASS source_frame=(\d+) local_frame=(\d+)',fresh)]
 assert len(loads)==2 and loads[1][0]>loads[0][0] and loads[1][1]>loads[0][1]
 expired=re.search(r'checkpoint refresh: EXPIRED peer=10 missing=(\d+) oldest=(\d+) head=(\d+)',host);assert expired
 missing,oldest,head=map(int,expired.groups());assert missing<oldest<=head and loads[1][0]>=missing
 assert host.count('checkpoint observer: ACCEPT role=10')==2 and fresh.count('checkpoint wire: RECEIVE PASS')==2
 new_serial=3 if 'checkpoint capture blocker: PASS' in host else 4
 assert ('checkpoint mid refresh: STAGED serial='+str(new_serial)) in fresh and 'old replay checksum retained until native transaction' in fresh
 assert 'checkpoint mid binding undo: PASS' in fresh and 'checkpoint mid binding undo: FAIL' not in fresh
 render=list(map(int,re.findall(r'checkpoint whole render queue: PASS discarded=(\d+)',fresh)));assert len(render)==2
 pressure=None
 marker=re.search(r'checkpoint pressure: HOLD tick=(\d+) read=(\d+) cached_next=(\d+) oldest=(\d+) head=(\d+) age_ms=(\d+)',fresh)
 if marker:
  tick,read,cached,old,live,age=map(int,marker.groups());assert read>loads[0][0] and live-read-1>=480 and cached-read-1>=8 and cached<=live and live-old<=600 and age<=1000
  assert render[1]>0, 'pressure recovery must exercise outgoing pending texture uploads'
  pressure=dict(tick=tick,read=read,cached_next=cached,oldest=old,head=live,age_ms=age);anchor=tick-55
  assert loads[1][1]-loads[0][1]==2*(anchor-31)
 else:anchor=95
 source_tick=int(re.search(r'tick=(\d+)',(out/'fresh-host.boundary.meta').read_text())[1])
 assert (('source_tick='+str(source_tick)+' local_anchor=')+str(anchor)) in fresh and 'source_tick=87 local_anchor=31' in fresh
 assert 'checkpoint observer: AUTO VERIFIED' in fresh and ('serial='+str(new_serial)) in fresh
 assert fresh.index('checkpoint mid refresh: WAIT')<fresh.index('checkpoint mid refresh: STAGED')<fresh.rindex('checkpoint whole fresh load: PASS')
 assert not (out/'fresh-observer.release').exists()
 observer=json.loads((out/'observer-verification.json').read_text());assert observer['matched'] and observer['later_receiver_matched'] and observer['automatic_verification'] and observer['later_source_tick']==source_tick
 assert observer['later_continued_delta']>=1800 and observer['cache_rows']<=600
 packet=(out/'fresh-wire.boundary').read_bytes();assert packet==(out/'fresh-host.boundary').read_bytes() and struct.unpack_from('<I',packet,32)[0]==loads[1][0]
 report=dict(passed=True,old_serial=2,new_serial=new_serial,old_boundary=loads[0][0],new_boundary=loads[1][0],old_local=loads[0][1],advanced_local=loads[1][1],expired_next=missing,oldest=oldest,head=head,through=observer['through'],same_connection=True,old_cache_retained_until_bind=True,render_uploads_discarded=render,pressure=pressure,advanced_anchor=anchor,source_tick=source_tick,
 scope=('Measured input/history-pressure hold' if pressure else 'Directed fixture tick-150 hold')+'; actual source history expiry, source capture eligibility remains restricted, same-host TCP recovery; arbitrary combat and general periodic capture not proven.')
 (out/'mid-refresh-verification.json').write_text(json.dumps(report,indent=2)+'\n');return report
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args();print('PASS controlled mid-replay newer checkpoint recovery:',verify(a.directory))
