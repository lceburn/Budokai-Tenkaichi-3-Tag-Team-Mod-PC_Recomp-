#include "../../include/tag_checkpoint_battle_audit.h"
#include "../../include/tag_checkpoint_roster.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_undo.h"
#include "../net_diag.h"
#include "../../include/tag_checkpoint_rng.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern void *PortGame_AnimationBuffer(void *),*PortGame_FindAnimationBuffer(void *);
extern unsigned long long TagNet_BuildIdentity(void);
extern unsigned Port_CheckpointSourceTick(void);extern int PortGame_AnimationCapacity(void);
static unsigned char expectedLateRng[TC_RNG_BYTES],exportLateRng[TC_RNG_BYTES];static int lateRngReady;
static TcRosterActorBinding actors[TC_ROSTER_MAX];
static unsigned char trace[10][TC_ROSTER_PACKET_MAX],current[TC_ROSTER_PACKET_MAX];static size_t traceBytes[10];
static unsigned rd(const unsigned char *p){return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);}
static void wr(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
int Port_CheckpointRosterEnabled(void){return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_ROSTER");}
int Port_CheckpointReceiverResourcesEnabled(void){return getenv("BT3_CHECKPOINT_SELF_PREPARE_TEST") && getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN") && Port_CheckpointRosterEnabled();}
int Port_CheckpointRosterSourceAttack(void){if(Port_CheckpointReceiverResourcesEnabled())return 0;return getenv("BT3_CHECKPOINT_SOURCE_ATTACK")!=NULL;}
int Port_CheckpointRosterSourceAction(void){const char *s=getenv("BT3_CHECKPOINT_SOURCE_ATTACK");return s && atoi(s)==175?175:112;}
int Port_CheckpointCompanionAttack(void){return Port_CheckpointRosterEnabled() && getenv("BT3_CHECKPOINT_COMPANION_ATTACK")!=NULL;}
int Port_CheckpointCompanionAction(void){const char *s=getenv("BT3_CHECKPOINT_COMPANION_ATTACK");int n=s?atoi(s):0;return n==75 || n==85?n:112;}
int Port_CheckpointRosterAttackHistory(void){return getenv("BT3_CHECKPOINT_ATTACK_HISTORY")!=NULL;}
int Port_CheckpointRosterTrace(void){const char *path=getenv("BT3_CHECKPOINT_DISC_RNG_TRACE");return !getenv("BT3_CHECKPOINT_RNG_LATE_TRACE") || atoi(getenv("BT3_CHECKPOINT_RNG_LATE_TRACE"))!=1 || !path || ND_CheckpointDump(path);}
int Port_CheckpointRosterFinalRng(unsigned address){
 TcRng state;const unsigned char *p;if(!Port_CheckpointRosterEnabled())return 1;p=Port_Ptr(address);
 if(!address || !TcRng_Decode(p,TC_RNG_BYTES,&state))return 0;
 if(getenv("BT3_CHECKPOINT_RNG_LATE_TRACE") && atoi(getenv("BT3_CHECKPOINT_RNG_LATE_TRACE"))==2){const char *path=getenv("BT3_CHECKPOINT_DISC_RNG_TRACE");if(path && !ND_CheckpointDump(path))return 0;}
 if(Port_CheckpointBoundaryOnly()){fprintf(stderr,"checkpoint late RNG: OBSERVED tick=120; no incoming future expectation\n");return 1;}
 if(getenv("BT3_CHECKPOINT_DISC_BUILD_IN")){
  if(!lateRngReady || memcmp(p,expectedLateRng,TC_RNG_BYTES)){TcRng wanted={0};const char *base=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");char name[4096];FILE *f;TcRng_Decode(expectedLateRng,TC_RNG_BYTES,&wanted);
   fprintf(stderr,"checkpoint late RNG: FAIL tick=120 mtIndex=%u/%u libc=%016llx/%016llx scene=%u/%u vu=%08x/%08x\n",state.index,wanted.index,(unsigned long long)state.libc,(unsigned long long)wanted.libc,state.scene,wanted.scene,state.vu0,wanted.vu0);
   if(base && snprintf(name,sizeof(name),"%s.late-rng-mismatch",base)<(int)sizeof(name)){f=fopen(name,"wb");if(f){fwrite(p,1,TC_RNG_BYTES,f);fclose(f);}}
   return 0;}
  fprintf(stderr,"checkpoint late RNG: IMPORT PASS tick=120\n");
 }else{memcpy(exportLateRng,p,TC_RNG_BYTES);lateRngReady=1;}
 return 1;
}
int Port_CheckpointRosterImporting(void){return Port_CheckpointRosterEnabled() && (getenv("BT3_CHECKPOINT_DISC_BUILD_IN") || getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN"));}
static int prepareLayers(unsigned object){
 unsigned char *o=Port_Ptr(object);unsigned w,j;if(!o || !(w=rd(o+0x1660)) || w>UINT32_MAX-0x18000)return 0;
 for(j=0;j<2;j++)if(!PortGame_AnimationBuffer(Port_Ptr(w+j*0xc000)))return 0;
 return 1;
}
/* Receiver-local allocation before any native restore transaction. Source
   diagnostic actions and their fixed-tick layer warmup are not prerequisites. */
static unsigned scriptedResourceCalls;
int Port_CheckpointRosterPrepareLayers(unsigned object){
 if(Port_CheckpointReceiverResourcesEnabled()){scriptedResourceCalls++;return 0;}
 return prepareLayers(object);
}
int Port_CheckpointReceiverResources(unsigned count,unsigned descriptors){
 unsigned i,j,before=0,after=0;if(!Port_CheckpointReceiverResourcesEnabled())return 1;
 if(!count || count>15 || !descriptors || scriptedResourceCalls)return 0;
 for(i=0;i<count;i++){
  const unsigned char *d=(unsigned char *)Port_Ptr(descriptors)+i*32;unsigned object=rd(d+24),work;
  if(rd(d)!=i || rd(d+28) || !object || !(work=rd((unsigned char *)Port_Ptr(object)+0x1660)) || work>UINT32_MAX-0x18000)return 0;
  for(j=0;j<2;j++)if(PortGame_FindAnimationBuffer(Port_Ptr(work+j*0xc000)))before++;
 }
 for(i=0;i<count;i++)if(!prepareLayers(rd((unsigned char *)Port_Ptr(descriptors)+i*32+24)))return 0;
 for(i=0;i<count;i++){
  unsigned object=rd((unsigned char *)Port_Ptr(descriptors)+i*32+24),work=rd((unsigned char *)Port_Ptr(object)+0x1660);
  for(j=0;j<2;j++)if(PortGame_FindAnimationBuffer(Port_Ptr(work+j*0xc000)))after++;
 }
 fprintf(stderr,"checkpoint receiver resources: READY actors=%u before=%u after=%u added=%u scripted_calls=%u; descriptor-driven preparation, no source action prerequisite\n",count,before,after,after-before,scriptedResourceCalls);
 return after==2*count && after>=before;
}
void Port_CheckpointReceiverResourcesReport(unsigned ok,unsigned count){if(Port_CheckpointReceiverResourcesEnabled())fprintf(stderr,"checkpoint receiver resources RNG: %s actors=%u; prepared before native transaction, simulation RNG unchanged\n",ok?"PASS":"FAIL",count);}
static int bind(TcRosterBinding *b,unsigned count,unsigned descriptors,unsigned contacts){
 unsigned i,j;if(!count || count>15 || !descriptors || !contacts)return 0;memset(b,0,sizeof(*b));b->count=count;b->actor=actors;b->contacts=(TcContactsBinding){15,Port_Ptr(contacts),60};
 for(i=0;i<count;i++){
  const unsigned char *d=(unsigned char *)Port_Ptr(descriptors)+i*32;TcRosterActorBinding *a=&actors[i];unsigned nodes,at,last=0;unsigned char *byId[TC_POSE_NODES]={0};
  memset(a,0,sizeof(*a));if(rd(d)!=i || rd(d+28))return 0;
  a->core=(TcFighterBinding){i,rd(d+4),rd(d+8),rd(d+12),Port_Ptr(rd(d+16)),Port_Ptr(rd(d+20)),TC_FIGHTER_NATIVE_BYTES,TC_FIGHTER_GAUGE_BYTES};
  a->animation.actor=a->pose.actor=i;a->animation.chara=a->pose.chara=a->core.chara;a->animation.costume=a->pose.costume=a->core.costume;
  a->objectAddress=rd(d+24);a->animation.object=Port_Ptr(a->objectAddress);a->animation.objectBytes=TC_ANIM_OBJECT_BYTES;if(!a->animation.object || !a->core.fighter || !a->core.gauge)return 0;
  {unsigned work=rd(a->animation.object+0x1660);if(!work || work>UINT32_MAX-0x1a0b8)return 0;a->ground=(TcGroundBinding){(unsigned char *)Port_Ptr(work)+0x18020,TC_GROUND_NATIVE_BYTES};a->volumes.object=a->animation.object;a->volumes.objectBytes=TC_ANIM_OBJECT_BYTES;a->volumes.work=(unsigned char *)Port_Ptr(work)+0x18080;a->volumes.workBytes=TC_VOL_WORK_BYTES;}
  {unsigned part=rd(a->animation.object+0xf50);if(part){
   for(j=0;j<TC_VOL_PARTS;j++){
    unsigned char *p;unsigned id,flags;if(part>UINT32_MAX-TC_VOL_PART_BYTES)return 0;p=Port_Ptr(part);id=rd(p+4);flags=rd(p);
    if(id>=TC_POSE_NODES || !rd(p+8) || rd(p+12)!=rd(a->animation.object+0xd6c+id*4))return 0;
    a->volumes.part[a->volumes.count++]=(TcVolumeLocalPart){id,flags,p,TC_VOL_PART_BYTES};if(flags&1)break;part+=TC_VOL_PART_BYTES;
   }
   if(!a->volumes.count || !(a->volumes.part[a->volumes.count-1].flags&1))return 0;
  }}
  {unsigned face=rd(a->animation.object+0x1664);a->blink=(TcBlinkBinding){a->animation.object,face?Port_Ptr(face):NULL,TC_ANIM_OBJECT_BYTES,TC_BLINK_FACE_BYTES};}
  for(j=0;j<2;j++){
   unsigned id;a->animation.address[j]=rd(a->animation.object+0xb40+j*0x98);id=rd(a->animation.object+0xb48+j*0x98)&65535;
   if(a->animation.address[j]){if(id>=0x19e)return 0;a->animation.motion[j]=Port_Ptr(a->animation.address[j]);}
   else {void *prepared=PortGame_FindAnimationBuffer(Port_Ptr(rd(a->animation.object+0x1660)+j*0xc000));if(prepared){a->animation.motion[j]=prepared;a->animation.address[j]=Port_Addr(prepared);}}
   if(a->animation.motion[j])a->animation.motionBytes[j]=PortGame_AnimationCapacity();
  }
  nodes=rd(a->animation.object+0xd68);at=rd(a->animation.object+0xd60);if(!nodes || nodes>TC_POSE_NODES)return 0;
  for(j=0;j<nodes;j++){
   unsigned char *node;unsigned id;if(!at)return 0;node=Port_Ptr(at);id=rd(node+8);
   if(id>=TC_POSE_NODES || byId[id] || rd(a->animation.object+0xd6c+id*4)!=at)return 0;
   byId[id]=node;last=at;at=rd(node);
  }
  if(at || last!=rd(a->animation.object+0xd64))return 0;
  for(j=0;j<TC_POSE_NODES;j++)if(byId[j])a->pose.node[a->pose.count++]=(TcPoseLocalNode){j,byId[j],TC_POSE_NATIVE_BYTES};
 }
 return 1;
}
void Port_CheckpointHistoryAudit(unsigned tick,unsigned phase,unsigned count,unsigned address){
 unsigned i;const unsigned *rows=Port_Ptr(address);if(!getenv("BT3_CHECKPOINT_HISTORY_FRAMES") || !address || count>15 || (tick!=30 && tick!=31))return;
 for(i=0;i<count;i++)fprintf(stderr,"checkpoint history audit: role=%s tick=%u phase=%u actor=%u target=%u memberA0=%u flag3=%u flagB1=%u\n",Port_CheckpointRosterImporting()?"import":"export",tick,phase,rows[i*5],rows[i*5+1],rows[i*5+2],rows[i*5+3],rows[i*5+4]);
}
int Port_CheckpointReceiverRosterReady(unsigned count,unsigned descriptors,unsigned contacts){TcRosterBinding b;size_t bytes;return bind(&b,count,descriptors,contacts) && TcRoster_Capture(&b,current,sizeof(current),&bytes) && TcRoster_Preflight(&b,current,bytes);}
int Port_CheckpointRosterInspect(unsigned count,unsigned descriptors,unsigned contacts){
 TcRosterBinding b;size_t bytes;
 return bind(&b,count,descriptors,contacts) && TcRoster_Capture(&b,current,sizeof(current),&bytes)
     && TcRoster_Preflight(&b,current,bytes) && TcBattleAudit_Record(4,current,bytes);
}
int Port_CheckpointRosterContinuation(unsigned tick,unsigned count,unsigned descriptors,unsigned contacts){
 TcRosterBinding b;size_t bytes;if(!bind(&b,count,descriptors,contacts) || !TcRoster_Capture(&b,current,sizeof(current),&bytes)){fprintf(stderr,"checkpoint continuation: roster capture rejected tick=%u\n",tick);return 0;}
 return TcContinuation_Record(1,tick,current,bytes);
}
int Port_CheckpointRosterStep(unsigned index,unsigned count,unsigned descriptors,unsigned contacts){
 TcRosterBinding b;const char *input,*setting;char path[4096];unsigned char h[112]={0};unsigned i;size_t bytes,at;unsigned long long identity;FILE *f;
 if(!Port_CheckpointRosterEnabled())return 1;
 if(index>=10 || !bind(&b,count,descriptors,contacts))return 0;
 input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");setting=input?input:getenv("BT3_CHECKPOINT_DISC_BUILD_OUT");if(!setting || snprintf(path,sizeof(path),"%s.roster",setting)>=(int)sizeof(path))return 0;
 identity=TagNet_BuildIdentity();
 if(index==0 && input){
  TcCheckpointInput r;int ok;if(!TcInput_Open(&r,path,5))return 0;
  ok=TcInput_Read(h,sizeof(h),&r)==sizeof(h) && !memcmp(h,"TCRF0002",8) && rd(h+12)==10 && rd(h+16)==(unsigned)identity && rd(h+20)==(unsigned)(identity>>32) && rd(h+24)==112 && !rd(h+28);at=112;
  for(i=0;i<10 && ok;i++){
   bytes=rd(h+32+i*8+4);ok=rd(h+32+i*8)==at && bytes<=TC_ROSTER_PACKET_MAX && TcInput_Read(trace[i],bytes,&r)==bytes && TcRoster_Validate(trace[i],bytes);traceBytes[i]=bytes;at+=bytes;
  }
  if(ok){TcRng state;ok=TcInput_Read(expectedLateRng,TC_RNG_BYTES,&r)==TC_RNG_BYTES && TcRng_Decode(expectedLateRng,TC_RNG_BYTES,&state);lateRngReady=ok;at+=TC_RNG_BYTES;}
  ok=ok && at==rd(h+8) && TcInput_Getc(&r)==EOF;if(TcInput_Close(&r))ok=0;
  if(ok && Port_CheckpointRosterSourceAttack() && Port_CheckpointSourceTick()==30){
   unsigned actual=rd((unsigned char *)b.actor[0].core.fighter+0x948),expected=rd(trace[0]+64+32+115*4);
   unsigned attackId=rd(trace[0]+64+TC_FIGHTER_CORE_BYTES+44),motion=rd(trace[0]+64+TC_FIGHTER_CORE_BYTES+52)&65535,frame=rd(trace[0]+64+32+122*4);
   fprintf(stderr,"checkpoint source attack: source action=%u recipient action=%u prepared=%u motion=%u actionFrame=%u\n",expected,actual,attackId,motion,frame);
   if(expected!=(unsigned)Port_CheckpointRosterSourceAction() || actual!=0xb || (expected==0x70 && attackId!=0x70) || motion>=0x19e || !frame)return 0;
  }
  if(ok && Port_CheckpointCompanionAttack() && Port_CheckpointSourceTick()==30){
   size_t offset=32;unsigned j,expected,actual;if(count<3)return 0;for(j=0;j<2;j++)offset+=rd(trace[0]+offset+24);
   if(offset+32+TC_FIGHTER_CORE_BYTES>traceBytes[0])return 0;
   expected=rd(trace[0]+offset+32+32+115*4);actual=rd((unsigned char *)b.actor[2].core.fighter+0x948);
   fprintf(stderr,"checkpoint companion attack: actor=2 source action=%u recipient action=%u\n",expected,actual);
   if(expected!=(unsigned)Port_CheckpointCompanionAction() || actual!=11)return 0;
  }
  if(ok && Port_CheckpointRosterAttackHistory()){
   unsigned actual=rd((unsigned char *)b.actor[0].core.fighter+0x948),expected=rd(trace[0]+64+32+115*4);
   fprintf(stderr,"checkpoint attack history: source action=%u recipient action=%u before restore\n",expected,actual);
   {const unsigned char *f=b.actor[0].core.fighter;unsigned attackId=rd(f+0xd90),motion=rd(f+0xcfc)&65535;
    fprintf(stderr,"checkpoint attack history: prepared attack=%u motion=%u actionFrame=%u\n",attackId,motion,rd(f+0x964));
    if(actual==expected || actual!=0x70 || attackId!=0x70 || motion>=0x19e || !rd(f+0x964))return 0;
   }
  }
  if(ok){
   TcGround prior,wanted;unsigned changed=0;size_t groundAt=64+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES;
   if(!TcGround_Capture(&b.actor[0].ground,&prior) || !TcGround_Decode(trace[0]+groundAt,TC_GROUND_BYTES,&wanted))return 0;
   for(i=0;i<TC_GROUND_WORDS;i++)if(prior.word[i]!=wanted.word[i])changed++;
   fprintf(stderr,"checkpoint ground: recipient history differs in %u numeric words before restore\n",changed);
   if(!changed && Port_CheckpointSourceTick()==30)return 0; /* Original fixture requires a different history; later valid states may match idle. */
  }
  if(ok){
   TcVolumes wanted;size_t volumeAt=64+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+TC_GROUND_BYTES;
   if(!TcVolumes_Decode(trace[0]+volumeAt,rd(trace[0]+32+28),&wanted) || (!Port_CheckpointRosterSourceAttack() && wanted.spheres!=1))return 0;
   fprintf(stderr,"checkpoint volumes: importing active attack geometry; body parts=%u source spheres=%u recipient spheres=%u\n",wanted.count,wanted.spheres,rd(b.actor[0].volumes.work+0x2030));
  }
  if(ok && TcUndo_Active()){
   if(!TcUndo_Remember(b.contacts.rows,b.contacts.count*4))return 0;
   for(i=0;i<b.count;i++){
    TcRosterActorBinding *a=&b.actor[i];unsigned j;
    if(!TcUndo_Remember(a->core.fighter,a->core.fighterBytes) || !TcUndo_Remember(a->core.gauge,a->core.gaugeBytes) || !TcUndo_Remember(a->animation.object,a->animation.objectBytes) || !TcUndo_Remember(a->ground.tail,a->ground.bytes) || !TcUndo_Remember(a->volumes.work,a->volumes.workBytes))return 0;
    if(a->blink.face && !TcUndo_Remember(a->blink.face,a->blink.faceBytes))return 0;
    for(j=0;j<2;j++)if(a->animation.motion[j] && !TcUndo_Remember(a->animation.motion[j],a->animation.motionBytes[j]))return 0;
    for(j=0;j<a->pose.count;j++)if(!TcUndo_Remember(a->pose.node[j].data,a->pose.node[j].bytes))return 0;
    for(j=0;j<a->volumes.count;j++)if(!TcUndo_Remember(a->volumes.part[j].data,a->volumes.part[j].bytes))return 0;
   }
  }
  if(!ok || !TcRoster_Apply(&b,trace[0],traceBytes[0])){fprintf(stderr,"checkpoint roster: initial decode/binding preflight rejected\n");return 0;}
 }
 if(!TcRoster_Capture(&b,current,sizeof(current),&bytes)){fprintf(stderr,"checkpoint roster: capture rejected step=%u\n",index);return 0;}
 if(index<2){
  const unsigned char *o=b.actor[0].animation.object;float x,z,ox,oz,cx=0,cz=0,px=0,pz=0;unsigned ca=rd(o+0xfa0),pa=rd(o+0xfa4);
  memcpy(&x,(unsigned char *)b.actor[0].core.fighter+0x10,4);memcpy(&z,(unsigned char *)b.actor[0].core.fighter+0x18,4);memcpy(&ox,o+0x950,4);memcpy(&oz,o+0x958,4);
  if(ca){memcpy(&cx,Port_Ptr(ca),4);memcpy(&cz,(unsigned char *)Port_Ptr(ca)+8,4);}if(pa){memcpy(&px,Port_Ptr(pa),4);memcpy(&pz,(unsigned char *)Port_Ptr(pa)+8,4);}
  fprintf(stderr,"checkpoint roster audit: %s step=%u pose=%.9g,%.9g object=%.9g,%.9g cur=%.9g,%.9g prev=%.9g,%.9g index=%u reset=%u\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT",index,x,z,ox,oz,cx,cz,px,pz,rd(o+0xfa8),rd(o+0x100c));
 }
 if(input){if((!Port_CheckpointBoundaryOnly() || index==0) && (bytes!=traceBytes[index] || memcmp(current,trace[index],bytes))){for(i=0;i<bytes && current[i]==trace[index][i];i++){}fprintf(stderr,"checkpoint roster: FAIL step=%u byte=%u\n",index,i);
  if(snprintf(path,sizeof(path),"%s.roster-mismatch",input)<(int)sizeof(path)){f=fopen(path,"wb");if(f){fwrite(current,1,bytes,f);fclose(f);}}
  return 0;}}
 else{memcpy(trace[index],current,bytes);traceBytes[index]=bytes;if(index==0 && !TcLiveCapture_Store(5,current,bytes))return 0;}
 if(index==9){
  if(!input){int ok;memset(h,0,sizeof(h));memcpy(h,"TCRF0002",8);wr(h+12,10);wr(h+16,identity);wr(h+20,identity>>32);wr(h+24,112);at=112;
   for(i=0;i<10;i++){wr(h+32+i*8,at);wr(h+32+i*8+4,traceBytes[i]);at+=traceBytes[i];}wr(h+8,at+TC_RNG_BYTES);if(!lateRngReady)return 0;
   f=fopen(path,"wb");if(!f)return 0;ok=fwrite(h,1,sizeof(h),f)==sizeof(h);for(i=0;i<10 && ok;i++)ok=fwrite(trace[i],1,traceBytes[i],f)==traceBytes[i];if(ok)ok=fwrite(exportLateRng,1,TC_RNG_BYTES,f)==TC_RNG_BYTES;if(fclose(f))ok=0;if(!ok)return 0;
  }
  fprintf(stderr,"checkpoint roster: %s PASS snapshots=10 finalTick=120 actors=%u; combined core/action/flags/body/chains/ground/volumes/cut/blink/look/animation/poses/contacts\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT",count);
 }
 return 1;
}

/* Restricted local whole-plan round-trip. Prepare is read-only except undo
   registration; operation 2 deliberately changes health before real apply. */
int Port_CheckpointWholeRoster(unsigned count,unsigned descriptors,unsigned contacts,unsigned operation){
 TcRosterBinding b;const unsigned char *p;size_t n,bytes;unsigned i,j;
 if(operation>4 || !TcBattleAudit_View(4,&p,&n) || !bind(&b,count,descriptors,contacts) || !TcRoster_Preflight(&b,p,n))return 0;
 if(operation==2){unsigned health=rd(b.actor[0].core.gauge);wr(b.actor[0].core.gauge,health?health-1:1);return 1;}
 if(operation==1 && !TcRoster_Apply(&b,p,n))return 0;
 if(operation!=4 && (!TcRoster_Capture(&b,current,sizeof(current),&bytes) || bytes!=n || memcmp(current,p,n)))return 0;
 if(operation!=0 && operation!=4)return 1;
 if(!TcUndo_Active() || !TcUndo_Remember(b.contacts.rows,b.contacts.count*4))return 0;
 for(i=0;i<b.count;i++){
  TcRosterActorBinding *a=&b.actor[i];
  if(!TcUndo_Remember(a->core.fighter,a->core.fighterBytes) || !TcUndo_Remember(a->core.gauge,a->core.gaugeBytes) ||
   !TcUndo_Remember(a->animation.object,a->animation.objectBytes) || !TcUndo_Remember(a->ground.tail,a->ground.bytes) ||
   !TcUndo_Remember(a->volumes.work,a->volumes.workBytes))return 0;
  if(a->blink.face && !TcUndo_Remember(a->blink.face,a->blink.faceBytes))return 0;
  for(j=0;j<2;j++)if(a->animation.motion[j] && !TcUndo_Remember(a->animation.motion[j],a->animation.motionBytes[j]))return 0;
  for(j=0;j<a->pose.count;j++)if(!TcUndo_Remember(a->pose.node[j].data,a->pose.node[j].bytes))return 0;
  for(j=0;j<a->volumes.count;j++)if(!TcUndo_Remember(a->volumes.part[j].data,a->volumes.part[j].bytes))return 0;
 }
 return 1;
}

int Port_CheckpointCaptureBlockerTick(unsigned tick){return Port_CheckpointRosterEnabled() && getenv("BT3_CHECKPOINT_CAPTURE_BLOCKER_TEST") && tick==342;}
void Port_CheckpointCaptureBlockerReport(unsigned tick,unsigned ok){fprintf(stderr,"checkpoint capture blocker: %s tick=%u; real native flash task, transparent presentation, normal expiry, no forced eligibility result\n",ok?"PASS":"FAIL",tick);}
