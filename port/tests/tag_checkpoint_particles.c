#include "tag_checkpoint_particle_fixture.h"
int main(void){
    unsigned i,j,n,a,b;size_t bytes,other;static const unsigned counts[]={0,1,3,60};
    for(n=0;n<4;n++){
        unsigned owners=counts[n];setup(&source,sm);setup(&target,tm);source.mgr.next=487;
        if(owners)for(i=0;i<TC_PARTICLES_CAPACITY;i++){
            EftUPtcl *p;unsigned at=alloc(&source,sm,i%owners);assert(at==(487+i)%500);p=source.pool+at;
            p->age=i*0.25f;p->life=1000;p->width=2;p->height=3;p->origin.x=i*0.5f;
            if(i&1)p->flags|=0x100;
        }
        /* Local resource, padding and manager identity state are not copied. */
        target.mgr.unk4C=1234;target.emitter[0].arg.res=(EftUPtclRes *)&target;
        for(i=0;i<500;i++)target.pool[i].unk124[0]=777;
        assert(TagCheckpointParticles_Capture(&source.mgr,sm,owners,&state));
        assert(TcParticles_Validate(&state) && TcParticles_Encode(&state,packet,sizeof(packet),&bytes));
        assert(TcParticles_Decode(packet,bytes,&decoded) && !memcmp(&state,&decoded,sizeof(state)));
        assert(TagCheckpointParticles_Apply(&decoded,&target.mgr,tm,owners));same(owners);
        assert(target.mgr.unk4C==1234 && target.emitter[0].arg.res==(EftUPtclRes *)&target);
        for(i=0;i<500;i++)assert(target.pool[i].unk124[0]==777);
        assert(TcParticles_Encode(&right,again,sizeof(again),&other) && other==bytes && !memcmp(packet,again,bytes));
        if(!owners)continue;
        assert(alloc(&source,sm,0)==UINT32_MAX && alloc(&target,tm,0)==UINT32_MAX);same(owners);
        /* Real unlink semantics are followed by the caller's flag/count update. */
        for(i=0;i<500;i+=17){
            unsigned owner=((i+500-487)%500)%owners;
            gEftPtcl=&source.mgr;EftPtcl_UnlinkPtcl(sm[owner],source.pool+i);source.pool[i].flags=0;sm[owner]->count--;
            gEftPtcl=&target.mgr;EftPtcl_UnlinkPtcl(tm[owner],target.pool+i);target.pool[i].flags=0;tm[owner]->count--;
        }
        same(owners);
        for(i=0;i<30;i++){a=alloc(&source,sm,i%owners);b=alloc(&target,tm,i%owners);assert(a==b && a!=UINT32_MAX);}same(owners);
        /* FreePtcls is task teardown; count is reset as that work is reused. */
        gEftPtcl=&source.mgr;EftPtcl_FreePtcls(sm[0]);sm[0]->count=0;
        gEftPtcl=&target.mgr;EftPtcl_FreePtcls(tm[0]);tm[0]->count=0;same(owners);
    }
    /* Full pool with distinct lists for malformed graph/alias coverage. */
    setup(&source,sm);setup(&target,tm);
    for(i=0;i<500;i++)assert(alloc(&source,sm,i%3)==i);
    assert(TagCheckpointParticles_Capture(&source.mgr,sm,3,&state));
    assert(TagCheckpointParticles_Apply(&state,&target.mgr,tm,3));
    bad=state;bad.cursor=500;reject(3);
    bad=state;bad.used--;reject(3);
    bad=state;bad.count[2]--;reject(3);
    bad=state;bad.particle[0].next=0;reject(3);
    bad=state;bad.particle[3].prev=TC_PARTICLES_NONE;reject(3);
    bad=state;bad.head[1]=bad.head[0];reject(3);
    bad=state;bad.particle[499].word[0]=0x7fc00000;reject(3);
    bad=state;bad.particle[499].word[40]|=0x200;reject(3);
    before=target;tm[2]=tm[0];assert(!TagCheckpointParticles_Apply(&state,&target.mgr,tm,3));assert(!memcmp(&before,&target,sizeof(target)));tm[2]=target.emitter+2;
    assert(!TagCheckpointParticles_Apply(&state,&target.mgr,(EftUPtclWork *const *)target.pool,3));assert(!memcmp(&before,&target,sizeof(target)));
    /* A valid state overlapping its destination must reject before mutation. */
    assert(sizeof(state)<=sizeof(target.pool));memcpy(target.pool,&state,sizeof(state));before=target;
    assert(!TagCheckpointParticles_Apply((TcParticles *)target.pool,&target.mgr,tm,3) && !memcmp(&before,&target,sizeof(target)));
    before=source;assert(!TagCheckpointParticles_Capture(&source.mgr,sm,3,(TcParticles *)source.pool) && !memcmp(&before,&source,sizeof(source)));
    assert(TcParticles_Encode(&state,packet,sizeof(packet),&bytes));prior=decoded;
    for(i=0;i<32;i++)assert(!TcParticles_Decode(packet,i,&decoded));
    for(i=1;i<=8;i++)assert(!TcParticles_Decode(packet,bytes-i,&decoded));
    put(packet+bytes-TC_PARTICLES_NODE_BYTES+8,0x7f800000);
    assert(!TcParticles_Decode(packet,bytes,&decoded) && !memcmp(&prior,&decoded,sizeof(prior)));
    /* Foreign native link rejects capture without touching output. */
    prior=state;source.pool[499].next=(EftUPtcl *)&source;
    assert(!TagCheckpointParticles_Capture(&source.mgr,sm,3,&state) && !memcmp(&prior,&state,sizeof(state)));
    /* Inactive storage is canonical, not a channel for stale addresses/data. */
    setup(&source,sm);assert(TagCheckpointParticles_Capture(&source.mgr,NULL,0,&state));
    bad=state;bad.particle[499].word[1]=1;assert(!TcParticles_Validate(&bad));
    for(j=0;j<TC_PARTICLES_EMITTERS;j++)assert(state.head[j]==TC_PARTICLES_NONE);
    continuation();
    puts("PASS 500-particle pool at different addresses; 0/1/3/60 emitters, wrap/exhaustion, native unlink/reuse/cleanup; 24 actual particle updates and 100 controlled random spin draws after restore; local resources/padding retained; malformed graphs and aliases rejected atomically. Emitter runtime and cold task creation remain outside this component.");return 0;
}
