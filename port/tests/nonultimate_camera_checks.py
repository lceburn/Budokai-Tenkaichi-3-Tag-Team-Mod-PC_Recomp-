"""Compile the production update body with controlled camera collaborators."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import portsrc

root=Path(__file__).resolve().parents[2]
source=(root/'src/battle/btl_char_cam_modes.c').read_text()
start=source.index('void ChrCam_Update(ChrCamChr *chr) {')
end=source.index('\n/* Largest side angle',start)
prefix='''#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "battle/btl_char_cam_int.h"
#include "battle/btl_camera_policy.h"
static int TagCamera_FreeLook(ChrCamChr *);
'''
with tempfile.TemporaryDirectory() as directory:
    directory=Path(directory)
    unit=directory/'update.c'
    unit.write_text(prefix+source[start:end]+(root/'port/tests/nonultimate_camera_update.c').read_text())
    common=['cc','-std=gnu99','-w','-ffunction-sections','-fdata-sections','-I'+str(root/'include'),'-I'+str(root/'port/include')]
    for name,path in [('policy',root/'port/tests/nonultimate_camera.c'),('priority',root/'port/tests/nonultimate_camera_priority.c'),('update',unit)]:
        exe=directory/name
        subprocess.run(common+[str(path),'-Wl,--gc-sections','-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    demo=directory/'demo.c'
    demo.write_text(portsrc.enable_attempts((root/'src/battle/btl_demo_cam.c').read_text())[0])
    exe=directory/'demo'
    subprocess.run(common+['-DDEMO_SOURCE="'+str(demo)+'"',str(root/'port/tests/nonultimate_demo_camera.c'),'-Wl,--gc-sections','-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    source=(root/'src/battle/btl_char_mgr.c').read_text()
    start=source.index('void BtlChars_UpdateObjFlag2(void) {')
    end=source.index('\n/* Clears bit 1',start)
    visibility=directory/'visibility.c'
    visibility.write_text('''#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "battle/btl_char_mgr.h"
'''+(root/'port/tests/nonultimate_camera_visibility.c').read_text()+source[start:end]+(root/'port/tests/nonultimate_camera_visibility_main.c').read_text())
    exe=directory/'visibility'
    subprocess.run(common+[str(visibility),'-Wl,--gc-sections','-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
    source=(root/'src/battle/btl_cam.c').read_text()
    start=source.index('s32 BtlCam_UpdateOverride(void) {')
    end=source.index('\n/* Clears the debug camera',start)
    dispatch=directory/'dispatch.c'
    dispatch.write_text('''#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "battle/btl_cam.h"
#include "battle/btl_demo_cam.h"
'''+(root/'port/tests/nonultimate_camera_override.c').read_text()+source[start:end]+(root/'port/tests/nonultimate_camera_override_main.c').read_text())
    exe=directory/'dispatch'
    subprocess.run(common+[str(dispatch),'-Wl,--gc-sections','-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
