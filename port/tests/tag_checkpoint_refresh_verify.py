"""Independently validate the controlled pre-apply expiry/refresh native run."""
import argparse,json,re,struct
from pathlib import Path

def verify(out):
 out=Path(out);logs=out.with_name(out.name+'-export')
 host=(logs/'bt4-host.log').read_text(errors='replace');fresh=(logs/'bt4-watch1.log').read_text(errors='replace')
 observer=json.loads((out/'observer-verification.json').read_text())
 publications=[tuple(map(int,x)) for x in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',host)]
 assert len(publications)==2 and publications[0][0]==2 and publications[0][2]==87 and publications[1][0]==3 and publications[1][2]==300
 stale=re.search(r'NEEDS NEW CHECKPOINT first=(\d+) oldest=(\d+) head=(\d+) local_frame=0',fresh);assert stale
 missing,oldest,head=map(int,stale.groups());assert missing<oldest<=head
 assert host.count('checkpoint observer: ACCEPT role=10')==2,'Refresh reconnected instead of reusing the spectator socket'
 assert fresh.count('checkpoint observer: PRELOADED role=10')==1
 assert 'checkpoint refresh: SEND serial=3' in host and 'checkpoint refresh: RECEIVER RESET old_serial=2' in fresh
 assert 'checkpoint refresh: PREAPPLY READY serial=3' in fresh
 applied=re.findall(r'checkpoint whole fresh load: PASS source_frame=(\d+)',fresh)
 assert applied==[str(publications[1][1])],'Expired packet reached native application'
 assert fresh.index('checkpoint refresh: RECEIVER RESET')<fresh.index('checkpoint whole fresh load: PASS')
 assert 'source_tick=300' in fresh and 'checkpoint observer: AUTO VERIFIED' in fresh
 assert observer['matched'] and observer['later_receiver_matched'] and observer['automatic_verification']
 assert observer['later_source_tick']==300 and observer['later_continued_delta']>=2340 and observer['cache_rows']<=600
 assert not (out/'fresh-observer.release').exists()
 packet=(out/'fresh-wire.boundary').read_bytes();assert packet==(out/'fresh-host.boundary').read_bytes()
 assert struct.unpack_from('<I',packet,32)[0]==publications[1][1]
 report=dict(passed=True,old_serial=2,new_serial=3,old_boundary=publications[0][1],new_boundary=publications[1][1],expired_next=missing,oldest=oldest,head=head,same_connection=True,expired_packet_applied=False,automatic_verification=True,
 scope='Prepared same-host stock fixture; expiry before first native apply, two controlled whole publications. Not mid-replay replacement, arbitrary combat or player admission.')
 (out/'preapply-refresh-verification.json').write_text(json.dumps(report,indent=2)+'\n')
 return report
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args();print('PASS pre-apply automatic checkpoint refresh:',verify(a.directory))
