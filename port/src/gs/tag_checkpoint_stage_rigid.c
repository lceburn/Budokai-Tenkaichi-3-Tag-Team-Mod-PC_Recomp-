#include "../../include/tag_checkpoint_stage_rigid.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_undo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NONE UINT32_MAX
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
/* Explicit numeric RigidBody ranges; excludes user, unknown/reserved bytes,
   sphere padding, native node pointers and node tail padding. */
static const struct {unsigned offset,bytes;} lanes[]={
    {0,12},{0x10,0xd0},{0xf0,0x54},{0x1d0,0x18},{0x1f0,0x18},{0x218,4}
};
static int finiteWord(uint32_t x){return (x&0x7f800000u)!=0x7f800000u;}
static int positive(uint32_t x){return x && x<0x7f800000u;}
static uint32_t slot(uint32_t p,uint32_t base,unsigned used){return !p?NONE:p>=base && (p-base)%0x240==0 && (p-base)/0x240<used?(p-base)/0x240:128;}
static uint32_t address(uint32_t id,uint32_t base){return id==NONE?0:base+id*0x240;}
static int local(const TcRigidBinding *b){
    unsigned i,j;static const struct {unsigned offset,bytes;} reserved[]={
        {0xc,4},{0xe0,16},{0x144,0x8c},{0x1e8,8},{0x208,16},{0x21c,4}
    };
    if(!b || !b->pool || b->bytes<TC_RIGID_NATIVE_BYTES || !b->address ||
       b->address>UINT32_MAX-TC_RIGID_NATIVE_BYTES || rd(b->pool+0x12008)>127)return 0;
    for(i=0;i<128;i++)if(rd(b->pool+i*0x240+0xc)!=i+1)return 0;
    for(i=0;i<rd(b->pool+0x12008);i++){
        const unsigned char *body=b->pool+i*0x240+0x10;
        for(j=0;j<sizeof(reserved)/sizeof(reserved[0]);j++){
            unsigned k;for(k=0;k<reserved[j].bytes;k++)if(body[reserved[j].offset+k])return 0;
        }
    }
    return 1;
}
int TcRigid_Validate(const unsigned char *p,size_t bytes){
    unsigned used,i,j,total=0,active=0,prev=NONE;unsigned char seen[128]={0};uint32_t heads[2];
    if(!p || bytes<32 || memcmp(p,"TCRD0001",8) || rd(p+8)!=bytes || rd(p+28))return 0;
    used=rd(p+12);if(used>127 || bytes!=32+used*TC_RIGID_NODE_BYTES || rd(p+16)>127)return 0;
    heads[0]=rd(p+20);heads[1]=rd(p+24);
    for(j=0;j<2;j++)for(i=heads[j];i!=NONE;i=rd(p+32+i*TC_RIGID_NODE_BYTES+4)){
        const unsigned char *n;if(i>=used || seen[i]++)return 0;total++;n=p+32+i*TC_RIGID_NODE_BYTES;
        /* Native release leaves the new active head's previous link stale. */
        if(j==0){if(active && rd(n)!=prev)return 0;prev=i;active++;}
    }
    if(total!=used)return 0;
    for(i=0;i<used;i++){
        const unsigned char *n=p+32+i*TC_RIGID_NODE_BYTES;unsigned at=16,l,k;
        if((rd(n)!=NONE && rd(n)>=used) || (rd(n+4)!=NONE && rd(n+4)>=used) || rd(n+12)!=i+1 ||
           rd(n+8)>0x3f800000u || rd(n+372)>1)return 0;
        for(l=0;l<sizeof(lanes)/sizeof(lanes[0]);l++)for(k=0;k<lanes[l].bytes;k+=4){
            uint32_t x=rd(n+at);unsigned offset=lanes[l].offset+k;at+=4;
            if(offset>4 && !finiteWord(x))return 0;
            if((offset==8 || offset==0x10 || offset==0x14 || offset==0x18 || offset==0x1e0 || offset==0x200) && !positive(x))return 0;
        }
        if(at!=372)return 0;
    }
    return 1;
}
int TcRigid_Capture(const TcRigidBinding *b,unsigned char *p,size_t capacity,size_t *written){
    unsigned used,i,l;size_t bytes;
    if(!local(b) || !p || !written)return 0;used=rd(b->pool+0x12008);bytes=32+used*TC_RIGID_NODE_BYTES;if(capacity<bytes)return 0;
    memset(p,0,bytes);memcpy(p,"TCRD0001",8);wr(p+8,bytes);wr(p+12,used);wr(p+16,rd(b->pool+0x1200c));
    wr(p+20,slot(rd(b->pool+0x12004),b->address,used));wr(p+24,slot(rd(b->pool+0x12000),b->address,used));
    for(i=0;i<used;i++){
        unsigned char *n=p+32+i*TC_RIGID_NODE_BYTES;const unsigned char *src=b->pool+i*0x240;unsigned at=16;
        wr(n,slot(rd(src),b->address,used));wr(n+4,slot(rd(src+4),b->address,used));memcpy(n+8,src+8,8);
        for(l=0;l<sizeof(lanes)/sizeof(lanes[0]);l++){memcpy(n+at,src+0x10+lanes[l].offset,lanes[l].bytes);at+=lanes[l].bytes;}
        memcpy(n+372,src+0x230,4);
    }
    if(!TcRigid_Validate(p,bytes))return 0;*written=bytes;return 1;
}
int TcRigid_Preflight(const TcRigidBinding *b,const unsigned char *p,size_t bytes){return local(b) && TcRigid_Validate(p,bytes);}
int TcRigid_Apply(const TcRigidBinding *b,const unsigned char *p,size_t bytes){
    unsigned used,i,l;if(!TcRigid_Preflight(b,p,bytes))return 0;used=rd(p+12);
    for(i=0;i<used;i++){
        const unsigned char *n=p+32+i*TC_RIGID_NODE_BYTES;unsigned char *dst=b->pool+i*0x240;unsigned at=16;
        /* All excluded lanes have a known-zero contract in this adapter. */
        memset(dst+0x10,0,0x220);
        wr(dst,address(rd(n),b->address));wr(dst+4,address(rd(n+4),b->address));memcpy(dst+8,n+8,8);
        for(l=0;l<sizeof(lanes)/sizeof(lanes[0]);l++){memcpy(dst+0x10+lanes[l].offset,n+at,lanes[l].bytes);at+=lanes[l].bytes;}
        memcpy(dst+0x230,n+372,4);
    }
    wr(b->pool+0x12008,used);wr(b->pool+0x1200c,rd(p+16));wr(b->pool+0x12004,address(rd(p+20),b->address));wr(b->pool+0x12000,address(rd(p+24),b->address));return 1;
}

extern unsigned long long TagNet_BuildIdentity(void);
static unsigned char rigidTrace[10][TC_RIGID_PACKET_MAX],rigidCurrent[TC_RIGID_PACKET_MAX];
int Port_CheckpointRigidEnabled(void){return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_STAGE_RIGID");}
int Port_CheckpointRigidStep(unsigned index,unsigned pool){
    TcRigidBinding b;const char *input,*setting;char path[4096];unsigned char header[24];unsigned i;size_t bytes;unsigned long long identity;FILE *f;
    if(!Port_CheckpointRigidEnabled())return 1;
    if(!pool || index>=10)return 0;b.pool=Port_Ptr(pool);b.bytes=TC_RIGID_NATIVE_BYTES;b.address=pool;
    input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");setting=input?input:getenv("BT3_CHECKPOINT_DISC_BUILD_OUT");
    if(!setting || snprintf(path,sizeof(path),"%s.rigid",setting)>=(int)sizeof(path))return 0;
    identity=TagNet_BuildIdentity();memset(header,0,sizeof(header));memcpy(header,"TCRJ0001",8);wr(header+12,10);wr(header+16,(uint32_t)identity);wr(header+20,(uint32_t)(identity>>32));
    if(index==0 && input){
        unsigned char actual[24]={0};TcCheckpointInput reader;int ok;if(!TcInput_Open(&reader,path,3))return 0;ok=TcInput_Read(actual,24,&reader)==24;
        bytes=rd(actual+8);wr(header+8,bytes);ok=ok && !memcmp(actual,header,24) && bytes>=32 && bytes<=TC_RIGID_PACKET_MAX;
        for(i=0;i<10 && ok;i++)ok=TcInput_Read(rigidTrace[i],bytes,&reader)==bytes && TcRigid_Validate(rigidTrace[i],bytes);
        if(ok)ok=TcInput_Getc(&reader)==EOF;if(TcInput_Close(&reader))ok=0;
        if(!ok || rd(b.pool+0x12008) || rd(b.pool+0x12004) || rd(b.pool+0x12000) || !TcUndo_Remember(b.pool,b.bytes) || !TcRigid_Apply(&b,rigidTrace[0],bytes))return 0;
    }
    if(!TcRigid_Capture(&b,rigidCurrent,sizeof(rigidCurrent),&bytes)){fprintf(stderr,"checkpoint rigid: invalid local state step=%u\n",index);return 0;}
    if(input){
        if((!Port_CheckpointBoundaryOnly() || index==0) && (rd(rigidTrace[index]+8)!=bytes || memcmp(rigidCurrent,rigidTrace[index],bytes))){
            for(i=0;i<bytes && rigidCurrent[i]==rigidTrace[index][i];i++){}fprintf(stderr,"checkpoint rigid: FAIL step=%u byte=%u\n",index,i);return 0;
        }
    }else {memcpy(rigidTrace[index],rigidCurrent,bytes);if(index==0 && !TcLiveCapture_Store(3,rigidCurrent,bytes))return 0;}
    if(index==9){
        if(!input){int ok;wr(header+8,bytes);f=fopen(path,"wb");if(!f)return 0;ok=fwrite(header,1,24,f)==24;for(i=0;i<10 && ok;i++)ok=rd(rigidTrace[i]+8)==bytes && fwrite(rigidTrace[i],1,bytes,f)==bytes;if(fclose(f))ok=0;if(!ok)return 0;}
        fprintf(stderr,"checkpoint rigid: %s PASS snapshots=10; physics continuation and pool state match\n",input?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT");
    }
    return 1;
}

int Port_CheckpointRigidContinuation(unsigned tick,unsigned pool){
 TcRigidBinding b;size_t bytes;if(!pool)return 0;b=(TcRigidBinding){Port_Ptr(pool),TC_RIGID_NATIVE_BYTES,pool};
 return TcRigid_Capture(&b,rigidCurrent,sizeof(rigidCurrent),&bytes) && TcContinuation_Record(3,tick,rigidCurrent,bytes);
}
