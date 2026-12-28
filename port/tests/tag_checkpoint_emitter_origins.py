"""Correlate opt-in local creation traces, resetting provenance on slot reuse."""
import re,json,sys
from pathlib import Path
def inspect(text):
    current={};sets={};failures=[]
    for line in text.splitlines():
        m=re.search(r'checkpoint emitter set load: set=([0-9a-f]+) owner=([0-9a-f]+) given=([0-9a-f]+) base=([0-9a-f]+) common=(\d+) entry=(\d+)',line)
        if m:sets[m[1]]=dict(owner=m[2],given=m[3],base=m[4],common=int(m[5]),entry=int(m[6]))
        m=re.search(r'checkpoint emitter birth: task=([0-9a-f]+)',line)
        if m:current[m[1]]=None
        m=re.search(r'checkpoint emitter origin: task=([0-9a-f]+) set=([0-9a-f]+) actor=(\d+) part=(\d+) technique_slot=(\d+)',line)
        if m and m[1] in current:
            current[m[1]]=dict(effect_set=m[2],actor=int(m[3]),part=int(m[4]),technique_slot=int(m[5]),resource=sets.get(m[2]))
        m=re.search(r'checkpoint emitter unmapped: task=([0-9a-f]+)',line)
        if m:failures.append(dict(task=m[1],origin=current.get(m[1])))
    return failures
if __name__=='__main__':
    print(json.dumps(inspect(Path(sys.argv[1]).read_text(errors='replace')),indent=2))
