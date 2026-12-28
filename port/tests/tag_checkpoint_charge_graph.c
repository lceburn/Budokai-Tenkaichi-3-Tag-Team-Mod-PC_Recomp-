#include "../include/tag_checkpoint_charge_graph.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static TcChargeGraph source,decoded,before,bad;
static unsigned char packet[TC_CG_MAX+1],wrong[TC_CG_MAX+1];
static void wr(unsigned char *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=v>>(8*i);}
static void checksum(unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}wr(p+48,h);wr(p+52,h>>32);}
static void fixture(void){unsigned i,j;memset(&source,0,sizeof(source));source.parents=1;source.leaves=3;source.emitters=2;source.parent[0].hash[0]=1;source.parent[0].word[207]=9;source.parent[0].task[0]=254;
 source.parent[0].handle[0]=1;source.parent[0].handle[2]=2;source.parent[0].handle[6]=0x10001;source.parent[0].handle[8]=0x10002;source.parent[0].handle[10]=0x10003;
 for(i=0;i<3;i++){TcChargeLeaf *l=source.leaf+i;l->part=i==0?6:6+2*i;l->kind=i==0?14:16;l->hash[0]=i+1;l->task[0]=254;}
 source.leaf[0].layers=5;for(i=0;i<5;i++)for(j=0;j<20;j++)source.leaf[0].layer[i][j]=j==7?0xffffffffu:0;
 assert(TcChargeGraph_Valid(&source));}
static void reject(const unsigned char *p,size_t n,const TcChargeContext *c){memset(&decoded,0xa5,sizeof(decoded));before=decoded;assert(!TcChargeGraph_Decode(p,n,c,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
int main(int argc,char **argv){TcChargeContext c={{1,2},2,15,{30,0}},other;size_t n,i,j;unsigned char tiny[8];size_t written=987;
 memset(&source,0,sizeof(source));assert(TcChargeGraph_Valid(&source));
 assert(TcChargeGraph_Encode(&source,&c,packet,sizeof(packet),&n) && n==76);
 assert(TcChargeGraph_Decode(packet,n,&c,&decoded) && !memcmp(&source,&decoded,sizeof(source)));
 memcpy(wrong,packet,n);wr(wrong+72,1);checksum(wrong,n);reject(wrong,n,&c);
 bad=source;bad.emitters=1;assert(!TcChargeGraph_Valid(&bad));bad=source;bad.leaves=1;assert(!TcChargeGraph_Valid(&bad));
 /* Detached leaves need an explicit resource-only owner and feature bit.
    They cannot smuggle a native charging task or an emitter into that owner. */
 memset(&source,0,sizeof(source));source.parents=1;source.leaves=1;
 source.parent[0].hash[0]=1;source.parent[0].task[6]=TC_CG_RESOURCE_ONLY;
 source.parent[0].handle[6]=0x10001;source.leaf[0].part=6;source.leaf[0].kind=14;source.leaf[0].hash[0]=2;source.leaf[0].layers=1;
 assert(TcChargeGraph_Valid(&source));assert(TcChargeGraph_Encode(&source,&c,packet,sizeof(packet),&n));
 assert(packet[12]==TC_CG_DETACHED_FEATURE && TcChargeGraph_Decode(packet,n,&c,&decoded) && !memcmp(&source,&decoded,sizeof(source)));
 memcpy(wrong,packet,n);wr(wrong+12,0);checksum(wrong,n);reject(wrong,n,&c);
 memcpy(wrong,packet,n);wr(wrong+12,2);checksum(wrong,n);reject(wrong,n,&c);
 bad=source;bad.parent[0].task[0]=2;assert(!TcChargeGraph_Valid(&bad));
 bad=source;bad.parent[0].word[0]=1;assert(!TcChargeGraph_Valid(&bad));
 bad=source;bad.parent[0].handle[6]=0;assert(!TcChargeGraph_Valid(&bad));
 bad=source;bad.emitters=1;bad.parent[0].handle[0]=1;assert(!TcChargeGraph_Valid(&bad));
 fixture();assert(TcChargeGraph_Encode(&source,&c,packet,sizeof(packet),&n));assert(TcChargeGraph_Decode(packet,n,&c,&decoded));assert(!memcmp(&source,&decoded,sizeof(source)));
 memset(tiny,0xa5,8);assert(!TcChargeGraph_Encode(&source,&c,tiny,8,&written));assert(written==987);for(i=0;i<8;i++)assert(tiny[i]==0xa5);
 for(i=0;i<n;i++)reject(packet,i,&c);memcpy(wrong,packet,n);wrong[n]=0;reject(wrong,n+1,&c);
 for(i=0;i<6;i++){other=c;((uint32_t *)&other)[i]^=1;reject(packet,n,&other);}
 memcpy(wrong,packet,n);wrong[n-1]^=1;reject(wrong,n,&c);
 for(i=0;i<9;i++){
  bad=source;
  if(i==0)bad.parent[0].handle[0]=2;
  if(i==1)bad.leaf[2].parent=1;
  if(i==2)bad.leaf[2].part=6;
  if(i==3)bad.leaf[2].word[64]=0x7fc00001;
  if(i==4)bad.leaf[2].word[79]=1;
  if(i==5)bad.leaf[0].layers=17;
  if(i==6)bad.leaf[2].task[0]=255;
  if(i==7)bad.parent[0].word[116]=1;
  if(i==8)bad.leaf[2].task[6]=0x12345678;
  assert(!TcChargeGraph_Valid(&bad));assert(!TcChargeGraph_Encode(&bad,&c,wrong,sizeof(wrong),&written));
 }
 /* Inner invalidity remains rejected even with a recomputed outer checksum. */
 memcpy(wrong,packet,n);wr(wrong+76+17*4+207*4,0x100);checksum(wrong,n);reject(wrong,n,&c);
 fixture();source.parents=15;source.leaves=92;source.emitters=60;memset(source.parent,0,sizeof(source.parent));memset(source.leaf,0,sizeof(source.leaf));
 for(i=0;i<15;i++){source.parent[i].actor=i;source.parent[i].hash[0]=i+1;source.parent[i].word[207]=1;}
 for(i=0;i<60;i++)source.parent[i%15].handle[40+i/15]=i+1;
 for(i=0;i<92;i++){TcChargeLeaf *l=source.leaf+i;l->parent=i%15;l->part=i/15;l->kind=i<32?14:16;l->hash[0]=i+1;l->layers=i<32?16:0;source.parent[l->parent].handle[l->part]=0x10000u|(i+1);}
 assert(TcChargeGraph_Valid(&source));assert(TcChargeGraph_Encode(&source,&c,packet,sizeof(packet),&n));assert(TcChargeGraph_Decode(packet,n,&c,&decoded));assert(!memcmp(&source,&decoded,sizeof(source)));
 if(argc==2){FILE *f=fopen(argv[1],"wb");assert(f && fwrite(packet,1,n,f)==n && !fclose(f));}
 puts("PASS charged graph codec: linked parents/emitters/sprites/billboards, full format capacity, truncation/context/corruption/inner-graph rejection with unchanged outputs");return 0;}
