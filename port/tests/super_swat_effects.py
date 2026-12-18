"""Production effect-part routing: stationary swat glow versus live projectile."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'src/battle/eft_i.c').read_text();body=s[s.index('static void TagCombat_KillSwatPart('):]
prefix=r'''
#include "battle/eft_i.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int calls,kills,starts,mainCalls,lastOwner;static Vec4 lastPos;
static int fake[8];
static void kill(void *h){assert(h>= (void *)fake && h<(void *)(fake+8));kills++;}
#define K(name) void name(void *h){kill(h);}
K(EftRay_Kill) K(EftRays_Kill) K(EftBill_Kill) K(EftRibbon_Kill) K(EftChain_Kill)
K(EftAnimPart_Kill) K(EftPtcl_Kill) K(EftQuad_Kill) K(EftPart10_Kill) K(EftLink_Kill) K(EftZap_Kill)
void BtlCharApi_GetNodePos(int id,int node,Vec4 *out){assert(id==7);*out=(Vec4){70,node==0x30?30:11,0,1};}
int EftEmit_GetFlagsFromMask(EftEmitSet *s,EftEmitState *st,int id,int g,int i,int end,int kill,int mask){(void)s;(void)st;(void)g;(void)i;assert(id==0 && !kill && !mask);return end?2:16;}
void EftEmit_SpawnOwn(EftEmitSet *s,EftEmitState *st,EftEmitNodes *n,Vec4 *p,Vec4 *d,int g,int i,int f,float scale){(void)st;(void)d;(void)i;(void)f;(void)scale;assert(s->owner->objId==0 && p->x==400);if(g==17)assert(n->n[0][0].pos.x==380 && n->flags==0x555);mainCalls++;}
void EftEmit_Spawn(EftEmitSet *s,EftEmitState *st,EftEmitNodes *n,Vec4 *p,Vec4 *d,int id,int node,int own,int g,int i,int f,float scale){
 (void)s;(void)st;(void)node;(void)own;(void)i;(void)scale;calls++;lastOwner=id;assert(id==7);
 assert(d->x==1 && d->y==-.2f && d->z==0);
 assert(!(f&EFT_SPAWN_KILL));
 if(f&EFT_SPAWN_START){assert(!st->handle[0].h[s->grp[g].first+i]);starts++;st->handle[0].h[s->grp[g].first+i]=fake+2;}
 assert((n->flags&0xFFF)==0x555);lastPos=*p;
 assert(p->x==70 && p->y==(g==2?11:30));
 assert(n->n[1][0].pos.x==70 && n->n[1][1].pos.x==70);
}
'''
main=r'''
int main(void){
 EftEmitSet set={0},before;EftEmitDef def[3]={{0}};EftOwner owner={0};EftEmitState state={0};EftEmitNodes nodes={0},oldNodes;
 Vec4 pos={400,1,2,1},origin={380,1,2,1},dir={1,-.2f,0,0};int i;
 set.defs=def;set.owner=&owner;set.grp[9].first=0;set.grp[2].first=1;set.grp[17].first=2;
 def[0].node=1;def[0].scale0=1;def[1].node=5;def[1].scale0=1;
 nodes.n[1][0].id=0x30;nodes.n[1][1].id=0x30;oldNodes=nodes;before=set;
 state.handle[0].h[0]=fake;state.handle[1].h[0]=fake+1;
 for(i=0;i<15;i++)TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,i,0,9,0,1);
 assert(starts==1 && kills==2 && calls==15 && lastPos.y==30 && lastOwner==7);
 TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,15,0,9,0,1);assert(kills==3 && !state.handle[0].h[0] && !state.handle[1].h[0]);
 state.handle[0].h[1]=fake;state.handle[1].h[1]=fake+1;
 TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,0,0,2,0,1);assert(lastPos.y==11 && kills==5 && !state.handle[1].h[1]);
 TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,15,0,2,0,1);
 assert(kills==6 && !state.handle[0].h[1] && !state.handle[1].h[1]);
 def[0].node=5;
 TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,16,0,9,0,1);assert(mainCalls==1);
 TagCombat_SwatPart(&set,&state,&nodes,&pos,&origin,&dir,7,16,0,17,0,1);assert(mainCalls==2);
 assert(!memcmp(&set,&before,sizeof set) && !memcmp(&nodes,&oldNodes,sizeof nodes));
 assert(owner.objId==0 && pos.x==400 && dir.x==1);
 puts("PASS production effects: hand emission and body rays rebound to defender, both paired handles killed and cleared before restart and after 15 updates, one restart only, live core remains routed normally, shared source/nodes unchanged");
}
'''
with tempfile.TemporaryDirectory() as d:
 c=Path(d)/'fx.c';exe=Path(d)/'fx';c.write_text(prefix+body+main)
 subprocess.run(['gcc','-std=gnu99','-Iinclude','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(c),'-o',str(exe)],cwd=r,check=True)
 subprocess.run([str(exe)],check=True)
