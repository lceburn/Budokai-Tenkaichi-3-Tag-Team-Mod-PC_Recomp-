#include "../include/tag_checkpoint_input_tail.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static LhHistory history;static unsigned char packet[TC_TAIL_MAX],bad[TC_TAIL_MAX],input[LH_FRAME_BYTES],actual[LH_FRAME_BYTES];
static void put(unsigned char *p,uint64_t value){unsigned i;for(i=0;i<8;i++)p[i]=(unsigned char)(value>>(8*i));}
static void refresh(unsigned char *p,size_t bytes){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<bytes;i++)if(i<80 || i>=88){h^=p[i];h*=UINT64_C(1099511628211);}put(p+80,h);}
static void pattern(unsigned n){unsigned i;for(i=0;i<LH_FRAME_BYTES;i++)input[i]=(unsigned char)(n+i*17);}
int main(void){TcTailContext c={1,2,3,400,5,3},wrong;size_t bytes;unsigned i,n=99;
 assert(Lh_Init(&history,3,401));for(i=401;i<=1000;i++){pattern(i);assert(Lh_Append(&history,3,i,input,sizeof(input)));}
 assert(TcTail_Encode(&history,&c,600,packet,sizeof(packet),&bytes) && bytes==TC_TAIL_MAX && TcTail_Inspect(packet,bytes,&c,&n) && n==600);
 for(i=401;i<=1000;i++){pattern(i);assert(TcTail_Read(packet,bytes,&c,i,actual,sizeof(actual)) && !memcmp(input,actual,sizeof(actual)));}
 memset(actual,0xa5,sizeof(actual));assert(!TcTail_Read(packet,bytes,&c,400,actual,sizeof(actual)));assert(!TcTail_Read(packet,bytes,&c,1001,actual,sizeof(actual)));for(i=0;i<sizeof(actual);i++)assert(actual[i]==0xa5);
 wrong=c;wrong.epoch++;n=99;assert(!TcTail_Inspect(packet,bytes,&wrong,&n) && n==99);wrong=c;wrong.snapshot++;assert(!TcTail_Inspect(packet,bytes,&wrong,&n));wrong=c;wrong.boundary++;assert(!TcTail_Inspect(packet,bytes,&wrong,&n));
 wrong=c;wrong.build++;assert(!TcTail_Inspect(packet,bytes,&wrong,&n));wrong=c;wrong.data++;assert(!TcTail_Inspect(packet,bytes,&wrong,&n));wrong=c;wrong.mask^=4;assert(!TcTail_Inspect(packet,bytes,&wrong,&n));
 memcpy(bad,packet,bytes);put(bad+64,c.boundary+2);refresh(bad,bytes);assert(!TcTail_Inspect(bad,bytes,&c,&n));
 memcpy(bad,packet,bytes);put(bad+72,c.boundary+600);refresh(bad,bytes);assert(!TcTail_Inspect(bad,bytes,&c,&n));
 memcpy(bad,packet,bytes);put(bad+88,1);refresh(bad,bytes);assert(!TcTail_Inspect(bad,bytes,&c,&n));
 assert(!TcTail_Read(packet,bytes,&c,401,actual,LH_FRAME_BYTES-1));
 memcpy(bad,packet,bytes);bad[bytes-1]^=1;assert(!TcTail_Inspect(bad,bytes,&c,&n));assert(!TcTail_Inspect(packet,bytes-1,&c,&n));
 assert(!TcTail_Encode(&history,&c,0,packet,sizeof(packet),&bytes));assert(!TcTail_Encode(&history,&c,601,packet,sizeof(packet),&bytes));
 pattern(1001);assert(Lh_Append(&history,3,1001,input,sizeof(input)));assert(!TcTail_Encode(&history,&c,600,packet,sizeof(packet),&bytes));
 puts("PASS confirmed input-tail codec: all ten rows, bounded batches/window, frame/snapshot/epoch binding, atomic read rejection, corruption/truncation and expired checkpoint");return 0;}
