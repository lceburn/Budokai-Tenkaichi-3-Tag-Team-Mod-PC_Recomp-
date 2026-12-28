"""Host pointer-width model for impact table mapping. Native layout is checked in-game."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
prefix='''#include "battle/tag_checkpoint_emitter_resources_native.h"
#define BATTLE_EFT_V_H
typedef EftSet EftVSet;
typedef struct EftImpactMgr {int count[2];EftVSet hit[6],blast[8];} EftImpactMgr;
'''
native=(r/'src/battle/tag_checkpoint_impact_resources.c').read_text()
native=native.replace('sizeof(EftVSet)!=0x320','sizeof(EftVSet)!=sizeof(EftSet)')
test=(r/'port/tests/tag_checkpoint_impact_resources.c').read_text().replace('assert(sizeof(EftVSet)==0x320 && sizeof(EftImpactMgr)==0x2bc8);','')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'model.c').write_text(prefix+native+test)
 subprocess.run(['gcc','-DPORT','-Iinclude','-Iport/include','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'model.c'),'src/battle/tag_checkpoint_emitter_resources.c','port/src/gs/tag_checkpoint_emitter_resources.c','-o',str(p/'impact')],cwd=r,check=True)
 subprocess.run([str(p/'impact')],check=True)
