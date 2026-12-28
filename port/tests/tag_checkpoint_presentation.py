"""Production checkpoint presentation catch-up and spectator dispatch checks."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'port/src/gs/tag_net.c').read_text();body=s[s.index('int TagNet_CheckpointCatchup(void)'):s.index('int TagNet_Resim(void)')]
s=(r/'port/src/gs/net.c').read_text();start=s.index('int Port_NetSpecSkip(void)');body+=s[start:s.index('/* A blank of the spectator.',start)]
prefix=r"""
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
static int gPortResim;
static int apply,enabled=1,replayLoaded,replayError,phase=4,sMode,sSpecSkip,sSpecNudge;
static struct {uint64_t boundary;} replayTail;
static struct {uint64_t feedHead;} peers[1];static struct {uint64_t readMax;} replayFeed;
static int checkpoint_observer_apply(void){return apply;}
static int TagNet_Enabled(void){return enabled;}
"""
test=r"""
int main(void){
 apply=1;peers[0].feedHead=1000;replayFeed.readMax=1;assert(!Port_NetSpecSkip());
 replayLoaded=1;replayFeed.readMax=879;assert(!Port_NetSpecSkip());
 replayFeed.readMax=878;assert(Port_NetSpecSkip());checkpoint_presentation();assert(gPortResim);
 replayFeed.readMax=991;assert(Port_NetSpecSkip());
 replayFeed.readMax=992;assert(!Port_NetSpecSkip());checkpoint_presentation();assert(!gPortResim);
 replayFeed.readMax=0;assert(Port_NetSpecSkip());
 apply=0;assert(!Port_NetSpecSkip());
 apply=1;replayError=1;assert(!Port_NetSpecSkip());replayError=0;
 phase=5;assert(!Port_NetSpecSkip());phase=4;
 peers[0].feedHead=UINT64_MAX;assert(Port_NetSpecSkip());
 replayFeed.readMax=UINT64_MAX;assert(!Port_NetSpecSkip());
 peers[0].feedHead=1000;replayFeed.readMax=0;replayTail.boundary=950;assert(!Port_NetSpecSkip());
 enabled=0;sMode=3;sSpecSkip=1;assert(Port_NetSpecSkip());
 sSpecSkip=0;sSpecNudge=1;assert(Port_NetSpecSkip());sMode=0;assert(!Port_NetSpecSkip());
 assert(peers[0].feedHead==1000 && replayFeed.readMax==0 && replayTail.boundary==950 && phase==4);
 puts("PASS production presentation dispatch: checkpoint observer catch-up, hysteresis, error/phase resets, full clock range and existing spectator path");return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+body+test)
 subprocess.run(['gcc','-std=c11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'unit.c'),'-o',str(p/'unit')],check=True)
 subprocess.run([str(p/'unit')],check=True)
