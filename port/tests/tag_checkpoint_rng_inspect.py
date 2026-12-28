"""Read-only RNG audit must not enable native restoration."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
source=r'''
#define _POSIX_C_SOURCE 200809L
#include "tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned long long gPortRandNext=123;
uint32_t gPortVu0R=0x3f800001;
extern int Port_CheckpointImpactRngWrite(unsigned,unsigned,unsigned,unsigned);
extern int Port_CheckpointImpactRngRead(unsigned,unsigned,unsigned,unsigned);
extern int Port_CheckpointRngInspect(unsigned,unsigned,unsigned,unsigned);
extern int Port_CheckpointRngWrite(unsigned,unsigned,unsigned,unsigned);
extern int Port_CheckpointRngRead(unsigned,unsigned,unsigned,unsigned);
static unsigned mt[624],index=20,scene=15;
static unsigned char packet[TC_RNG_BYTES];static TcRng decoded;
#define CALL(f) f((unsigned)(uintptr_t)mt,(unsigned)(uintptr_t)&index,(unsigned)(uintptr_t)&scene,(unsigned)(uintptr_t)packet)
int main(void){unsigned i;for(i=0;i<624;i++)mt[i]=i+1;
 assert((uintptr_t)packet<=UINT32_MAX);
 assert(!CALL(Port_CheckpointRngInspect) && !CALL(Port_CheckpointRngWrite) && !CALL(Port_CheckpointRngRead));
 setenv("BT3_CHECKPOINT_FRAME_AUDIT","1",1);
 assert(CALL(Port_CheckpointRngInspect) && TcRng_Decode(packet,sizeof(packet),&decoded));
 assert(decoded.index==20 && decoded.scene==15 && decoded.libc==123 && decoded.vu0==0x3f800001);
 assert(!memcmp(decoded.mt,mt,sizeof(mt)) && index==20 && scene==15 && gPortRandNext==123 && gPortVu0R==0x3f800001);
 assert(!CALL(Port_CheckpointRngWrite) && !CALL(Port_CheckpointRngRead));
 scene=150889;assert(!CALL(Port_CheckpointRngInspect));scene=15;
 assert(!CALL(Port_CheckpointImpactRngWrite) && !CALL(Port_CheckpointImpactRngRead));
 setenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST","1",1);
 assert(CALL(Port_CheckpointImpactRngWrite) && CALL(Port_CheckpointImpactRngRead));
 assert(!CALL(Port_CheckpointRngWrite) && !CALL(Port_CheckpointRngRead));
 unsetenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST");
 assert(!CALL(Port_CheckpointImpactRngRead));
 setenv("BT3_CHECKPOINT_DISC_POOL_TEST","1",1);
 assert(CALL(Port_CheckpointRngWrite) && CALL(Port_CheckpointRngRead));
 puts("PASS RNG inspection: audit-only read, all five domains unchanged, malformed state rejected, restoration remains separately gated");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(source)
 subprocess.run(['gcc','-std=gnu11','-g','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Iport/include',str(p/'test.c'),'port/src/gs/tag_checkpoint_rng_probe.c','port/src/gs/tag_checkpoint_rng.c','-o',str(p/'test')],cwd=r,check=True)
 subprocess.run([str(p/'test')],check=True)
