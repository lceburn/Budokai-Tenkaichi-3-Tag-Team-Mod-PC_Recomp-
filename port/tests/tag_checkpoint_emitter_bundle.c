#include "../include/tag_checkpoint_emitter_bundle.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static TcEmitterBundle source,result,before;
static unsigned char packet[TC_EMITTER_BUNDLE_MAX+1],bad[TC_EMITTER_BUNDLE_MAX+1];
static TcEmitterBundleContext context={{0x12345678,0x9abcdef0},2,4,{30,0}};
static void wr(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static void rehash(unsigned char *p,size_t bytes){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<bytes;i++)if(i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}wr(p+48,(uint32_t)h);wr(p+52,(uint32_t)(h>>32));}
static void reject(const unsigned char *p,size_t bytes,const TcEmitterBundleContext *c){assert(!TcEmitterBundle_Decode(p,bytes,c,&result));assert(!memcmp(&result,&before,sizeof(result)));}
int main(int argc,char **argv){
    TcRng rng;TcEmitterBundleContext wrong;size_t bytes,i,partAt,rngAt,written=99;FILE *f;
    memset(&source,0,sizeof(source));source.count=source.particles.emitters=2;source.particles.cursor=7;
    for(i=0;i<60;i++)source.particles.head[i]=source.particles.tail[i]=TC_PARTICLES_NONE;
    for(i=0;i<500;i++)source.particles.particle[i].next=source.particles.particle[i].prev=TC_PARTICLES_NONE;
    for(i=0;i<2;i++){TcEmitter *e=source.emitter+i;e->resource.actor=i;e->resource.chara=3;e->resource.manager=3;e->resource.part=i;e->resource.hash[0]=1;e->word[110]=1;e->word[36]=0x3f800000;}
    for(i=0;i<7;i++){
        unsigned owner=i%2;uint32_t last=source.particles.tail[owner];TcParticle *p=source.particles.particle+i;p->word[40]=1;p->prev=last;
        if(last==TC_PARTICLES_NONE)source.particles.head[owner]=i;else source.particles.particle[last].next=i;
        source.particles.tail[owner]=i;source.particles.count[owner]++;source.particles.used++;
    }
    memset(&rng,0,sizeof(rng));rng.vu0=0x3f800000;rng.libc=123;assert(TcRng_Encode(&rng,source.rng,TC_RNG_BYTES));
    assert(TcEmitterBundle_Encode(&source,&context,packet,sizeof(packet),&bytes));
    assert(TcEmitterBundle_Decode(packet,bytes,&context,&result) && !memcmp(&source,&result,sizeof(source)));
    assert(!TcEmitterBundle_Encode(&source,&context,bad,bytes-1,&written) && written==99);
    memset(&result,0xa5,sizeof(result));before=result;
    for(i=0;i<bytes;i++)assert(!TcEmitterBundle_Decode(packet,i,&context,&result));assert(!memcmp(&result,&before,sizeof(result)));
    memcpy(bad,packet,bytes);bad[bytes]=0;reject(bad,bytes+1,&context);
    for(i=0;i<sizeof(context)/4;i++){wrong=context;((uint32_t *)&wrong)[i]^=1;reject(packet,bytes,&wrong);}
    memcpy(bad,packet,bytes);bad[bytes-1]^=1;reject(bad,bytes,&context);
    /* Valid outer checksum must not bypass nested validation. */
    memcpy(bad,packet,bytes);wr(bad+64+TC_EMITTER_PACKET_BYTES+60+36*4,0);rehash(bad,bytes);reject(bad,bytes,&context);
    memcpy(bad,packet,bytes);wr(bad+64+TC_EMITTER_PACKET_BYTES+32,context.actors);rehash(bad,bytes);reject(bad,bytes,&context);
    partAt=64+2*TC_EMITTER_PACKET_BYTES;rngAt=bytes-TC_RNG_BYTES;
    memcpy(bad,packet,bytes);wr(bad+partAt+24,8);rehash(bad,bytes);reject(bad,bytes,&context);
    memcpy(bad,packet,bytes);wr(bad+partAt+16,1);rehash(bad,bytes);reject(bad,bytes,&context);
    memcpy(bad,packet,bytes);bad[rngAt]=0;rehash(bad,bytes);reject(bad,bytes,&context);
    memcpy(bad,packet,bytes);wr(bad+56,1);rehash(bad,bytes);reject(bad,bytes,&context);
    if(argc>1){f=fopen(argv[1],"wb");assert(f && fwrite(packet,1,bytes,f)==bytes && !fclose(f));}
    before=source;
    source.count=source.particles.emitters=60;
    for(i=2;i<60;i++)source.emitter[i]=source.emitter[i%2];
    assert(TcEmitterBundle_Encode(&source,&context,bad,sizeof(bad),&written) && written==TC_EMITTER_BUNDLE_MAX);
    assert(TcEmitterBundle_Decode(bad,written,&context,&result) && !memcmp(&source,&result,sizeof(source)));
    source.count=61;assert(!TcEmitterBundle_Encode(&source,&context,bad,sizeof(bad),&written));
    source=before;source.count=source.particles.emitters=source.particles.used=0;
    memset(source.emitter,0,sizeof(source.emitter));
    for(i=0;i<60;i++){source.particles.head[i]=source.particles.tail[i]=TC_PARTICLES_NONE;source.particles.count[i]=0;}
    memset(source.particles.particle,0,sizeof(source.particles.particle));
    for(i=0;i<500;i++)source.particles.particle[i].next=source.particles.particle[i].prev=TC_PARTICLES_NONE;
    assert(TcEmitterBundle_Encode(&source,&context,bad,sizeof(bad),&written));
    assert(TcEmitterBundle_Decode(bad,written,&context,&result) && !memcmp(&source,&result,sizeof(source)));
    printf("PASS emitter bundle: %u bytes, two emitters/seven particles/full RNG, exact roundtrip and 0/60 capacity boundaries; truncation, context, checksum and malformed nested data reject without output writes\n",(unsigned)bytes);return 0;
}
