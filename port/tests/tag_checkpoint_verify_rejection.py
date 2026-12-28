"""Check the deliberate bad-fingerprint native fixture; its normal success driver must fail.
Run the --auto-verify --auto-verify-bad whole-live fixture first, then this checker.
This proves rejection only, not continued source/spectator state equality.
"""
import argparse,json,re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args()
out=a.directory;logs=out.with_name(out.name+'-export')
host=(logs/'bt4-host.log').read_text(errors='replace');receiver=(logs/'bt4-watch1.log').read_text(errors='replace')
refused=re.search(r'checkpoint verify: REJECT peer=10 source_frame=(\d+) serial=(\d+)',host)
assert refused,'Host did not explicitly reject the submitted fingerprint'
assert 'checkpoint observer: AUTO VERIFY REJECT host state mismatch/stale boundary' in receiver
assert 'spectator not activated' in receiver
assert 'checkpoint observer: AUTO VERIFIED' not in receiver
assert 'checkpoint observer: APPLY VERIFIED' not in receiver
assert 'checkpoint observer: FOLLOW RESUMED' not in receiver
assert not (out/'fresh-observer.release').exists()
assert 'went out of sync' not in host and 'tagnet test: FAIL' not in host
report=dict(passed=True,source_frame=int(refused[1]),serial=int(refused[2]),host_refused=True,newcomer_activated=False,file_release=False,
 scope='Deliberate native fingerprint mismatch refused on real TCP; fixture stops after rejection. Does not prove full source continuation or automatic refresh.')
(out/'automatic-rejection.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS deliberate native fingerprint mismatch rejected without spectator activation:',report)
