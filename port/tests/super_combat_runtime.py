"""Native Blast 2 startup guard and real beam-contact regression."""
from pathlib import Path
import argparse,ast,hashlib,json,os,struct,subprocess
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
p.add_argument('--exe',type=Path,default=ROOT/'port/build/bt3.exe')
p.add_argument('--gpu',action='store_true')
p.add_argument('--character',type=int,default=0)
p.add_argument('--shots',action='store_true')
p.add_argument('--shot-every',type=int,default=8)
p.add_argument('--shot-from',type=int,default=850)
p.add_argument('--shot-to',type=int,default=1400)
p.add_argument('--deflect-off',action='store_true')
p.add_argument('--ground',action='store_true',help='Direct the redirected shot into real stage collision')
p.add_argument('--lifetime',action='store_true',help='Redirected attack survives and hits a third fighter')
a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
# Match the launcher format after verifying the locally imported native tables.
dat=a.exe.with_suffix('.dat');raw=dat.read_bytes()
if raw[:4]==b'BT3D':
 tree=ast.parse((ROOT/'port/tools/native_tables.py').read_text())
 verify=next(x for x in tree.body if isinstance(x,ast.FunctionDef) and x.name=='verify')
 ns={'struct':struct};exec(compile(ast.Module(body=[verify],type_ignores=[]),'native_tables.verify','exec'),ns)
 ns['verify']([(a.data/('native-tables'+str(i)+'.bin')).read_bytes() for i in range(2)],raw)
 dat.write_bytes(b'TTMD'+raw[4:])
settings=out/'settings.txt';settings.write_text('tag_extra_intros=0\ntag_melee_contact=0\ntag_cinematic_pause=2\n')
env={k:v for k,v in os.environ.items() if not k.startswith('BT3_')}
env.update(BT3_DATA=str(a.data.resolve()),BT3_SETTINGS=str(settings),BT3_SAVES=str(out/'saves'),
 BT3_GS='gpu' if a.gpu else 'none',BT3_DEMO='1',BT3_UNCAPPED='1',BT3_TAG_TEAM='1',
 BT3_TAG_PLAY='4',BT3_TAG_ROSTER='2,2',BT3_TEST_FRAMES='1800',BT3_TAG_TRACE='1',
 BT3_TAG_TEST_CINEMA='32' if a.deflect_off else '31',BT3_TAG_SPECIAL_CHARACTER=str(a.character),BT3_UPDATE_CHECK='0',SDL_AUDIO_DRIVER='dummy')
if a.lifetime or a.ground:env['BT3_TAG_SUPER_LIFETIME_TEST']='2' if a.ground else '1'
if a.gpu:env.update(BT3_SHOT_DIR=str(out))
if a.shots:env.update(BT3_SHOT=str(a.shot_every),BT3_SHOT_FROM=str(a.shot_from),BT3_SHOT_TO=str(a.shot_to))
with (out/'game.log').open('w') as f:r=subprocess.run([str(a.exe.resolve())],cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=180)
s=(out/'game.log').read_text(errors='replace')
checks=list(range(3300,3340))+list(range(3440,3450))+[3496,3497,3498,3499]+([3550,3551,3552,99] if a.deflect_off else [3500,3501,3502,3503,99])
checks+=list(range(3600,3640))+list(range(3650,3660))+list(range(3670,3680))
checks+=[3700+n*4+step for n in range(10) for step in (1,2)]
if not a.deflect_off:checks.append(3580)
if a.lifetime or a.ground:checks.append(3590)
if a.lifetime and not a.ground:checks.append(3591)
if a.ground:checks+=[3581,3582,3585,3586,3587,3588]
elif a.lifetime:checks+=list(range(3581,3587))
missing=[n for n in checks if f'PASS check={n}' not in s]
passed=r.returncode==0 and not missing and 'fixture: FAIL' not in s
(out/'result.json').write_text(json.dumps(dict(passed=passed,exit=r.returncode,missing=missing,executable_sha256=hashlib.sha256(a.exe.read_bytes()).hexdigest()),indent=2)+'\n')
print(('PASS' if passed else 'FAIL')+' native Blast 2 combat; missing='+str(missing),flush=True)
raise SystemExit(0 if passed else 1)
