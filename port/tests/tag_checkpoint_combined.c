#include "../include/tag_checkpoint_combined.h"
#include "../include/tag_checkpoint_disc_set.h"
#include "../include/tag_checkpoint_task_pool.h"
#include "../include/tag_checkpoint_rng.h"
#include "../include/tag_checkpoint_aura.h"
#include "../include/tag_checkpoint_glow.h"
#include "../include/tag_checkpoint_stage_rigid.h"
#include "../include/tag_checkpoint_stage_objects.h"
#include "../include/tag_checkpoint_roster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char pieces[5][500000],archive[4000000],bad[4000000],fighter[0x1600],gauge[0x38],object[TC_ANIM_OBJECT_BYTES],node[TC_POSE_NATIVE_BYTES],contacts[60];
static unsigned char manager[0x4a0],flames[50*0xd0],sparks[18*0xb0],rigid[TC_RIGID_NATIVE_BYTES],packet[200000];
static void put(unsigned char *p,unsigned n){memcpy(p,&n,4);}static unsigned get(const unsigned char *p){unsigned n;memcpy(&n,p,4);return n;}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static void put64(unsigned char *p,uint64_t x){put(p,x);put(p+4,x>>32);}
unsigned long long TagNet_BuildIdentity(void){return UINT64_C(0x123456789abcdef0);}
int Port_CheckpointCombinedSection(unsigned k,const unsigned char **p,size_t *n){(void)k;(void)p;(void)n;return 0;}
int main(int argc,char **argv){
 static unsigned char ground[TC_GROUND_NATIVE_BYTES],volumeWork[TC_VOL_WORK_BYTES];
 TcCombinedPart parts[5],view[5],before[5];TcCombinedContext c={UINT64_C(0x123456789abcdef0),2,1,30};
 static unsigned char gm[0x700],gp[70*0xc0],gf[TC_GLOW_FRAME_MAX];TcGlowBinding gb={0};
 TcDiscSet discs={0};TcTaskPool pool={0};TcRng rng={0};TcAuraBinding aura={0};TcRigidBinding rb={rigid,sizeof(rigid),0x100000};TcStageObjectsBinding stage={0};
 TcRosterActorBinding actor={0};TcRosterBinding roster={1,&actor,{15,contacts,sizeof(contacts)}};size_t n,bytes,record,at;unsigned i,j;
 if(argc==2){FILE *f=fopen(argv[1],"rb");long length;unsigned char *input;assert(f && !fseek(f,0,SEEK_END));length=ftell(f);assert(length>=64 && length<=TC_COMBINED_MAX && !fseek(f,0,SEEK_SET));bytes=length;input=malloc(bytes);assert(input && fread(input,1,bytes,f)==bytes && fgetc(f)==EOF);fclose(f);c.build=(uint64_t)get(input+16)|((uint64_t)get(input+20)<<32);c.stage=get(input+24);c.actors=get(input+28);assert(TcCombined_Inspect(input,bytes,&c,view));free(input);puts("PASS external Python archive validated by C");return 0;}
 discs.queue.owners=15;discs.queue.capacity=150;for(i=0;i<15;i++)discs.queue.head[i]=discs.queue.tail[i]=UINT32_MAX;for(i=0;i<150;i++){discs.queue.node[i].task=discs.queue.node[i].next=UINT32_MAX;pool.order[i]=i;}pool.count=150;rng.vu0=0x3f800000;
 assert(TcDiscSet_Encode(&discs,packet,sizeof(packet),&n) && n==1984);assert(TcTaskPool_Encode(&pool,packet+n,sizeof(packet)-n,&record) && record==632);assert(TcRng_Encode(&rng,packet+n+record,TC_RNG_BYTES));record=5144;
 memcpy(pieces[0],"TCDB0001",8);put(pieces[0]+8,32+9*record);put64(pieces[0]+16,c.build);put(pieces[0]+24,record);put(pieces[0]+28,9);for(i=0;i<9;i++)memcpy(pieces[0]+32+i*record,packet,record);parts[0]=(TcCombinedPart){pieces[0],32+9*record};
 put(manager,1);put(manager+4,50);put(manager+8,18);aura.count=1;aura.manager=manager;aura.flames=flames;aura.sparks=sparks;aura.flameBase=0x100000;aura.sparkBase=0x200000;n=TcAura_Bytes(1);assert(TcAura_Capture(&aura,packet,n));
 put(gm,1);put(gm+4,70);put(gm+8,0x300000);gb.count=1;gb.manager=gm;gb.parts=gp;gb.partBase=0x300000;
 memcpy(gf,"TCGF0002",8);put(gf+8,TcGlowFrame_Bytes(1));put(gf+12,1);put(gf+20,TcGlow_Bytes(1));put(gf+32,UINT32_MAX);
 assert(TcGlow_Capture(&gb,gf+118,TcGlow_Bytes(1)) && TcGlowFrame_Validate(gf,TcGlowFrame_Bytes(1)));
 memcpy(packet+n,gf,TcGlowFrame_Bytes(1));n+=TcGlowFrame_Bytes(1);

 for(j=1;j<4;j++){
  unsigned steps=j==1?9:10;
  if(j==2){for(i=0;i<128;i++)put(rigid+i*0x240+12,i+1);assert(TcRigid_Capture(&rb,packet,sizeof(packet),&n));}
  if(j==3){stage.stage=2;assert(TcStageObjects_Capture(&stage,packet,sizeof(packet),&n));}
  memcpy(pieces[j],j==1?"TCAJ0002":j==2?"TCRJ0001":"TCSJ0001",8);put(pieces[j]+8,n);put(pieces[j]+12,steps);put64(pieces[j]+16,c.build);
  for(i=0;i<steps;i++)memcpy(pieces[j]+24+i*n,packet,n);parts[j]=(TcCombinedPart){pieces[j],24+steps*n};
 }
 actor.blink=(TcBlinkBinding){object,NULL,sizeof(object),0};actor.volumes=(TcVolumeBinding){object,volumeWork,sizeof(object),sizeof(volumeWork),0,{{0}}};actor.ground=(TcGroundBinding){ground,sizeof(ground)};actor.core=(TcFighterBinding){0,0,0,0,fighter,gauge,sizeof(fighter),sizeof(gauge)};actor.animation.object=object;actor.animation.objectBytes=sizeof(object);actor.pose.count=1;actor.pose.node[0]=(TcPoseLocalNode){0,node,sizeof(node)};
 assert(TcRoster_Capture(&roster,packet,sizeof(packet),&n));memcpy(pieces[4],"TCRF0002",8);put(pieces[4]+12,10);put64(pieces[4]+16,c.build);put(pieces[4]+24,112);at=112;
 for(i=0;i<10;i++){put(pieces[4]+32+i*8,at);put(pieces[4]+36+i*8,n);memcpy(pieces[4]+at,packet,n);at+=n;}assert(TcRng_Encode(&rng,pieces[4]+at,TC_RNG_BYTES));at+=TC_RNG_BYTES;put(pieces[4]+8,at);parts[4]=(TcCombinedPart){pieces[4],at};
 assert(TcCombined_Encode(parts,&c,archive,sizeof(archive),&bytes));assert(TcCombined_Inspect(archive,bytes,&c,view));memcpy(before,view,sizeof(view));
 /* A bad task slot in the final glow sample must fail even with an updated
    section checksum; no earlier section may be exposed on rejection. */
 memcpy(bad,archive,bytes);{
  unsigned d=64+24,section=get(bad+d+8),stride=get(bad+section+8);
  unsigned glow=section+24+8*stride+TcAura_Bytes(1);
  put(bad+glow+32+64,1);
  put64(bad+d+16,sum(bad+section,get(bad+d+4)));
  assert(!TcCombined_Inspect(bad,bytes,&c,view) && !memcmp(before,view,sizeof(view)));
 }

 memcpy(bad,archive,bytes);bad[bytes-1]^=1;assert(!TcCombined_Inspect(bad,bytes,&c,view) && !memcmp(before,view,sizeof(view)));
 /* Recompute checksum after corrupting a LATE nested record: schema validation
    must still fail, not merely the outer integrity check. */
 put(bad+bytes-TC_RNG_BYTES-4,0x80000000);put64(bad+64+4*24+16,sum(bad+get(bad+64+4*24+8),get(bad+64+4*24+4)));assert(!TcCombined_Inspect(bad,bytes,&c,view));
 memcpy(bad,archive,bytes);put(bad+bytes-TC_RNG_BYTES+12,65535);put64(bad+64+4*24+16,sum(bad+get(bad+64+4*24+8),get(bad+64+4*24+4)));assert(!TcCombined_Inspect(bad,bytes,&c,view));
 memcpy(bad,archive,bytes);put(bad+64+24,1);assert(!TcCombined_Inspect(bad,bytes,&c,view));
 memcpy(bad,archive,bytes);put(bad+64+24+8,get(bad+64+8));assert(!TcCombined_Inspect(bad,bytes,&c,view));
 assert(!TcCombined_Inspect(archive,bytes-1,&c,view));c.build++;assert(!TcCombined_Inspect(archive,bytes,&c,view));c.build--;c.stage++;assert(!TcCombined_Inspect(archive,bytes,&c,view));c.stage--;c.actors++;assert(!TcCombined_Inspect(archive,bytes,&c,view));
 puts("PASS combined archive validates all five nested trace schemas before exposure; rejects late corruption even with recomputed checksum, duplicate/overlapping sections, truncation and wrong build/map/roster");return 0;
}
