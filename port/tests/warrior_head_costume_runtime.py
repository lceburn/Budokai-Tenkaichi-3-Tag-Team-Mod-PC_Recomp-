"""Use real pad input to pick a Whole Head outfit, verify preview, then discard.

Use a disposable library whose first entry has Videl head/face/hair without a
costume suffix. No reference builder is launched; match the launcher's flags.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time
from warrior_runtime import warrior_inputs

root=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data', type=Path, required=True)
p.add_argument('--expected-model', type=Path, required=True)
p.add_argument('--output', type=Path, required=True)
p.add_argument('--exe', type=Path, default=root/'port/build/bt3.exe')
p.add_argument('--save', action='store_true', help='Save the changed first test character instead of discarding')
a=p.parse_args();data=a.data.resolve();out=a.output.resolve()
out.mkdir(parents=True,exist_ok=False)
before=warrior_inputs(data)
events='150:down,210:down,270:down,330:down,390:down,450:cross,900:down,960:cross,1020:r1,1080:cross,1140:r1,1200:r1,1260:cross,3000:triangle,3060:triangle,3120:cross'
if a.save:events=events.split(',3000:triangle')[0]+',2600:start,3300:cross'
env={k:v for k,v in os.environ.items() if not k.startswith('BT3_')}
capture=out/'capture.ppm';log=out/'game.log'
env.update(BT3_DATA=str(data),BT3_GS='gpu',BT3_TAG_TEAM='1',BT3_WARRIOR_MODELS='1',
           BT3_WARRIOR_NATIVE_HEAD_TEST='1',BT3_WARRIOR_NATIVE_HAND_TEST='1',BT3_WARRIOR_NATIVE_BODY_TEST='1',
           BT3_TAG_MENU_TEST='main',BT3_TAG_TRACE='1',BT3_LOAD_TRACE='1',BT3_UPDATE_CHECK='0',
           BT3_WINDOW='1024x768',BT3_SETTINGS=str(out/'settings.txt'),BT3_SAVES=str(out/'saves'),
           SDL_AUDIO_DRIVER='dummy',BT3_UI_SHOT=f'2200:{capture.as_posix()}',BT3_PAD=events)
recipe='';preview=None;digest=None;finished=False
with log.open('w') as stream:
    process=subprocess.Popen([str(a.exe.resolve())],cwd=root,env=env,stdout=stream,stderr=subprocess.STDOUT)
    try:
        deadline=time.monotonic()+150
        while time.monotonic()<deadline:
            text=log.read_text(errors='replace')
            if capture.exists() and preview is None:
                pointer=data/f'.warrior-preview-{process.pid}-path.txt'
                if pointer.exists():
                    candidate=(data/pointer.read_text().strip()).resolve()
                    if candidate.is_relative_to(data/'.warrior-builds') and (candidate/'warrior.txt').is_file():
                        preview=candidate
                        recipe=(candidate/'warrior.txt').read_text()
                        model=next(candidate.glob('*_1p.pak'))
                        digest=hashlib.sha256(model.read_bytes()).hexdigest()
            if preview and not preview.exists() and text.count(f'warrior-menu open count={len(before)}')>=2:
                finished=True;break
            if process.poll() is not None:break
            time.sleep(.1)
    finally:
        if process.poll() is None:process.terminate()
        process.wait(timeout=10)
text=log.read_text(errors='replace')
expected=hashlib.sha256(a.expected_model.read_bytes()).hexdigest()
after=warrior_inputs(data);library_ok=before==after
if a.save:
    saved=data/'mods'/before[0]['folder']
    saved_recipe=(saved/'warrior.txt').read_text()
    saved_model=next(saved.glob('*_1p.pak'))
    library_ok=(before[1:]==after[1:] and before[0]['folder']==after[0]['folder'] and
                all(f'{key}=Videl, costume 2' in saved_recipe for key in ('head','face','hair')) and
                hashlib.sha256(saved_model.read_bytes()).hexdigest()==expected)
passed=(finished and capture.exists() and digest==expected and
        all(f'{key}=Videl, costume 2' in recipe for key in ('head','face','hair')) and
        library_ok and preview is not None and not preview.exists() and
        'warrior native stock preview: helper=none' in text and 'bt3 crash' not in text)
record=dict(passed=passed,preview_recipe=recipe,preview_model_hash=digest,
            expected_model_hash=expected,preview_removed=preview is not None and not preview.exists(),
            library_unchanged=before==after,saved=a.save,library_checks=library_ok,capture=str(capture))
(out/'result.json').write_text(json.dumps(record,indent=2)+'\n')
print(('PASS' if passed else 'FAIL')+': head outfit controls, exact native preview, '+('save' if a.save else 'discard')+' and preview cleanup')
raise SystemExit(0 if passed else 1)
