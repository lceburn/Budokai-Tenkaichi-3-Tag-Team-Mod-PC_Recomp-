"""Check advanced spectator same-generation reapplication; not expiry recovery."""
import argparse,json,re
from pathlib import Path

def verify(out):
 out=Path(out);logs=out.with_name(out.name+'-export');text=(logs/'bt4-watch1.log').read_text(errors='replace')
 loads=[tuple(map(int,x)) for x in re.findall(r'checkpoint whole fresh load: PASS source_frame=(\d+) local_frame=(\d+)',text)]
 assert len(loads)==2 and loads[0][0]==loads[1][0] and loads[1][1]>loads[0][1]
 assert text.count('checkpoint wire: RECEIVE PASS')==1,'Fixture should reuse one immutable verified TCP packet'
 assert text.count('checkpoint mid reapply: PREPARED')==1 and text.count('checkpoint mid reapply: PASS')==1
 assert 'checkpoint mid binding undo: PASS' in text and 'checkpoint mid binding undo: FAIL' not in text
 anchors=[tuple(map(int,x)) for x in re.findall(r'checkpoint later restore: APPLIED source_tick=(\d+) local_anchor=(\d+)',text)]
 assert all(source==87 for source,anchor in anchors) and {anchor for source,anchor in anchors}=={31,95}
 assert 'checkpoint observer: AUTO VERIFIED' in text and not (out/'fresh-observer.release').exists()
 observer=json.loads((out/'observer-verification.json').read_text());assert observer['matched'] and observer['later_receiver_matched'] and observer['automatic_verification']
 report=dict(passed=True,source_frame=loads[0][0],first_local=loads[0][1],advanced_local=loads[1][1],first_anchor=31,advanced_anchor=95,source_tick=87,binding_undo_checksum_matched=True,through=observer['through'],
 scope='Advanced read-only spectator reapplies the same verified TCP packet, rewinds its fixture timeline and matches live continuation. No newer-generation expiry recovery or player admission.')
 (out/'advanced-reapply-verification.json').write_text(json.dumps(report,indent=2)+'\n');return report
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args();print('PASS advanced spectator reapply:',verify(a.directory))
