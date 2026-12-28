#include "../../include/tag_checkpoint_combined.h"
#include "../../include/tag_checkpoint_disc_set.h"
#include "../../include/tag_checkpoint_task_pool.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../../include/tag_checkpoint_aura.h"
#include "../../include/tag_checkpoint_glow.h"
#include "../../include/tag_checkpoint_stage_rigid.h"
#include "../../include/tag_checkpoint_stage_objects.h"
#include "../../include/tag_checkpoint_roster.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static void wr64(unsigned char *p,uint64_t x){wr(p,(uint32_t)x);wr(p+4,(uint32_t)(x>>32));}
static uint64_t checksum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int trace(unsigned kind,const TcCombinedPart *v,const TcCombinedContext *c){
 const unsigned char *p=v->data;size_t header,record;unsigned count,i;
 if(!p || v->bytes<24 || rd64(p+16)!=c->build)return 0;
 if(kind==TC_COMBINED_DISCS){
  TcDiscSet s;TcTaskPool pool;TcRng rng;unsigned shots;if(v->bytes<32 || memcmp(p,"TCDB0001",8) || rd(p+8)!=v->bytes || rd(p+28)!=9)return 0;
  shots=rd(p+12);if(shots>150)return 0;record=5144+shots*340;if(rd(p+24)!=record || v->bytes!=32+9*record)return 0;
  for(i=0;i<9;i++){
   const unsigned char *r=p+32+i*record;unsigned j;
   if(!TcDiscSet_Decode(r,1984+shots*340,&s) || s.count!=shots || !TcTaskPool_Decode(r+1984+shots*340,632,&pool) || pool.count!=150 || pool.active!=shots || !TcRng_Decode(r+1984+shots*340+632,TC_RNG_BYTES,&rng))return 0;
   for(j=0;j<shots;j++)if(s.shot[j].actor>=c->actors || (s.shot[j].kind!=0 && s.shot[j].kind!=1 && s.shot[j].kind!=3) || s.shot[j].resource!=(s.shot[j].kind==3?0x23bu:0x239u) || pool.order[j]>=shots)return 0;
  }
  return 1;
 }
 if(kind==TC_COMBINED_ROSTER){
  size_t at;if(v->bytes<112 || memcmp(p,"TCRF0002",8) || rd(p+8)!=v->bytes || rd(p+12)!=10 || rd(p+24)!=112 || rd(p+28))return 0;at=112;
  for(i=0;i<10;i++){size_t bytes=rd(p+32+i*8+4);if(rd(p+32+i*8)!=at || bytes>v->bytes-at || !TcRoster_Validate(p+at,bytes) || rd(p+at+12)!=c->actors)return 0;at+=bytes;}
  {TcRng final;if(v->bytes-at!=TC_RNG_BYTES || !TcRng_Decode(p+at,TC_RNG_BYTES,&final))return 0;}return 1;
 }
 header=24;record=rd(p+8);count=kind==TC_COMBINED_AURA?9:10;
 if(record<32 || record>TC_STG_PACKET_MAX || rd(p+12)!=count || record>(v->bytes-header)/count || v->bytes!=header+count*record)return 0;
 if(kind==TC_COMBINED_AURA && memcmp(p,"TCAJ0002",8))return 0;
 if(kind==TC_COMBINED_RIGID && memcmp(p,"TCRJ0001",8))return 0;
 if(kind==TC_COMBINED_OBJECTS && memcmp(p,"TCSJ0001",8))return 0;
 for(i=0;i<count;i++){
  const unsigned char *r=p+header+i*record;
  if(kind==TC_COMBINED_AURA){size_t a=TcAura_Bytes(c->actors),g=TcGlowFrame_Bytes(c->actors);
   if(record!=a+g || !TcAura_Validate(r,a) || rd(r+12)!=c->actors || !TcGlowFrame_Validate(r+a,g))return 0;
  }
  if(kind==TC_COMBINED_RIGID && !TcRigid_Validate(r,record))return 0;
  if(kind==TC_COMBINED_OBJECTS && (!TcStageObjects_Validate(r,record) || rd(r+12)!=c->stage))return 0;
 }
 return 1;
}
int TcCombined_Inspect(const unsigned char *p,size_t bytes,const TcCombinedContext *c,TcCombinedPart out[TC_COMBINED_PARTS]){
 TcCombinedPart parts[TC_COMBINED_PARTS];size_t at=64+24*TC_COMBINED_PARTS;unsigned i;
 if(!p || !c || !out || bytes<at || bytes>TC_COMBINED_MAX || memcmp(p,"TCCOMB01",8) || rd(p+8)!=bytes || rd(p+12)!=TC_COMBINED_PARTS || rd64(p+16)!=c->build || rd(p+24)!=c->stage || rd(p+28)!=c->actors || rd(p+32)!=c->tick || rd(p+36)!=31 || rd(p+40)!=1 || !c->actors || c->actors>15 || c->stage>=65536 || c->tick!=30)return 0;
 for(i=44;i<64;i++)if(p[i])return 0;
 for(i=0;i<TC_COMBINED_PARTS;i++){
  const unsigned char *d=p+64+i*24;size_t n=rd(d+4);
  if(rd(d)!=i+1 || rd(d+8)!=at || rd(d+12) || n>bytes-at || rd64(d+16)!=checksum(p+at,n))return 0;
  parts[i].data=p+at;parts[i].bytes=n;if(!trace(i+1,&parts[i],c))return 0;at+=n;
 }
 if(at!=bytes)return 0;memcpy(out,parts,sizeof(parts));return 1;
}
int TcCombined_Encode(const TcCombinedPart parts[TC_COMBINED_PARTS],const TcCombinedContext *c,unsigned char *p,size_t capacity,size_t *written){
 size_t at=64+24*TC_COMBINED_PARTS;unsigned i;TcCombinedPart checked[TC_COMBINED_PARTS];
 if(!parts || !c || !p || !written || capacity<at)return 0;
 for(i=0;i<TC_COMBINED_PARTS;i++)if(!parts[i].data || parts[i].bytes>TC_COMBINED_MAX-at || (at+=parts[i].bytes)>capacity)return 0;
 memset(p,0,64+24*TC_COMBINED_PARTS);memcpy(p,"TCCOMB01",8);wr(p+8,at);wr(p+12,TC_COMBINED_PARTS);wr64(p+16,c->build);wr(p+24,c->stage);wr(p+28,c->actors);wr(p+32,c->tick);wr(p+36,31);wr(p+40,1);at=64+24*TC_COMBINED_PARTS;
 for(i=0;i<TC_COMBINED_PARTS;i++){unsigned char *d=p+64+i*24;wr(d,i+1);wr(d+4,parts[i].bytes);wr(d+8,at);wr64(d+16,checksum(parts[i].data,parts[i].bytes));memcpy(p+at,parts[i].data,parts[i].bytes);at+=parts[i].bytes;}
 if(!TcCombined_Inspect(p,at,c,checked))return 0;*written=at;return 1;
}
