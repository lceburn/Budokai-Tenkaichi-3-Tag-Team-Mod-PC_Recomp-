"""Regression test for local dedicated menu input and the join picture."""
from pathlib import Path
import subprocess
import tempfile

src = (Path(__file__).resolve().parents[1]/'src/gs/tag_net.c').read_text()

def section(start, end):
    i = src.index(start)
    return src[i:src.index(end, i)]

probe = """
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint64_t Uint64;
static Uint64 clock_ms;
static Uint64 SDL_GetTicks(void){return clock_ms;}
static int checkpointObserver=1,phase=3,replayLoaded,replayError,watch,practiceMenu;
static int viewing_ffa(void){return watch;}
static struct {int stage;} config={60};
""" + section('static Uint64 ffaRevealAt,', 'static int loadingArena') + section(
    'static int ffaConfirmHeld;', '\n}\n') + """
}
static void sample(unsigned buttons){
""" + section('if(!(buttons&0x4000))ffaConfirmHeld', 'if(edge&8)') + """
}
int main(void){
    unsigned char pad[18]={0};
    practiceMenu=1;
    sample(0x4000);
    practiceMenu=0;
    for(int i=0;i<300;i++){
        sample(0x4000);
        pad[1]=0x3f;
        ffa_filter_confirm(pad);
        assert(pad[1]==0x7f);
    }
    pad[1]=0xff;
    ffa_filter_confirm(pad);
    sample(0x4000);
    pad[1]=0xbf;
    ffa_filter_confirm(pad);
    assert(pad[1]==0xbf);
    setenv("BT3_PERSISTENT_FFA","1",1);
    assert(ffa_loading_arena()==60);
    replayLoaded=1;clock_ms=9000;
    assert(ffa_loading_arena()==60);
    clock_ms=10999;assert(ffa_loading_arena()==60);
    clock_ms=11000;assert(ffa_loading_arena()==60);
    ffaModelReadyAt=clock_ms+200;
    clock_ms=11199;assert(ffa_loading_arena()==60);
    clock_ms=11200;assert(ffa_loading_arena()==-1);
    phase=2;assert(ffa_loading_arena()==-1);
    phase=4;config.stage=1;assert(ffa_loading_arena()==1);
    clock_ms+=8000;assert(ffa_loading_arena()==-1);
    watch=1;assert(ffa_loading_arena()==-1);
    watch=0;replayError=1;assert(ffa_loading_arena()==-1);
    puts("PASS held confirm, other buttons, new dash, two-second reveal, rejoin and spectator");
}
"""
with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp)/'probe'
    subprocess.run(['gcc','-std=gnu99','-x','c','-','-o',str(exe)],input=probe,text=True,check=True)
    subprocess.run([str(exe)],check=True)
