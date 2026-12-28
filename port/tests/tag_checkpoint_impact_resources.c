#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "battle/eft_v.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct Asset {EftImpactMgr manager;EftSetHead head;EftSetGroupDef group;EftSetDef part;EftUPtclDef def;EftUPtclDef2 color;unsigned char texture[0x108];EftUPtclWork work;} Asset;
static Asset source,target;EftImpactMgr *gEftImpact;
s32 BtlCharApi_GetChara(s32 actor){return 3;}
s32 BtlCharApi_GetCostume(s32 actor){return 0;}
static void init(Asset *a){EftSet *s=(EftSet *)&a->manager.blast[1];memset(a,0,sizeof(*a));
 s->head=&a->head;s->parts=&a->part;a->head.mask=1u<<5;a->head.nParts=1;
 a->group.kind=5;a->group.nParts=a->group.nRes=1;s->group[5].entry=&a->group;s->group[5].cat=1;
 s->array[1]=a->texture;s->count[1]=1;s->pair[0].a=(s32 *)&a->def;s->pair[0].b=(s32 *)&a->color;
 a->work.arg.objId=0;a->work.arg.res=(EftUPtclRes *)a->texture;a->work.arg.def=&a->def;a->work.arg.def2=&a->color;
}
int main(void){TcEmitterResource key,before;TcEmitterResourceContext c;TcEmitterLocalResource local;unsigned char packet[TC_EMITTER_RESOURCES_PACKET_MAX];size_t bytes;TcEmitterResources batch,decoded;
 assert(sizeof(EftVSet)==0x320 && sizeof(EftImpactMgr)==0x2bc8);init(&source);init(&target);
 gEftImpact=&source.manager;assert(TagCheckpointImpactEmitter_Identify(&source.work,&key));
 assert(key.actor==0 && key.manager==TC_EMITTER_IMPACT_BASE+7 && key.part==0);
 batch.count=1;batch.key[0]=key;assert(TcEmitterResources_Encode(&batch,packet,sizeof(packet),&bytes) && TcEmitterResources_Decode(packet,bytes,&decoded));
 gEftImpact=&target.manager;assert(TagCheckpointImpactEmitter_Context(0,key.manager,&c));
 assert(TagCheckpointEmitterResource_Resolve(&c,&decoded.key[0],&local) && local.res==target.work.arg.res && local.res!=source.work.arg.res);
 target.part.unk5++;assert(!TagCheckpointEmitterResource_Resolve(&c,&key,&local));target.part.unk5--;
 gEftImpact=&source.manager;before=key;
 memcpy(&source.manager.blast[2],&source.manager.blast[1],sizeof(EftVSet));
 assert(!TagCheckpointImpactEmitter_Identify(&source.work,&key) && !memcmp(&key,&before,sizeof(key)));
 memset(&source.manager.blast[2],0,sizeof(EftVSet));source.work.arg.objId=15;
 assert(!TagCheckpointImpactEmitter_Identify(&source.work,&key) && !memcmp(&key,&before,sizeof(key)));
 gEftImpact=0;assert(!TagCheckpointImpactEmitter_Context(0,before.manager,&c));
 puts("PASS shared impact binding model (native layout checked separately): blast[1], cross-address receiver resolution, changed assets, ambiguity and missing manager rejected without output writes");return 0;
}
