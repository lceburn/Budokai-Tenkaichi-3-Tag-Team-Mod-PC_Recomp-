"""Check segmented comparisons still validate prefix and require selected samples."""
from pathlib import Path
import argparse,tempfile,struct,json
from tag_checkpoint_continuation import read_stream
from tag_checkpoint_effect_audits import read_audit
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args()
state=a.directory/'fresh-observer.tail';effects=a.directory/'fresh-observer.effects.jsonl';windows=[(87,87),(600,660),(900,1200)]
assert len(read_stream(state,1200,windows=windows)[1])==15
assert len(read_audit(effects,1200,31,windows=windows))==15
for bad in ([],[(87,87),(87,88)],[(900,1200),(87,87)],[(87,1201)],[(True,87)],[(91,92)]):
 for f in (lambda:read_stream(state,1200,windows=bad),lambda:read_audit(effects,1200,31,windows=bad)):
  try:f()
  except ValueError:pass
  else:raise AssertionError('Invalid observation windows accepted')
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(dir=root/'port/build/checkpoint-probe') as tmp:
 raw=state.read_bytes();bad=bytearray(raw);bad[0]^=1;f=Path(tmp)/'prefix.tail';f.write_bytes(bad)
 try:read_stream(f,1200,windows=windows)
 except ValueError:pass
 else:raise AssertionError('Malformed prefix accepted')
 at=0;kept=[]
 while at<len(raw):
  n,kind,tick=struct.unpack_from('<III',raw,at+8)
  if tick!=600:kept.append(raw[at:at+n])
  at+=n
 f.write_bytes(b''.join(kept))
 try:read_stream(f,1200,windows=windows)
 except ValueError:pass
 else:raise AssertionError('Missing selected canonical group accepted')
 f=Path(tmp)/'prefix.effects';f.write_text(effects.read_text().replace('"schema":1','"schema":9',1))
 try:read_audit(f,1200,31,windows=windows)
 except ValueError:pass
 else:raise AssertionError('Malformed earlier effect accepted')
 f.write_text(''.join(line for line in effects.read_text().splitlines(keepends=True) if json.loads(line)['tick']!=600))
 try:read_audit(f,1200,31,windows=windows)
 except ValueError:pass
 else:raise AssertionError('Missing selected effect inventory accepted')
print('PASS segmented observations: known windows complete; overlap/range/empty schedule, malformed prefixes and missing selected canonical/effect groups rejected')
