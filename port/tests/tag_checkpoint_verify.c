#include "../include/tag_checkpoint_verify.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){TcFeedContext c={1,2,3,4,100,5,3},bad;unsigned char p[64],q[64];uint64_t at,h;unsigned status,i;
 for(i=0;i<4;i++){assert(TcVerify_Encode(&c,121,987,i,p,64));at=h=status=0;assert(TcVerify_Read(p,64,&c,&at,&h,&status));assert(at==121 && h==987 && status==i);}
 assert(!TcVerify_Encode(&c,100,987,0,p,64));assert(!TcVerify_Encode(&c,121,0,0,p,64));assert(!TcVerify_Encode(&c,121,987,4,p,64));assert(!TcVerify_Encode(&c,121,987,0,p,63));
 assert(TcVerify_Encode(&c,121,987,0,p,64));
 for(i=0;i<64;i++){memcpy(q,p,64);if(i<32 || (i>=40 && i<48) || i>=56){q[i]^=128;at=h=status=777;assert(!TcVerify_Read(q,64,&c,&at,&h,&status));assert(at==777 && h==777 && status==777);}}
 bad=c;bad.epoch++;assert(!TcVerify_Read(p,64,&bad,&at,&h,&status));bad=c;bad.serial++;assert(!TcVerify_Read(p,64,&bad,&at,&h,&status));bad=c;bad.snapshot++;assert(!TcVerify_Read(p,64,&bad,&at,&h,&status));
 for(i=0;i<64;i++)assert(!TcVerify_Read(p,i,&c,&at,&h,&status));
 puts("PASS connection-bound verification framing: context, status, bounds, malformed requests, no partial output; state equality is host policy");return 0;}
