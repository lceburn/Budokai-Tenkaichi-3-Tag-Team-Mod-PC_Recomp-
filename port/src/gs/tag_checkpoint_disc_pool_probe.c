/* Companion to the trusted four-shot fixture; never a room transport. */
#include "../../include/tag_checkpoint_task_pool.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {STEPS=10,RECORD=TC_TP_PACKET_MAX+TC_RNG_BYTES,FUTURE=4+64*4,BYTES=32+STEPS*RECORD+FUTURE};
static unsigned char trace[STEPS][RECORD],future[FUTURE];
static int importing,futureDone;static unsigned next;
extern unsigned long long TagNet_BuildIdentity(void);
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
int Port_CheckpointDiscPoolEnabled(void){return getenv("BT3_CHECKPOINT_DISC_POOL_TEST")!=NULL;}
static int path(char *out,size_t size,int input) {
    const char *base=getenv(input?"BT3_CHECKPOINT_DISC_GROUP_IN":"BT3_CHECKPOINT_DISC_GROUP_OUT");
    return base && snprintf(out,size,"%s.pool",base)>0 && strlen(base)+5<size;
}
static int context(const TcTaskPool *s) {
    unsigned i;if(s->count!=150 || s->active!=4)return 0;
    for(i=0;i<4;i++)if(s->order[i]>=4)return 0;
    return 1;
}
int Port_CheckpointDiscPoolBegin(void) {
    unsigned char raw[BYTES];char file[4096];FILE *f;unsigned i;TcTaskPool pool;TcRng rng;unsigned long long identity;
    importing=0;next=0;futureDone=0;memset(trace,0,sizeof(trace));memset(future,0,sizeof(future));
    if(!Port_CheckpointDiscPoolEnabled())return -1;
    if(!getenv("BT3_CHECKPOINT_DISC_GROUP_IN"))return 0;
    if(!path(file,sizeof(file),1))return -1;
    f=fopen(file,"rb");if(!f)return -1;
    i=fread(raw,1,sizeof(raw),f)==sizeof(raw) && fgetc(f)==EOF;fclose(f);if(!i)return -1;
    identity=TagNet_BuildIdentity();
    if(memcmp(raw,"TCPR0001",8) || get32(raw+8)!=BYTES || get32(raw+12)!=STEPS || get32(raw+16)!=(uint32_t)identity ||
       get32(raw+20)!=(uint32_t)(identity>>32) || get32(raw+24)!=RECORD || get32(raw+28)!=30)return -1;
    for(i=0;i<STEPS;i++)if(!TcTaskPool_Decode(raw+32+i*RECORD,TC_TP_PACKET_MAX,&pool) || !context(&pool) ||
        !TcRng_Decode(raw+32+i*RECORD+TC_TP_PACKET_MAX,TC_RNG_BYTES,&rng))return -1;
    if(get32(raw+32+STEPS*RECORD)<4 || get32(raw+32+STEPS*RECORD)>=150)return -1;
    memcpy(trace,raw+32,sizeof(trace));memcpy(future,raw+32+sizeof(trace),sizeof(future));importing=1;return 1;
}
int Port_CheckpointDiscPoolInitial(unsigned pool,unsigned size,unsigned rng) {
    TcTaskPool s;
    if(!Port_CheckpointDiscPoolEnabled() || !importing || !pool || size!=sizeof(s) || !rng ||
       !TcTaskPool_Decode(trace[0],TC_TP_PACKET_MAX,&s))return 0;
    memcpy(Port_Ptr(pool),&s,sizeof(s));memcpy(Port_Ptr(rng),trace[0]+TC_TP_PACKET_MAX,TC_RNG_BYTES);return 1;
}
int Port_CheckpointDiscPoolStep(unsigned index,unsigned pool,unsigned size,unsigned rng) {
    unsigned char raw[RECORD];size_t bytes;TcRng state;TcTaskPool s;
    if(!Port_CheckpointDiscPoolEnabled() || !pool || size!=sizeof(s) || !rng || index>=STEPS || index>next)return 0;
    memcpy(&s,Port_Ptr(pool),sizeof(s));
    if(!context(&s) || !TcTaskPool_Encode(&s,raw,TC_TP_PACKET_MAX,&bytes) || bytes!=TC_TP_PACKET_MAX ||
       !TcRng_Decode(Port_Ptr(rng),TC_RNG_BYTES,&state))return 0;
    memcpy(raw+TC_TP_PACKET_MAX,Port_Ptr(rng),TC_RNG_BYTES);
    if(importing && memcmp(trace[index],raw,sizeof(raw))) {
        unsigned i;for(i=0;i<sizeof(raw);i++)if(trace[index][i]!=raw[i])break;
        fprintf(stderr,"checkpoint disc pool: FAIL snapshot=%u differing byte=%u\n",index,i);return 0;
    }
    if(!importing)memcpy(trace[index],raw,sizeof(raw));
    next=index+1;return 1;
}
int Port_CheckpointDiscPoolFuture(unsigned logical,unsigned draws,unsigned bytes) {
    unsigned char raw[FUTURE];unsigned i;
    if(!Port_CheckpointDiscPoolEnabled() || logical<4 || logical>=150 || !draws || bytes!=64*4)return 0;
    put32(raw,logical);for(i=0;i<64;i++){uint32_t word;memcpy(&word,(unsigned char *)Port_Ptr(draws)+i*4,4);put32(raw+4+i*4,word);}
    if(importing && memcmp(raw,future,sizeof(raw))){fprintf(stderr,"checkpoint disc pool: FAIL future allocation or RNG draws\n");return 0;}
    if(!importing)memcpy(future,raw,sizeof(raw));
    futureDone=1;return 1;
}
int Port_CheckpointDiscPoolFinish(void) {
    unsigned char header[32];char file[4096];FILE *f;int ok;unsigned long long identity;
    if(!Port_CheckpointDiscPoolEnabled() || next!=STEPS || !futureDone)return 0;
    if(!importing) {
        if(!path(file,sizeof(file),0))return 0;
        identity=TagNet_BuildIdentity();memset(header,0,sizeof(header));memcpy(header,"TCPR0001",8);
        put32(header+8,BYTES);put32(header+12,STEPS);put32(header+16,(uint32_t)identity);put32(header+20,(uint32_t)(identity>>32));put32(header+24,RECORD);put32(header+28,30);
        f=fopen(file,"wb");if(!f)return 0;
        ok=fwrite(header,1,sizeof(header),f)==sizeof(header) && fwrite(trace,1,sizeof(trace),f)==sizeof(trace) && fwrite(future,1,sizeof(future),f)==sizeof(future);
        if(fclose(f))ok=0;
        if(!ok)return 0;
    }
    fprintf(stderr,"checkpoint disc pool: %s PASS; active/free order, next allocation and 16 draws from each RNG match\n",importing?"IMPORT":"EXPORT");return 1;
}
