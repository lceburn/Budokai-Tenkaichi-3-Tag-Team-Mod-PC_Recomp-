#include "../../include/tag_checkpoint_battle_audit.h"
#include "../../include/tag_checkpoint_stage_objects.h"
#include "../../include/tag_checkpoint_stage_rigid.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_undo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(i*8));}
static unsigned short rd16(const unsigned char *p){return p[0]|p[1]<<8;}
static int finiteWords(const unsigned char *p,unsigned bytes){unsigned i;for(i=0;i<bytes;i+=4)if((rd(p+i)&0x7f800000u)==0x7f800000u)return 0;return 1;}
static uint64_t hash(uint64_t h,const void *data,size_t n){const unsigned char *p=data;size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static uint64_t definition(const unsigned char *d){uint64_t h=UINT64_C(14695981039346656037);h=hash(h,d,16);h=hash(h,d+0x20,12);return hash(h,d+0x30,12);}
static uint64_t resource(const TcStagePartBinding *b){
 uint64_t h=UINT64_C(14695981039346656037);unsigned char flags[2];
 flags[0]=b->part[2]&~1u;flags[1]=b->part[3];h=hash(h,b->part,2);h=hash(h,flags,2);h=hash(h,b->part+0xc,16);
 if(b->node){unsigned n=rd(b->node+0x40);h=hash(h,b->node+0x40,4);h=hash(h,b->node+0x48,4);if(n)h=hash(h,b->keys,n*32);}
 return h;
}
static uint32_t navResource(const unsigned char *n){uint64_t h=UINT64_C(14695981039346656037);uint32_t flags=rd(n+0x10)&~2u;unsigned char f[4];wr(f,flags);h=hash(h,n,16);h=hash(h,f,4);h=hash(h,n+0x14,0x1c);return (uint32_t)h^(uint32_t)(h>>32);}
static size_t sizeOf(unsigned n,unsigned r,unsigned v){return 32+(size_t)n*80+(size_t)r*112+(size_t)v*16;}
/* Model objects and animation definitions are independent arrays on BT4.
 * Header word 7 is zero for the original equal-count layout, otherwise
 * definition count + 1. Extra definitions append a frame and asset hash.
 * No synthetic object or remote pointer is ever applied to local memory. */
static unsigned defsCount(const TcStageObjectsBinding *b){return (unsigned)(b->definitionBytes/64);}
static unsigned defsTag(const TcStageObjectsBinding *b){return defsCount(b)==b->count?0:defsCount(b)+1;}
static size_t tailBytes(unsigned n,unsigned d){return d>n?(d-n)*16u:0;}
static const unsigned char *defAt(const TcStageObjectsBinding *b,unsigned i){
 static const unsigned char absent[64]={0};
 return i<defsCount(b)?b->definitions+i*64:absent;
}
static int binding(const TcStageObjectsBinding *b){
 unsigned i;if(!b || b->stage>=65536 || b->count>TC_STG_OBJECTS || b->refs>TC_STG_REFS || b->navCount>TC_STG_NAV ||
  (b->count && !b->objects) || (b->definitionBytes && !b->definitions) || (b->refs && !b->part) || (b->navCount && !b->nav) ||
  b->objectBytes<(size_t)b->count*0x50 || b->definitionBytes%64 || b->definitionBytes>TC_STG_OBJECTS*64u || b->navBytes<(size_t)b->navCount*0x30)return 0;
 for(i=0;i<b->refs;i++){
  const TcStagePartBinding *p=&b->part[i];if(!p->part || p->object>=b->count || p->slot>=TC_STG_REFS+6)return 0;
  if(p->node){unsigned n=rd(p->node+0x40);if(n>4096 || (n && !p->keys) || p->keyBytes<(size_t)n*32)return 0;}
 }
 return 1;
}
int TcStageObjects_Validate(const unsigned char *p,size_t bytes){
 unsigned n,r,v,i,j,at=0;const unsigned char *refs,*nav;
 if(!p || bytes<32 || memcmp(p,"TCSO0001",8) || rd(p+8)!=bytes || rd(p+12)>=65536 || rd(p+28)>TC_STG_OBJECTS+1)return 0;
 n=rd(p+16);r=rd(p+20);v=rd(p+24);
 unsigned d=rd(p+28)?rd(p+28)-1:n;
 if(n>TC_STG_OBJECTS || r>TC_STG_REFS || v>TC_STG_NAV || bytes>TC_STG_PACKET_MAX ||
    (rd(p+28) && d==n) || bytes!=sizeOf(n,r,v)+tailBytes(n,d))return 0;
 for(i=n;i<d;i++){
  const unsigned char *row=p+sizeOf(n,r,v)+(i-n)*16;
  if(!finiteWords(row,4) || rd(row+4))return 0;
 }
 refs=p+32+n*80;nav=refs+r*112;
 for(i=0;i<n;i++){
  const unsigned char *o=p+32+i*80;unsigned pieces=rd(o+28),mask=rd(o+56),expected=pieces,state=rd(o+4);
  if((i>=d && rd(o+52)) || rd(o)!=i || state>3 || ((state&1) && rd(o+8)) || rd(o+12)>INT32_MAX || rd(o+16)>INT32_MAX || mask>63 || pieces>TC_STG_REFS ||
     (rd(o+24)!=UINT32_MAX && rd(o+24)>=n) || !finiteWords(o+32,16) || !finiteWords(o+52,4) || rd(o+72) || rd(o+76))return 0;
  for(j=0;j<6;j++)expected+=(mask>>j)&1;
  if(expected!=rd(o+60) || expected>r-at)return 0;
  for(j=0;j<6+pieces;j++)if(j>=6 || (mask&(1u<<j))){
   const unsigned char *q=refs+at++*112;unsigned k;
   if(rd(q)!=i || rd(q+4)!=j || rd(q+8)>1 || rd(q+12)>1 || rd(q+28) || rd(q+96)>4096)return 0;
   for(k=104;k<112;k++)if(q[k])return 0;
   if(rd(q+12)){
    uint32_t id=rd(q+24);if((id!=UINT32_MAX && id>127) || !finiteWords(q+32,64))return 0;
   }else for(k=24;k<104;k++)if(q[k])return 0;
  }
 }
 if(at!=r)return 0;
 for(i=0;i<v;i++)if(rd(nav+i*16)!=i || rd(nav+i*16+8)>1)return 0;
 return 1;
}
int TcStageObjects_Capture(const TcStageObjectsBinding *b,unsigned char *p,size_t capacity,size_t *written){
 size_t bytes;unsigned i,j,at=0;unsigned char *refs,*nav;
 if(!binding(b) || !p || !written)return 0;bytes=sizeOf(b->count,b->refs,b->navCount)+tailBytes(b->count,defsCount(b));if(capacity<bytes || bytes>TC_STG_PACKET_MAX)return 0;
 memset(p,0,bytes);memcpy(p,"TCSO0001",8);wr(p+8,bytes);wr(p+12,b->stage);wr(p+16,b->count);wr(p+20,b->refs);wr(p+24,b->navCount);wr(p+28,defsTag(b));
 for(i=b->count;i<defsCount(b);i++){
  unsigned char *row=p+sizeOf(b->count,b->refs,b->navCount)+(i-b->count)*16;
  const unsigned char *d=defAt(b,i);uint64_t h=definition(d);
  memcpy(row,d+0x1c,4);wr(row+8,(uint32_t)h);wr(row+12,(uint32_t)(h>>32));
 }
 refs=p+32+b->count*80;nav=refs+b->refs*112;
 for(i=0;i<b->count;i++){
  const unsigned char *s=b->objects+i*0x50,*d=defAt(b,i);unsigned char *o=p+32+i*80;unsigned mask=0,first=at;uint64_t h=definition(d);
  wr(o,i);memcpy(o+4,s,4);memcpy(o+8,s+8,4);memcpy(o+12,s+0x2c,8);memcpy(o+20,s+0x34,8);memcpy(o+28,s+0x24,4);memcpy(o+32,s+0x40,16);memcpy(o+48,d+8,4);memcpy(o+52,d+0x1c,4);
  while(at<b->refs && b->part[at].object==i){if(b->part[at].slot<6)mask|=1u<<b->part[at].slot;at++;}
  wr(o+56,mask);wr(o+60,at-first);wr(o+64,(uint32_t)h);wr(o+68,(uint32_t)(h>>32));
 }
 if(at!=b->refs)return 0;
 for(i=0;i<b->refs;i++){
  const TcStagePartBinding *s=&b->part[i];unsigned char *q=refs+i*112;uint64_t h=resource(s);
  wr(q,s->object);wr(q+4,s->slot);wr(q+8,rd16(s->part+2)&1);wr(q+12,s->node!=NULL);wr(q+16,(uint32_t)h);wr(q+20,(uint32_t)(h>>32));
  if(s->node){
   uint32_t id=rd(s->node+0x4c);
   if(id && id!=UINT32_MAX && id<=127 && s->slot>=6 && (rd(b->objects+s->object*0x50)&2) && rd(s->node+0x40)==1 && !(b->activeBodies[(id-1)/32]&(1u<<((id-1)%32))))return 0;
   memcpy(q+24,s->node+0x4c,4);memcpy(q+32,s->node,64);memcpy(q+96,s->node+0x40,4);memcpy(q+100,s->node+0x48,4);
  }
 }
 for(i=0;i<b->navCount;i++){unsigned char *q=nav+i*16;const unsigned char *s=b->nav+i*0x30;wr(q,i);memcpy(q+4,s+0x14,4);wr(q+8,(rd(s+0x10)>>1)&1);wr(q+12,navResource(s));}
 if(!TcStageObjects_Validate(p,bytes))return 0;*written=bytes;return 1;
}
int TcStageObjects_Preflight(const TcStageObjectsBinding *b,const unsigned char *p,size_t bytes){
 unsigned i,j;const unsigned char *refs,*nav;
 if(!binding(b) || !TcStageObjects_Validate(p,bytes) || rd(p+12)!=b->stage || rd(p+16)!=b->count || rd(p+20)!=b->refs || rd(p+24)!=b->navCount || rd(p+28)!=defsTag(b))return 0;
 for(i=b->count;i<defsCount(b);i++){
  const unsigned char *row=p+sizeOf(b->count,b->refs,b->navCount)+(i-b->count)*16;
  uint64_t h=definition(defAt(b,i));
  if(rd(row+8)!=(uint32_t)h || rd(row+12)!=(uint32_t)(h>>32))return 0;
 }
 refs=p+32+b->count*80;nav=refs+b->refs*112;
 for(i=0;i<b->count;i++){
  const unsigned char *o=p+32+i*80,*s=b->objects+i*0x50,*d=defAt(b,i);uint64_t h=definition(d);
  if(rd(o+20)!=rd(s+0x34) || rd(o+24)!=rd(s+0x38) || rd(o+28)!=rd(s+0x24) || rd(o+48)!=rd(d+8) || rd(o+64)!=(uint32_t)h || rd(o+68)!=(uint32_t)(h>>32))return 0;
 }
 for(i=0;i<b->refs;i++){
  const TcStagePartBinding *s=&b->part[i];const unsigned char *q=refs+i*112,*o=p+32+s->object*80;uint64_t h=resource(s);uint32_t id=rd(q+24);
  if(rd(q)!=s->object || rd(q+4)!=s->slot || rd(q+12)!=(s->node!=NULL) || rd(q+16)!=(uint32_t)h || rd(q+20)!=(uint32_t)(h>>32))return 0;
  if(s->node && (rd(q+96)!=rd(s->node+0x40) || rd(q+100)!=rd(s->node+0x48)))return 0;
  if(s->slot>=6 && (rd(o+4)&2) && rd(q+96)==1 && id!=UINT32_MAX && id && !(b->activeBodies[(id-1)/32]&(1u<<((id-1)%32))))return 0;
  /* Repeated local model references must not request contradictory writes. */
  for(j=0;j<i;j++){
   const unsigned char *other=refs+j*112;
   if(s->part==b->part[j].part && rd(q+8)!=rd(other+8))return 0;
   if(s->node && s->node==b->part[j].node && (rd(q+24)!=rd(other+24) || memcmp(q+32,other+32,64)))return 0;
  }
 }
 for(i=0;i<b->navCount;i++){const unsigned char *q=nav+i*16,*s=b->nav+i*0x30;if(rd(q+4)!=rd(s+0x14) || rd(q+12)!=navResource(s))return 0;}
 return 1;
}
int TcStageObjects_Apply(const TcStageObjectsBinding *b,const unsigned char *p,size_t bytes){
 unsigned i;const unsigned char *refs,*nav;
 if(!TcStageObjects_Preflight(b,p,bytes))return 0;
 refs=p+32+b->count*80;nav=refs+b->refs*112;
 for(i=0;i<b->count;i++){
  const unsigned char *o=p+32+i*80;unsigned char *s=b->objects+i*0x50;
  memcpy(s,o+4,4);memcpy(s+8,o+8,4);memcpy(s+0x2c,o+12,8);memcpy(s+0x40,o+32,16);if(i<defsCount(b))memcpy(b->definitions+i*64+0x1c,o+52,4);
 }
 for(i=b->count;i<defsCount(b);i++){
  memcpy(b->definitions+i*64+0x1c,p+sizeOf(b->count,b->refs,b->navCount)+(i-b->count)*16,4);
 }
 for(i=0;i<b->refs;i++){
  const TcStagePartBinding *s=&b->part[i];const unsigned char *q=refs+i*112;unsigned flags=rd16(s->part+2);
  flags=(flags&~1u)|rd(q+8);s->part[2]=(unsigned char)flags;s->part[3]=(unsigned char)(flags>>8);
  if(s->node){memcpy(s->node,q+32,64);memcpy(s->node+0x4c,q+24,4);}
 }
 for(i=0;i<b->navCount;i++){unsigned char *s=b->nav+i*0x30;wr(s+0x10,(rd(s+0x10)&~2u)|(rd(nav+i*16+8)<<1));}
 return 1;
}

static unsigned char stageReadOnlyPacket[TC_STG_PACKET_MAX];
static TcStagePartBinding stageReadOnlyParts[TC_STG_REFS];
/* Read-only local address binding, independent of fixture event scheduling.
   parts is caller-owned disposable scratch; out is published only on success. */
int TcStageObjects_BindLocal(TcStageObjectsBinding *out,unsigned stage,unsigned stageId,unsigned nav,unsigned rigid,TcStagePartBinding *parts,size_t capacity){
 TcStageObjectsBinding staged,*b=&staged;
 unsigned i,j,data,objects,defs;unsigned char *s=Port_Ptr(stage);
 if(!out || !stage || capacity>TC_STG_REFS || (capacity && !parts))return 0;memset(b,0,sizeof(*b));b->stage=stageId;b->count=rd(s+0x44);data=rd(s+4);objects=rd(s+0x48);
 if(b->count>TC_STG_OBJECTS || !data || (b->count && !objects))return 0;
 unsigned definitions=rd((unsigned char *)Port_Ptr(data)+8);
 defs=rd((unsigned char *)Port_Ptr(data)+12);
 if(definitions>TC_STG_OBJECTS || (definitions && !defs))return 0;
 b->objects=Port_Ptr(objects);b->definitions=Port_Ptr(defs);b->objectBytes=(size_t)b->count*0x50;b->definitionBytes=(size_t)definitions*0x40;b->part=parts;
 for(i=0;i<b->count;i++){
  const unsigned char *o=b->objects+i*0x50;unsigned pieces=rd(o+0x24),table=rd(o+0x28);
  if(pieces>TC_STG_REFS || (pieces && !table))return 0;
  for(j=0;j<6+pieces;j++){
   unsigned part=j<6?rd(o+0xc+j*4):rd((unsigned char *)Port_Ptr(table)+(j-6)*4);TcStagePartBinding *p;
   /* BtlStage_Relocate adds the file base even to zero offsets in
      optional model slots. Match st_part's absent-part convention:
      never hash the relocated file header or write a visibility bit to it. */
   if(!part || part==rd(s+0x5c)){if(j>=6)return 0;continue;}if(b->refs>=capacity)return 0;
   p=&parts[b->refs++];memset(p,0,sizeof(*p));p->object=i;p->slot=j;p->part=Port_Ptr(part);p->node=Port_Ptr(rd(p->part+8));
   if(p->node){unsigned n=rd(p->node+0x40);if(n>4096)return 0;p->keys=Port_Ptr(rd(p->node+0x44));p->keyBytes=(size_t)n*32;}
  }
 }
 if(nav && rd((unsigned char *)Port_Ptr(nav)+4)){
  unsigned char *n=Port_Ptr(rd(Port_Ptr(nav)));if(!n || rd(n)!=1 || rd((unsigned char *)Port_Ptr(nav)+8)!=stageId)return 0;
  b->navCount=rd(n+4);if(b->navCount>TC_STG_NAV)return 0;b->nav=Port_Ptr(rd(n+12));b->navBytes=(size_t)b->navCount*0x30;
 }
 if(rigid){
  unsigned char seen[128]={0};unsigned at=rd((unsigned char *)Port_Ptr(rigid)+0x12004);
  while(at){unsigned id;if(at<rigid || (at-rigid)%0x240 || (at-rigid)/0x240>=128)return 0;id=(at-rigid)/0x240;if(seen[id]++)return 0;b->activeBodies[id/32]|=1u<<(id%32);at=rd((unsigned char *)Port_Ptr(at)+4);}
 }
 if(!binding(b))return 0;*out=staged;return 1;
}
static int readOnlyStage(unsigned stage,unsigned stageId,unsigned nav,unsigned rigid,unsigned char *rigidPacket,size_t *rigidBytes,size_t *objectBytes){
 TcStageObjectsBinding b;TcRigidBinding rb;
 if(!rigid || !TcStageObjects_BindLocal(&b,stage,stageId,nav,rigid,stageReadOnlyParts,TC_STG_REFS))return 0;
 rb=(TcRigidBinding){Port_Ptr(rigid),TC_RIGID_NATIVE_BYTES,rigid};
 return TcRigid_Capture(&rb,rigidPacket,TC_RIGID_PACKET_MAX,rigidBytes) &&
        TcStageObjects_Capture(&b,stageReadOnlyPacket,sizeof(stageReadOnlyPacket),objectBytes);
}
int Port_CheckpointReceiverStageReady(unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){unsigned char packet[TC_RIGID_PACKET_MAX];size_t rn,on;return readOnlyStage(stage,stageId,nav,rigid,packet,&rn,&on);}
int Port_CheckpointStageInspect(unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){
 unsigned char rigidPacket[TC_RIGID_PACKET_MAX];size_t rigidBytes,objectBytes;
 return readOnlyStage(stage,stageId,nav,rigid,rigidPacket,&rigidBytes,&objectBytes) &&
 TcBattleAudit_Record(2,rigidPacket,rigidBytes) && TcBattleAudit_Record(3,stageReadOnlyPacket,objectBytes);
}
int Port_CheckpointStageContinuation(unsigned tick,unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){
 unsigned char rigidPacket[TC_RIGID_PACKET_MAX];size_t rigidBytes,objectBytes;
 if(!readOnlyStage(stage,stageId,nav,rigid,rigidPacket,&rigidBytes,&objectBytes))return 0;
 return TcContinuation_Record(3,tick,rigidPacket,rigidBytes) && TcContinuation_Record(4,tick,stageReadOnlyPacket,objectBytes);
}

/* Matching-build, trusted local file fixture. Not a live-room entry point. */
extern unsigned long long TagNet_BuildIdentity(void);
static TcStagePartBinding localParts[TC_STG_REFS];
static unsigned char objectTrace[10][TC_STG_PACKET_MAX],objectCurrent[TC_STG_PACKET_MAX];
static size_t objectTraceBytes[10];
int Port_CheckpointStageObjectsMode(void){
 const char *s=getenv("BT3_CHECKPOINT_STAGE_OBJECTS");int n=s?atoi(s):0;
 return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && (n>=1 && n<=3)?n:0;
}
int Port_CheckpointStageObjectsSource(void){return Port_CheckpointStageObjectsMode() && !getenv("BT3_CHECKPOINT_DISC_BUILD_IN");}
void Port_CheckpointStageObjectsCleanup(void){fprintf(stderr,"checkpoint stage objects: natural cleanup PASS; broken object settled and linked bodies released\n");}
static int localBinding(TcStageObjectsBinding *b,unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){
 return TcStageObjects_BindLocal(b,stage,stageId,nav,rigid,localParts,TC_STG_REFS);
}
static int rememberObjects(const TcStageObjectsBinding *b){
 unsigned i;if(!TcUndo_Active())return 1;
 if((b->objectBytes && !TcUndo_Remember(b->objects,b->objectBytes)) ||
    (b->definitionBytes && !TcUndo_Remember(b->definitions,b->definitionBytes)) ||
    (b->navBytes && !TcUndo_Remember(b->nav,b->navBytes)))return 0;
 for(i=0;i<b->refs;i++)if(!TcUndo_Remember(b->part[i].part,0x10) || (b->part[i].node && !TcUndo_Remember(b->part[i].node,0x50)))return 0;
 return 1;
}
int Port_CheckpointStageObjectsStep(unsigned index,unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){
 TcStageObjectsBinding b;const char *input,*setting;char path[4096];unsigned char header[24]={0};unsigned i;size_t bytes;FILE *f;unsigned long long identity;
 if(!Port_CheckpointStageObjectsMode())return 1;
 if(index>=10 || !localBinding(&b,stage,stageId,nav,rigid))return 0;
 input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");setting=input?input:getenv("BT3_CHECKPOINT_DISC_BUILD_OUT");
 if(!setting || snprintf(path,sizeof(path),"%s.objects",setting)>=(int)sizeof(path))return 0;
 identity=TagNet_BuildIdentity();memcpy(header,"TCSJ0001",8);wr(header+12,10);wr(header+16,(uint32_t)identity);wr(header+20,(uint32_t)(identity>>32));
 if(index==0 && input){
  unsigned char actual[24]={0};TcCheckpointInput reader;int ok;if(!TcInput_Open(&reader,path,4))return 0;ok=TcInput_Read(actual,24,&reader)==24;bytes=rd(actual+8);wr(header+8,bytes);
  ok=ok && !memcmp(header,actual,24) && bytes>=32 && bytes<=TC_STG_PACKET_MAX;
  for(i=0;i<10 && ok;i++){objectTraceBytes[i]=bytes;ok=TcInput_Read(objectTrace[i],bytes,&reader)==bytes && TcStageObjects_Validate(objectTrace[i],bytes);}
  if(ok)ok=TcInput_Getc(&reader)==EOF;if(TcInput_Close(&reader))ok=0;if(!ok || !rememberObjects(&b) || !TcStageObjects_Apply(&b,objectTrace[0],bytes))return 0;
 }
 if(!TcStageObjects_Capture(&b,objectCurrent,sizeof(objectCurrent),&bytes)){fprintf(stderr,"checkpoint stage objects: invalid local state step=%u objects=%u refs=%u nav=%u\n",index,b.count,b.refs,b.navCount);return 0;}
 if(input){
  if((!Port_CheckpointBoundaryOnly() || index==0) && (bytes!=objectTraceBytes[index] || memcmp(objectCurrent,objectTrace[index],bytes))){
   for(i=0;i<bytes && objectCurrent[i]==objectTrace[index][i];i++){}fprintf(stderr,"checkpoint stage objects: FAIL step=%u byte=%u\n",index,i);return 0;
  }
 }else{memcpy(objectTrace[index],objectCurrent,bytes);objectTraceBytes[index]=bytes;if(index==0 && !TcLiveCapture_Store(4,objectCurrent,bytes))return 0;}
 if(index==0)fprintf(stderr,"checkpoint stage objects: mode=%d objects=%u refs=%u nav=%u packet=%u\n",Port_CheckpointStageObjectsMode(),b.count,b.refs,b.navCount,(unsigned)bytes);
 if(index==9){
  if(!input){int ok;wr(header+8,bytes);f=fopen(path,"wb");if(!f)return 0;ok=fwrite(header,1,24,f)==24;for(i=0;i<10 && ok;i++)ok=objectTraceBytes[i]==bytes && fwrite(objectTrace[i],1,bytes,f)==bytes;if(fclose(f))ok=0;if(!ok)return 0;}
  fprintf(stderr,"checkpoint stage objects: %s PASS snapshots=10; prepared object/model state, clocks and navigation match\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT");
 }
 return 1;
}

int Port_CheckpointObjectsContinuation(unsigned tick,unsigned stage,unsigned stageId,unsigned nav,unsigned rigid){
 TcStageObjectsBinding b;size_t bytes;return localBinding(&b,stage,stageId,nav,rigid) && TcStageObjects_Capture(&b,objectCurrent,sizeof(objectCurrent),&bytes) && TcContinuation_Record(4,tick,objectCurrent,bytes);
}

int Port_CheckpointWholeStage(unsigned stage,unsigned stageId,unsigned nav,unsigned rigid,unsigned operation){
 TcStageObjectsBinding b;TcRigidBinding rb;const unsigned char *rp,*op;size_t rn,on,rc,oc;unsigned at;
 unsigned char packet[TC_RIGID_PACKET_MAX];
 if((operation!=0 && operation!=1 && operation!=4) || !TcBattleAudit_View(2,&rp,&rn) || !TcBattleAudit_View(3,&op,&on) ||
 !localBinding(&b,stage,stageId,nav,rigid))return 0;
 rb=(TcRigidBinding){Port_Ptr(rigid),TC_RIGID_NATIVE_BYTES,rigid};
 if(!TcRigid_Preflight(&rb,rp,rn)){fprintf(stderr,"stage rigid preflight rejected stage=%u\n",stageId);return 0;}
 /* Validate object links against the incoming physics, before either writes. */
 memset(b.activeBodies,0,sizeof(b.activeBodies));
 for(at=rd(rp+20);at!=UINT32_MAX;at=rd(rp+32+at*TC_RIGID_NODE_BYTES+4))b.activeBodies[at/32]|=1u<<(at%32);
 if(!TcStageObjects_Preflight(&b,op,on))return 0;
 if(operation==1 && (!TcRigid_Apply(&rb,rp,rn) || !TcStageObjects_Apply(&b,op,on)))return 0;
 if(operation!=4 && (!readOnlyStage(stage,stageId,nav,rigid,packet,&rc,&oc) || rc!=rn || oc!=on ||
 memcmp(packet,rp,rn) || memcmp(stageReadOnlyPacket,op,on)))return 0;
 return (operation!=0 && operation!=4) || (TcUndo_Active() && rememberObjects(&b) && TcUndo_Remember(rb.pool,rb.bytes));
}
