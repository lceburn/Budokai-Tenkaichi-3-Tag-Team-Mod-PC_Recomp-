"""A later generation comparison validates earlier records before excluding them."""
from pathlib import Path
import argparse,tempfile
from tag_checkpoint_continuation import read_stream
from tag_checkpoint_effect_audits import read_audit
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args()
state=a.directory/'fresh-observer.tail';effects=a.directory/'fresh-observer.effects.jsonl'
for start,count in ((599,21),(600,21),(601,20)):
 assert len(read_stream(state,1200,start)[1])==count
 assert len(read_audit(effects,1200,31,start))==count
for start in (0,1201,True,'599'):
 for read in (lambda:read_stream(state,1200,start),lambda:read_audit(effects,1200,31,start)):
  try:read()
  except ValueError:pass
  else:raise AssertionError('Invalid comparison boundary accepted')
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(dir=root/'port/build/checkpoint-probe') as tmp:
 f=Path(tmp)/'bad.tail';raw=bytearray(state.read_bytes());raw[0]^=1;f.write_bytes(raw)
 try:read_stream(f,1200,600)
 except ValueError:pass
 else:raise AssertionError('Malformed earlier canonical record bypassed validation')
 f=Path(tmp)/'bad.effects';raw=effects.read_text().replace('"schema":1','"schema":9',1);f.write_text(raw)
 try:read_audit(f,1200,31,600)
 except ValueError:pass
 else:raise AssertionError('Malformed earlier effect record bypassed validation')
print('PASS later observation comparison: full earlier records validated, selected suffix complete, malformed prefix rejected')
