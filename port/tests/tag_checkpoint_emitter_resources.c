#include "battle/tag_checkpoint_emitter_resources_native.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle/eft_ab.h"
static EftOrbTailMgr orb;static EftOrbTailRef orbRef={&orb};EftOrbTailRef *gEftOrbTail=&orbRef;
typedef struct Fixture {
    EftSet set;EftSetHead head;EftSetGroupDef group;EftSetDef part[40];
    EftUPtclDef a[2];EftUPtclDef2 b[2];unsigned char texture[2*0x108];EftUPtclWork work[2];
} Fixture;
static Fixture source,target,before;
static TcEmitterResources keys,decoded,prior;
static unsigned char packet[TC_EMITTER_RESOURCES_PACKET_MAX],again[TC_EMITTER_RESOURCES_PACKET_MAX];
static TcEmitterResourceContext setup(Fixture *f){
    TcEmitterResourceContext c={0,3,0,3,&f->set};unsigned i;memset(f,0,sizeof(*f));
    f->set.head=&f->head;f->head.mask=1u<<5;f->head.nParts=4;f->set.parts=f->part;f->set.array[1]=f->texture;f->set.count[1]=2;
    f->group.kind=5;f->group.nParts=2;f->group.nRes=2;f->set.group[5].entry=&f->group;
    f->set.group[5].firstPart=2;f->set.group[5].firstPair=3;f->set.group[5].cat=1;
    for(i=0;i<2;i++){
        f->part[2+i].res=i;f->part[2+i].unk5=i+1;
        f->set.pair[3+i].a=(s32 *)(f->a+i);f->set.pair[3+i].b=(s32 *)(f->b+i);
        f->a[i].life[0]=2+i;f->b[i].color[0].x=100+i;
        f->work[i].arg.objId=0;f->work[i].arg.res=(EftUPtclRes *)(f->texture+i*0x108);f->work[i].arg.def=f->a+i;f->work[i].arg.def2=f->b+i;
    }
    return c;
}
int main(void){
    TcEmitterResourceContext a=setup(&source),b=setup(&target);TcEmitterLocalResource r,unchanged;TcEmitterResource key,bad;unsigned i;size_t bytes,n;
    before=source;
    for(i=0;i<11;i++){
        TcEmitterResourceContext candidate=a;candidate.manager=i;
        int generic=i==0 || i==1 || i==2 || i==3 || i==5 || i==7;
        assert(TagCheckpointEmitterResource_Matches(&candidate,0,source.work)==generic);
        if(i!=3)assert(!TagCheckpointEmitterResource_Capture(&candidate,0,source.work,&key));
    }
    assert(!memcmp(&source,&before,sizeof(source)));
    assert(!TagCheckpointEmitterResource_Matches(&a,1,source.work));
    assert(!TagCheckpointEmitterResource_Matches(&a,40,source.work));
    {unsigned slot=77,color=88;EftUPtclWork w=source.work[0];
     orb.burstImage[2]=(s32 *)source.a;orb.burstPalette[4]=(s32 *)source.b;
     w.arg.res=(EftUPtclRes *)&orb.burstTex[2];w.arg.def=source.a;w.arg.def2=source.b;
     assert(TagCheckpointOrbEmitter_Identify(&w,&slot,&color) && slot==2 && color==4);
     orb.burstPalette[5]=orb.burstPalette[4];slot=77;color=88;
     assert(!TagCheckpointOrbEmitter_Identify(&w,&slot,&color) && slot==77 && color==88);
     orb.burstPalette[5]=0;w.arg.res=source.work[0].arg.res;
     assert(!TagCheckpointOrbEmitter_Identify(&w,&slot,&color));
     gEftOrbTail=0;assert(!TagCheckpointOrbEmitter_Identify(&w,&slot,&color));gEftOrbTail=&orbRef;
    }
    for(i=0;i<TC_EMITTER_IMPACT_SETS;i++){
        TcEmitterResourceContext from=a,to=b;TcEmitterResource shared;
        TcEmitterResources one,copy;unsigned char encoded[TC_EMITTER_RESOURCES_PACKET_MAX];size_t used;
        from.manager=to.manager=TC_EMITTER_IMPACT_BASE+i;
        assert(TagCheckpointEmitterResource_Capture(&from,0,source.work,&shared));
        assert(shared.manager==from.manager && TagCheckpointEmitterResource_Resolve(&to,&shared,&r));
        assert(r.res==target.work[0].arg.res && r.res!=source.work[0].arg.res);
        assert(!TagCheckpointEmitterResource_Resolve(&b,&shared,&r));
        one.count=1;one.key[0]=shared;
        assert(TcEmitterResources_Encode(&one,encoded,sizeof(encoded),&used) && TcEmitterResources_Decode(encoded,used,&copy));
        assert(!memcmp(&one.key[0],&copy.key[0],sizeof(shared)));
        to.manager=TC_EMITTER_IMPACT_BASE+(i+1)%TC_EMITTER_IMPACT_SETS;
        assert(!TagCheckpointEmitterResource_Resolve(&to,&shared,&r));
    }
    {TcEmitterResourceContext badContext=a;badContext.manager=TC_EMITTER_IMPACT_BASE+TC_EMITTER_IMPACT_SETS;
     assert(!TagCheckpointEmitterResource_Capture(&badContext,0,source.work,&key));}
    keys.count=2;
    for(i=0;i<2;i++)assert(TagCheckpointEmitterResource_Capture(&a,i,source.work+i,keys.key+i));
    assert(TcEmitterResources_Encode(&keys,packet,sizeof(packet),&bytes) && bytes==88 && TcEmitterResources_Decode(packet,bytes,&decoded));
    assert(!memcmp(&keys,&decoded,sizeof(keys)) && TcEmitterResources_Encode(&decoded,again,sizeof(again),&n) && n==bytes && !memcmp(packet,again,bytes));
    before=target;
    for(i=0;i<2;i++){
        assert(TagCheckpointEmitterResource_Resolve(&b,decoded.key+i,&r));
        assert(r.res==target.work[i].arg.res && r.def==target.a+i && r.def2==target.b+i);
        assert(r.res!=source.work[i].arg.res && r.def!=source.work[i].arg.def && r.def2!=source.work[i].arg.def2);
    }
    assert(!memcmp(&before,&target,sizeof(target)));
    /* Runtime texture upload values are local cache data, not asset identity. */
    memset(target.texture,0xa5,sizeof(target.texture));assert(TagCheckpointEmitterResource_Resolve(&b,keys.key,&r));
    unchanged=r;target.a[0].life[0]+=1;assert(!TagCheckpointEmitterResource_Resolve(&b,keys.key,&r) && !memcmp(&r,&unchanged,sizeof(r)));target.a[0].life[0]-=1;
    target.b[0].color[0].x+=1;assert(!TagCheckpointEmitterResource_Resolve(&b,keys.key,&r));target.b[0].color[0].x-=1;
    target.part[2].unk5++;assert(!TagCheckpointEmitterResource_Resolve(&b,keys.key,&r));target.part[2].unk5--;
    bad=keys.key[0];bad.chara++;assert(!TagCheckpointEmitterResource_Resolve(&b,&bad,&r));
    bad=keys.key[0];bad.actor++;assert(!TagCheckpointEmitterResource_Resolve(&b,&bad,&r));
    bad=keys.key[0];bad.part=2;assert(!TagCheckpointEmitterResource_Resolve(&b,&bad,&r));
    bad=keys.key[0];bad.hash[1]^=1;assert(!TagCheckpointEmitterResource_Resolve(&b,&bad,&r));
    target.set.group[5].firstPair=40;assert(!TagCheckpointEmitterResource_Resolve(&b,keys.key,&r));target.set.group[5].firstPair=3;
    target.set.count[1]=1;assert(!TagCheckpointEmitterResource_Resolve(&b,keys.key+1,&r));target.set.count[1]=2;
    key=keys.key[0];source.work[0].arg.res=target.work[0].arg.res;assert(!TagCheckpointEmitterResource_Capture(&a,0,source.work,&key) && !memcmp(&key,keys.key,sizeof(key)));
    prior=decoded;for(i=0;i<bytes;i++)assert(!TcEmitterResources_Decode(packet,i,&decoded));assert(!memcmp(&prior,&decoded,sizeof(prior)));
    packet[16]=1;assert(!TcEmitterResources_Decode(packet,bytes,&decoded) && !memcmp(&prior,&decoded,sizeof(prior)));packet[16]=0;
    packet[32+28+12]=4;assert(!TcEmitterResources_Decode(packet,bytes,&decoded) && !memcmp(&prior,&decoded,sizeof(prior)));
    /* Paired emitters may share a resource key; the owning task map disambiguates them. */
    keys.count=TC_EMITTER_RESOURCE_MAX;for(i=0;i<keys.count;i++)keys.key[i]=key;
    assert(TcEmitterResources_Encode(&keys,packet,sizeof(packet),&bytes) && bytes==TC_EMITTER_RESOURCES_PACKET_MAX && TcEmitterResources_Decode(packet,bytes,&decoded));
    keys.count++;assert(!TcEmitterResources_Encode(&keys,packet,sizeof(packet),&bytes));
    puts("PASS charged-emitter resource keys resolve across different local sets without modifying them; changed definitions/context rejected, texture caches stay local, malformed key batches reject atomically; task creation not exercised");return 0;
}
