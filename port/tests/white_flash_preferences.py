"""Check the Effects checkbox against production preference loading and saving."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
ui = (root / 'port/src/gs/ui.cpp').read_text()
draw = (root / 'port/src/gs/gs_draw.c').read_text()
checkbox = ui[ui.index('    bool noWhiteFlash ='):ui.index('    ImGui::SetItemTooltip("Hide white screen flashes')]
load = next(line for line in draw.splitlines() if 'gsFxOff =' in line and 'BT3_FX_OFF' in line)
apply = next(line for line in draw.splitlines() if 'gsFxOff = (unsigned)v->fxOff' in line)
save = next(line for line in draw.splitlines() if 'Port_SettingSave("fx_off"' in line)
query = draw[draw.index('int Port_FxOff(int bit)'):draw.index('\nvoid GsGpu_GetSettings')]
code = r'''
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cstdio>
extern "C" int Port_Setting(const char *,int);
extern "C" void Port_SettingSave(const char *,int);
extern "C" void Port_SettingsWrite(void);
static unsigned gsFxOff;
struct PortVideo {int fxOff;};
static int request;
namespace ImGui {
static bool Checkbox(const char *label,bool *value) {
    assert(!strcmp(label,"Disable super/ultimate white screen flash"));
    if(request<0)return false;
    *value=request!=0;return true;
}}
'''+query+'\nstatic void edit(PortVideo &v) {\n'+checkbox+'}\nstatic void load() {\n'+load+'}\nstatic void apply(PortVideo *v) {\n'+apply+save+'\nPort_SettingsWrite();}\n'+r'''
int main(int argc,char **argv) {
    assert(argc==3);load();
    assert(gsFxOff==(unsigned)atoi(argv[1]));
    if(atoi(argv[2])<0)return 0;
    for(unsigned old=0;old<256;old++) {
        PortVideo v={(int)old};request=1;edit(v);apply(&v);
        assert(gsFxOff==(old|256) && Port_FxOff(256));
        request=-1;edit(v);assert(v.fxOff==(int)(old|256));
        request=0;edit(v);apply(&v);
        assert(gsFxOff==old && !Port_FxOff(256));
    }
    PortVideo v={165};request=atoi(argv[2]);edit(v);apply(&v);
    assert(gsFxOff==(unsigned)(165|(request?256:0)));
    puts("PASS: checkbox preserves all existing effect combinations and persists its choice");
}
'''
with tempfile.TemporaryDirectory(prefix='bt3-flash-setting-') as tmp:
    tmp = Path(tmp)
    (tmp / 'check.cpp').write_text(code)
    subprocess.run(['cc','-c','-fsanitize=address,undefined','-pthread',str(root/'port/src/plat_settings.c'),'-o',str(tmp/'settings.o')],check=True)
    subprocess.run(['c++','-std=c++17','-fsanitize=address,undefined','-pthread',str(tmp/'check.cpp'),str(tmp/'settings.o'),'-o',str(tmp/'check')],check=True)
    env = dict(os.environ, BT3_SETTINGS=str(tmp/'settings.txt'))
    env.pop('BT3_FX_OFF',None)
    for expected,change in [(0,1),(421,-1),(421,0),(165,-1)]:
        subprocess.run([str(tmp/'check'),str(expected),str(change)],env=env,check=True)
    env['BT3_FX_OFF']='511'
    subprocess.run([str(tmp/'check'),'511','-1'],env=env,check=True)
    print('PASS: default off, enabled/disabled restart round trips, existing effects and environment override')
