#include "../../include/tag_checkpoint_roster.h"
#include <string.h>
typedef struct Actor {TcFighterCore core;TcAction action;TcFlags flags;TcAnimation animation;TcPose pose;TcBody body;TcGround ground;TcVolumes volumes;TcCut cut;TcBlink blink;TcLook look;} Actor;
typedef struct Span {uintptr_t first,last;} Span;
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static size_t actorSize(const unsigned char *p){return 32+TC_LOOK_BYTES+TC_BLINK_BYTES+TC_CUT_BYTES+TC_GROUND_BYTES+TC_BODY_BYTES+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+(size_t)rd(p+16)+rd(p+20)+rd(p+28);}
static int actorDecode(const unsigned char *p,size_t available,unsigned actor,Actor *s){
 size_t at=32,total;if(available<32 || rd(p)!=actor )return 0;
 total=actorSize(p);if(total>available || total!=rd(p+24) || rd(p+16)>TC_ANIM_PACKET_MAX || rd(p+20)>TC_POSE_PACKET_MAX || rd(p+28)>TC_VOL_PACKET_MAX)return 0;
 if(!TcFighter_DecodeCore(p+at,TC_FIGHTER_CORE_BYTES,&s->core))return 0;at+=TC_FIGHTER_CORE_BYTES;
 if(!TcAction_Decode(p+at,TC_ACTION_PACKET_BYTES,&s->action))return 0;at+=TC_ACTION_PACKET_BYTES;
 if(!TcFlags_Decode(p+at,TC_FLAGS_PACKET_BYTES,&s->flags))return 0;at+=TC_FLAGS_PACKET_BYTES;
 if(!TcBody_Decode(p+at,TC_BODY_BYTES,&s->body))return 0;at+=TC_BODY_BYTES;
 if(!TcGround_Decode(p+at,TC_GROUND_BYTES,&s->ground))return 0;at+=TC_GROUND_BYTES;
 if(!TcVolumes_Decode(p+at,rd(p+28),&s->volumes))return 0;at+=rd(p+28);
 if(!TcCut_Decode(p+at,TC_CUT_BYTES,&s->cut))return 0;at+=TC_CUT_BYTES;
 if(!TcBlink_Decode(p+at,TC_BLINK_BYTES,&s->blink))return 0;at+=TC_BLINK_BYTES;
 if(!TcLook_Decode(p+at,TC_LOOK_BYTES,&s->look))return 0;at+=TC_LOOK_BYTES;
 if(!TcAnimation_Decode(p+at,rd(p+16),&s->animation))return 0;at+=rd(p+16);
 if(!TcPose_Decode(p+at,rd(p+20),&s->pose))return 0;
 {unsigned l;for(l=0;l<2;l++)if(s->animation.layer[l].present && (s->animation.layer[l].numeric[1]&65535)>=0x19e)return 0;}
 return s->core.actor==actor && s->core.chara==rd(p+4) && s->core.costume==rd(p+8) && s->core.member==rd(p+12) &&
  s->action.actor==actor && s->action.chara==s->core.chara && s->action.costume==s->core.costume && s->action.member==s->core.member && s->action.current==s->core.word[115] &&
  s->flags.actor==actor && s->flags.chara==s->core.chara && s->flags.costume==s->core.costume && s->flags.member==s->core.member &&
  s->animation.actor==actor && s->animation.chara==s->core.chara && s->animation.costume==s->core.costume &&
  s->pose.actor==actor && s->pose.chara==s->core.chara && s->pose.costume==s->core.costume;
}
int TcRoster_Validate(const unsigned char *p,size_t bytes){
 Actor s;TcContacts c;unsigned i,count;size_t at=32,end;
 if(!p || bytes<32 || bytes>TC_ROSTER_PACKET_MAX || memcmp(p,"TCROST08",8) || rd(p+8)!=bytes || rd(p+24)!=8 || rd(p+28))return 0;
 count=rd(p+12);end=rd(p+16);if(!count || count>TC_ROSTER_MAX || end<32 || end>bytes || rd(p+20)!=bytes-end)return 0;
 for(i=0;i<count;i++){if(at>end || !actorDecode(p+at,end-at,i,&s))return 0;at+=actorSize(p+at);}
 return at==end && TcContacts_Decode(p+end,bytes-end,&c);
}
static int identities(const TcRosterActorBinding *b,unsigned i){return b->blink.object==b->animation.object && b->volumes.object==b->animation.object && b->core.actor==i && b->animation.actor==i && b->pose.actor==i && b->animation.chara==b->core.chara && b->pose.chara==b->core.chara && b->animation.costume==b->core.costume && b->pose.costume==b->core.costume;}
static TcBodyBinding bodyBinding(const TcRosterActorBinding *b){TcBodyBinding r={b->animation.object,b->animation.objectBytes,b->objectAddress};return r;}
static TcActionBinding actionBinding(const TcFighterBinding *b){TcActionBinding a={b->actor,b->chara,b->costume,b->member,b->fighter,b->fighterBytes};return a;}
static TcFlagsBinding flagsBinding(const TcFighterBinding *b){TcFlagsBinding f={b->actor,b->chara,b->costume,b->member,b->fighter,b->fighterBytes};return f;}
int TcRoster_Capture(const TcRosterBinding *b,unsigned char *p,size_t capacity,size_t *written){
 Actor s;TcContacts c;unsigned i;size_t at=32,n;
 if(!b || !b->actor || !b->count || b->count>TC_ROSTER_MAX || !p || !written || capacity<32)return 0;
 memset(p,0,32);memcpy(p,"TCROST08",8);wr(p+12,b->count);wr(p+24,8);
 for(i=0;i<b->count;i++){
  const TcRosterActorBinding *a=&b->actor[i];TcActionBinding ab=actionBinding(&a->core);TcFlagsBinding fb=flagsBinding(&a->core);size_t start=at;
  if(!identities(a,i) || !TcFighter_CaptureCore(&a->core,&s.core) || !TcAction_Capture(&ab,&s.action) || !TcFlags_Capture(&fb,&s.flags) || !TcAnimation_Capture(&a->animation,&s.animation) || !TcPose_Capture(&a->pose,&s.pose) || !TcBody_Capture(&(TcBodyBinding){a->animation.object,a->animation.objectBytes,a->objectAddress},&s.body) || !TcGround_Capture(&a->ground,&s.ground) || !TcVolumes_Capture(&a->volumes,&s.volumes) || !TcCut_Capture(&(TcCutBinding){a->core.fighter,a->core.fighterBytes},&s.cut) || !TcBlink_Capture(&a->blink,&s.blink) || !TcLook_Capture(&(TcLookBinding){a->core.fighter,a->animation.object,a->core.fighterBytes,a->animation.objectBytes},&s.look))return 0;
  if(capacity-at<32+TC_LOOK_BYTES+TC_BLINK_BYTES+TC_CUT_BYTES+TC_GROUND_BYTES+TC_BODY_BYTES+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES)return 0;
  memset(p+at,0,32);wr(p+at,i);wr(p+at+4,a->core.chara);wr(p+at+8,a->core.costume);wr(p+at+12,a->core.member);at+=32;
  if(!TcFighter_EncodeCore(&s.core,p+at,TC_FIGHTER_CORE_BYTES))return 0;at+=TC_FIGHTER_CORE_BYTES;
  if(!TcAction_Encode(&s.action,p+at,TC_ACTION_PACKET_BYTES))return 0;at+=TC_ACTION_PACKET_BYTES;
  if(!TcFlags_Encode(&s.flags,p+at,TC_FLAGS_PACKET_BYTES))return 0;at+=TC_FLAGS_PACKET_BYTES;
  if(!TcBody_Encode(&s.body,p+at,TC_BODY_BYTES))return 0;at+=TC_BODY_BYTES;
  if(!TcGround_Encode(&s.ground,p+at,TC_GROUND_BYTES))return 0;at+=TC_GROUND_BYTES;
  if(!TcVolumes_Encode(&s.volumes,p+at,capacity-at,&n))return 0;wr(p+start+28,n);at+=n;
  if(!TcCut_Encode(&s.cut,p+at,TC_CUT_BYTES))return 0;at+=TC_CUT_BYTES;
  if(!TcBlink_Encode(&s.blink,p+at,TC_BLINK_BYTES))return 0;at+=TC_BLINK_BYTES;
  if(!TcLook_Encode(&s.look,p+at,TC_LOOK_BYTES))return 0;at+=TC_LOOK_BYTES;
  if(!TcAnimation_Encode(&s.animation,p+at,capacity-at,&n))return 0;wr(p+start+16,n);at+=n;
  if(!TcPose_Encode(&s.pose,p+at,capacity-at,&n))return 0;wr(p+start+20,n);at+=n;wr(p+start+24,at-start);
 }
 wr(p+16,at);if(!TcContacts_Capture(&b->contacts,&c) || !TcContacts_Encode(&c,p+at,capacity-at,&n))return 0;wr(p+20,n);at+=n;wr(p+8,at);
 if(!TcRoster_Validate(p,at))return 0;*written=at;return 1;
}
static int span(Span *r,unsigned *count,const void *p,size_t bytes){
 uintptr_t a=(uintptr_t)p,z;unsigned i;if(!p || !bytes || bytes>UINTPTR_MAX-a)return 0;z=a+bytes;
 for(i=0;i<*count;i++)if(a<r[i].last && r[i].first<z)return 0;
 r[*count].first=a;r[*count].last=z;(*count)++;return 1;
}
static int stageActor(const Actor *s,const TcRosterActorBinding *b){
 unsigned char face[TC_BLINK_FACE_BYTES],volumeWork[TC_VOL_WORK_BYTES],parts[TC_VOL_PARTS][TC_VOL_PART_BYTES],groundTail[TC_GROUND_NATIVE_BYTES],fighter[TC_FIGHTER_NATIVE_BYTES],gauge[TC_FIGHTER_GAUGE_BYTES],object[TC_ANIM_OBJECT_BYTES],motion[2][TC_MOTION_MAX],nodes[TC_POSE_NODES][TC_POSE_NATIVE_BYTES];
 TcFighterBinding cb=b->core;TcAnimBinding an=b->animation;TcPoseBinding po=b->pose;TcActionBinding ab;TcFlagsBinding fb;TcBodyBinding body=bodyBinding(b);TcGroundBinding ground={groundTail,sizeof(groundTail)};TcVolumeBinding volumes=b->volumes;TcBlinkBinding blink=b->blink;unsigned i;
 if(blink.face){if(blink.faceBytes<sizeof(face))return 0;memcpy(face,blink.face,sizeof(face));blink.face=face;}blink.object=object;
 if(!TcVolumes_Preflight(&s->volumes,&volumes))return 0;
 memcpy(volumeWork,volumes.work,sizeof(volumeWork));volumes.work=volumeWork;volumes.object=object;
 for(i=0;i<volumes.count;i++){memcpy(parts[i],volumes.part[i].data,TC_VOL_PART_BYTES);volumes.part[i].data=parts[i];}
 if(!b->ground.tail || b->ground.bytes<TC_GROUND_NATIVE_BYTES)return 0;
 memcpy(groundTail,b->ground.tail,sizeof(groundTail));
 if(!cb.fighter || cb.fighterBytes<sizeof(fighter) || !cb.gauge || cb.gaugeBytes<sizeof(gauge) || !an.object || an.objectBytes<sizeof(object) || !po.count || po.count>TC_POSE_NODES)return 0;
 memcpy(fighter,cb.fighter,sizeof(fighter));memcpy(gauge,cb.gauge,sizeof(gauge));memcpy(object,an.object,sizeof(object));cb.fighter=fighter;cb.gauge=gauge;an.object=object;body.object=object;
 for(i=0;i<2;i++){if(s->animation.layer[i].present && (!an.motion[i] || !an.address[i] || an.motionBytes[i]<s->animation.layer[i].bytes))return 0;an.motion[i]=motion[i];an.motionBytes[i]=TC_MOTION_MAX;}
 for(i=0;i<po.count;i++){if(!po.node[i].data || po.node[i].bytes<TC_POSE_NATIVE_BYTES)return 0;memcpy(nodes[i],po.node[i].data,TC_POSE_NATIVE_BYTES);po.node[i].data=nodes[i];}
 ab=actionBinding(&cb);fb=flagsBinding(&cb);
 return TcFighter_ApplyCore(&s->core,&cb) && TcAction_Apply(&s->action,&ab) && TcFlags_Apply(&s->flags,&fb) && TcBody_Apply(&s->body,&body) && TcGround_Apply(&s->ground,&ground) && TcVolumes_Apply(&s->volumes,&volumes) && TcCut_Apply(&s->cut,&(TcCutBinding){cb.fighter,cb.fighterBytes}) && TcBlink_Apply(&s->blink,&blink) && TcLook_Apply(&s->look,&(TcLookBinding){cb.fighter,an.object,cb.fighterBytes,an.objectBytes}) && TcAnimation_Apply(&s->animation,&an) && TcPose_Apply(&s->pose,&po);
}
int TcRoster_Preflight(const TcRosterBinding *b,const unsigned char *p,size_t bytes){
 Actor s;TcContacts c;TcContactsBinding contacts;unsigned char rows[4*TC_CONTACT_CAPACITY];Span ranges[2+TC_ROSTER_MAX*(8+TC_POSE_NODES+TC_VOL_PARTS)];unsigned n=0,i,j;size_t at=32;
 if(!b || !b->actor || !TcRoster_Validate(p,bytes) || b->count!=rd(p+12) || !b->contacts.rows || b->contacts.count>TC_CONTACT_CAPACITY || b->contacts.bytes<b->contacts.count*4 || !span(ranges,&n,p,bytes) || !span(ranges,&n,b->contacts.rows,b->contacts.count*4))return 0;
 for(i=0;i<b->count;i++){
  const TcRosterActorBinding *a=&b->actor[i];uintptr_t f=(uintptr_t)a->core.fighter,g=(uintptr_t)a->core.gauge;
  if(!identities(a,i) || !actorDecode(p+at,rd(p+16)-at,i,&s) || !stageActor(&s,a) || !span(ranges,&n,a->core.fighter,TC_FIGHTER_NATIVE_BYTES))return 0;
  if(g<f || g-f>TC_FIGHTER_NATIVE_BYTES-TC_FIGHTER_GAUGE_BYTES){if(!span(ranges,&n,a->core.gauge,TC_FIGHTER_GAUGE_BYTES))return 0;}
  if(!span(ranges,&n,a->ground.tail,TC_GROUND_NATIVE_BYTES) || !span(ranges,&n,a->animation.object,TC_ANIM_OBJECT_BYTES))return 0;
  if(a->blink.face && !span(ranges,&n,a->blink.face,TC_BLINK_FACE_BYTES))return 0;
  if(!span(ranges,&n,a->volumes.work,TC_VOL_WORK_BYTES))return 0;
  for(j=0;j<a->volumes.count;j++)if(!span(ranges,&n,a->volumes.part[j].data,TC_VOL_PART_BYTES))return 0;
  for(j=0;j<2;j++)if(s.animation.layer[j].present && !span(ranges,&n,a->animation.motion[j],s.animation.layer[j].bytes))return 0;
  for(j=0;j<a->pose.count;j++)if(!span(ranges,&n,a->pose.node[j].data,TC_POSE_NATIVE_BYTES))return 0;
  at+=actorSize(p+at);
 }
 if(!TcContacts_Decode(p+rd(p+16),rd(p+20),&c))return 0;memcpy(rows,b->contacts.rows,b->contacts.count*4);contacts=b->contacts;contacts.rows=rows;
 return TcContacts_Apply(&c,&contacts);
}
int TcRoster_Apply(const TcRosterBinding *b,const unsigned char *p,size_t bytes){
 Actor s;TcContacts c;size_t at=32;unsigned i;
 if(!TcRoster_Preflight(b,p,bytes))return 0;
 for(i=0;i<b->count;i++){
  const TcRosterActorBinding *a=&b->actor[i];TcActionBinding ab=actionBinding(&a->core);TcFlagsBinding fb=flagsBinding(&a->core);
  if(!actorDecode(p+at,rd(p+16)-at,i,&s) || !TcFighter_ApplyCore(&s.core,&a->core) || !TcAction_Apply(&s.action,&ab) || !TcFlags_Apply(&s.flags,&fb) || !TcBody_Apply(&s.body,&(TcBodyBinding){a->animation.object,a->animation.objectBytes,a->objectAddress}) || !TcGround_Apply(&s.ground,&a->ground) || !TcVolumes_Apply(&s.volumes,&a->volumes) || !TcCut_Apply(&s.cut,&(TcCutBinding){a->core.fighter,a->core.fighterBytes}) || !TcBlink_Apply(&s.blink,&a->blink) || !TcLook_Apply(&s.look,&(TcLookBinding){a->core.fighter,a->animation.object,a->core.fighterBytes,a->animation.objectBytes}) || !TcAnimation_Apply(&s.animation,&a->animation) || !TcPose_Apply(&s.pose,&a->pose))return 0;
  at+=actorSize(p+at);
 }
 return TcContacts_Decode(p+rd(p+16),rd(p+20),&c) && TcContacts_Apply(&c,&b->contacts);
}
