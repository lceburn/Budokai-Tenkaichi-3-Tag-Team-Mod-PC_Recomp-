"""Actual effect codecs through the production inspection/store switch."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'port/src/gs/tag_checkpoint_current_capture.c').read_text()
body=s[s.index('static int graphPayload'):s.index('static void finish')]
prefix=r'''
#include "tag_checkpoint_charge_graph.h"
#include "tag_checkpoint_emitter_bundle.h"
#include "tag_checkpoint_emitter_resources.h"
#include "tag_checkpoint_rng.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define Port_Ptr(a) ((void *)(uintptr_t)(a))
static unsigned activeTick,map,count,writes;static int bad;
static unsigned long long TagNet_BuildIdentity(void){return 123;}
static int store(unsigned i,const unsigned char *p,size_t n){writes++;return 1;}
static void wr(unsigned char *p,unsigned x){memcpy(p,&x,4);}
static TcChargeGraph graph,oldGraph;
static TcEmitterBundle bundle,oldBundle;
static TcEmitterResources keys,oldKeys;
'''
test=r'''
int main(void){unsigned i;TcRng rng={0};rng.vu0=0x3f800000;
 for(i=0;i<60;i++)bundle.particles.head[i]=bundle.particles.tail[i]=TC_PARTICLES_NONE;
 for(i=0;i<500;i++)bundle.particles.particle[i].next=bundle.particles.particle[i].prev=TC_PARTICLES_NONE;
 assert(TcRng_Encode(&rng,bundle.rng,TC_RNG_BYTES));oldBundle=bundle;oldGraph=graph;oldKeys=keys;
 assert((uintptr_t)&graph<=UINT32_MAX && (uintptr_t)&bundle<=UINT32_MAX);
 assert(Port_CheckpointInspectGraph((unsigned)(uintptr_t)&graph,sizeof(graph),8,4));
 assert(Port_CheckpointInspectEmitters((unsigned)(uintptr_t)&keys,sizeof(keys),(unsigned)(uintptr_t)&bundle,sizeof(bundle),8,4));
 assert(!writes && !memcmp(&bundle,&oldBundle,sizeof(bundle)) && !memcmp(&graph,&oldGraph,sizeof(graph)) && !memcmp(&keys,&oldKeys,sizeof(keys)));
 assert(!Port_CheckpointCurrentGraph((unsigned)(uintptr_t)&graph,sizeof(graph),8,4));
 assert(!Port_CheckpointCurrentEmitters((unsigned)(uintptr_t)&keys,sizeof(keys),(unsigned)(uintptr_t)&bundle,sizeof(bundle),8,4));
 graph.parents=16;assert(!Port_CheckpointInspectGraph((unsigned)(uintptr_t)&graph,sizeof(graph),8,4));graph=oldGraph;
 bundle.count=61;assert(!Port_CheckpointInspectEmitters((unsigned)(uintptr_t)&keys,sizeof(keys),(unsigned)(uintptr_t)&bundle,sizeof(bundle),8,4));assert(!writes);
 puts("PASS production effect inspection with actual codecs: no active capture needed, no section stores, native inputs unchanged, malformed graph/bundle rejected");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(prefix+body+test)
 sources=['charge_graph','emitter_resources','emitter_bundle','particles','rng','emitter']
 subprocess.run(['gcc','-std=gnu11','-g','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Iport/include',str(p/'test.c')]+['port/src/gs/tag_checkpoint_'+x+'.c' for x in sources]+['-o',str(p/'test')],cwd=r,check=True)
 subprocess.run([str(p/'test')],check=True)
