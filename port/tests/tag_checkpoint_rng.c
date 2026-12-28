#include "../include/tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
/* Link the game's actual MT and libc generators; no replacement algorithm. */
uint32_t gRandState[624],gRandMag01[2]={0,0x9908b0df};
int gRandIndex=625;
extern unsigned long long gPortRandNext;
extern void Rand_Seed(uint32_t),Port_Srand(unsigned);
extern uint32_t Rand_Next(void);
extern int Port_Rand(void);
void ND_Rng(int a,unsigned long long b,unsigned long long c,unsigned long long d,unsigned e) {
    (void)a;(void)b;(void)c;(void)d;(void)e;
}
int main(int argc,char **argv) {
    TcRng state={0},restored={0},before;unsigned i,n;
    unsigned char packet[TC_RNG_BYTES],bad[TC_RNG_BYTES],again[TC_RNG_BYTES];
    uint32_t sequence[1300][2];uint64_t hash=UINT64_C(14695981039346656037);
    if(argc==2) {
        FILE *file=fopen(argv[1],"rb");assert(file);
        assert(fread(packet,1,sizeof(packet),file)==sizeof(packet));assert(fgetc(file)==EOF);fclose(file);
        assert(TcRng_Decode(packet,sizeof(packet),&restored));
        assert(TcRng_Encode(&restored,again,sizeof(again)) && !memcmp(packet,again,sizeof(packet)));
        puts("PASS captured RNG state decoded and re-encoded exactly; game memory not imported");return 0;
    }
    assert(argc==1);
    Rand_Seed(123456);Port_Srand(987654);
    for(i=0;i<711;i++){Rand_Next();Port_Rand();}
    memcpy(state.mt,gRandState,sizeof(state.mt));state.index=(uint32_t)gRandIndex;
    state.libc=gPortRandNext;state.vu0=0x3f923456;state.scene=150888;
    assert(TcRng_Encode(&state,packet,sizeof(packet)));
    for(i=0;i<1300;i++){sequence[i][0]=Rand_Next();sequence[i][1]=(uint32_t)Port_Rand();}
    assert(TcRng_Decode(packet,sizeof(packet),&restored));
    assert(TcRng_Encode(&restored,again,sizeof(again)) && !memcmp(packet,again,sizeof(packet)));
    memcpy(gRandState,restored.mt,sizeof(restored.mt));gRandIndex=(int)restored.index;gPortRandNext=restored.libc;
    for(i=0;i<1300;i++){assert(sequence[i][0]==Rand_Next());assert(sequence[i][1]==(uint32_t)Port_Rand());}
    before=restored;
    for(n=0;n<TC_RNG_BYTES;n++) {
        assert(!TcRng_Decode(packet,n,&restored));assert(!memcmp(&before,&restored,sizeof(before)));
    }
    for(i=0;i<5;i++) {
        memcpy(bad,packet,sizeof(bad));
        if(i==0)bad[0]^=1;
        if(i==1)bad[8]=1;
        if(i==2){bad[12]=255;bad[13]=255;}
        if(i==3)bad[31]=0x7f;
        if(i==4){bad[24]=255;bad[25]=255;bad[26]=255;bad[27]=255;}
        assert(!TcRng_Decode(bad,sizeof(bad),&restored));assert(!memcmp(&before,&restored,sizeof(before)));
    }
    restored.scene=150889;assert(!TcRng_Encode(&restored,packet,sizeof(packet)));
    for(i=0;i<TC_RNG_BYTES;i++)hash=(hash^again[i])*UINT64_C(1099511628211);
    printf("PASS portable RNG section: actual MT/libc resume through multiple refills; invalid input preserves output; wire=%016llx\n",(unsigned long long)hash);
    return 0;
}
