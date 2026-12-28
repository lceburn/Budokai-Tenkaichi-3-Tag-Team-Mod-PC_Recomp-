#include "../../include/tag_checkpoint_control.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int held(uint32_t x){return x==UINT32_MAX || x<=30001;}
int TcControl_Valid(const TcControl *s){
 unsigned i,j,k;if(!s || !s->count || s->count>15 || s->cpuTick>INT32_MAX-512 || !s->cpuRandom || s->fighterFrame>0x3fffffff || s->fighterRandom>=150889 || (s->staggerCycles>>(2*s->count)))return 0;
 for(i=0;i<s->count;i++){
  const uint32_t *r=s->row[i];uint32_t d=r[11];
  if(r[0]!=i || r[1]>=65536 || r[2]>=16 || r[3]>=5 || r[4]>INT32_MAX || r[5]>=s->count || r[6]>1 || !held(r[7]) || !held(r[8]) || r[9]>1 || r[10]>2 || (d && d!=0x100000 && d!=0x200000 && d!=0x400000 && d!=0x800000) || r[12]>3 || (r[13]!=UINT32_MAX && r[13]>=s->count) || (r[14]!=UINT32_MAX && r[14]!=UINT32_MAX-1 && r[14]>=s->count) || r[15]>15)return 0;
 }
 for(i=s->count;i<15;i++)for(j=0;j<16;j++)if(s->row[i][j])return 0;
 for(i=0;i<s->count;i++){
  const uint32_t *d=s->decision[i];if(d[0]>1 || d[1]>s->cpuTick || d[2]>s->cpuTick+15 || d[3]>s->cpuTick+247 || (d[4]!=UINT32_MAX && d[4]>=s->count))return 0;
 }
 for(i=s->count;i<15;i++)for(j=0;j<5;j++)if(s->decision[i][j])return 0;
 for(i=0;i<15;i++)for(j=0;j<15;j++)for(k=0;k<2;k++){
  uint32_t v=s->threat[i][j][k];if(i>=s->count || j>=s->count){if(v)return 0;}else if(v>(k?32000:s->cpuTick))return 0;
 }
 return 1;
}
int TcControl_Encode(const TcControl *s,const TcCombinedContext *c,unsigned char *p,size_t cap,size_t *written){
 size_t n,at;unsigned i,j,k;uint64_t h;if(!TcControl_Valid(s) || !c || c->actors!=s->count || c->tick!=30 || !p || !written || cap<(n=64+s->count*64+8+s->count*20+s->count*s->count*8))return 0;
 memset(p,0,n);memcpy(p,"TCCTRL03",8);wr(p+8,n);wr(p+12,s->count);wr(p+16,c->build);wr(p+20,c->build>>32);wr(p+24,c->stage);wr(p+28,c->tick);wr(p+32,16);wr(p+36,s->fighterFrame);wr(p+40,s->fighterRandom);wr(p+44,s->staggerCycles);
 for(i=0;i<s->count;i++)for(j=0;j<16;j++)wr(p+64+i*64+j*4,s->row[i][j]);
 at=64+s->count*64;wr(p+at,s->cpuTick);wr(p+at+4,s->cpuRandom);at+=8;
 for(i=0;i<s->count;i++)for(j=0;j<5;j++,at+=4)wr(p+at,s->decision[i][j]);
 for(i=0;i<s->count;i++)for(j=0;j<s->count;j++)for(k=0;k<2;k++,at+=4)wr(p+at,s->threat[i][j][k]);h=sum(p,n);wr(p+48,h);wr(p+52,h>>32);*written=n;return 1;
}
int TcControl_Decode(const unsigned char *p,size_t n,const TcCombinedContext *c,TcControl *out){
 TcControl s;unsigned i,j,k;size_t at;uint64_t h;if(!p || !c || !out || n<64 || n>TC_CONTROL_BYTES || memcmp(p,"TCCTRL03",8) || rd(p+8)!=n || rd(p+12)!=c->actors || !c->actors || c->actors>15 || n!=64+c->actors*64+8+c->actors*20+c->actors*c->actors*8 || rd(p+16)!=(uint32_t)c->build || rd(p+20)!=(uint32_t)(c->build>>32) || rd(p+24)!=c->stage || rd(p+28)!=c->tick || c->tick!=30 || rd(p+32)!=16)return 0;
 for(i=56;i<64;i++)if(p[i])return 0;h=sum(p,n);if(rd(p+48)!=(uint32_t)h || rd(p+52)!=(uint32_t)(h>>32))return 0;
 memset(&s,0,sizeof(s));s.count=c->actors;s.fighterFrame=rd(p+36);s.fighterRandom=rd(p+40);s.staggerCycles=rd(p+44);for(i=0;i<s.count;i++)for(j=0;j<16;j++)s.row[i][j]=rd(p+64+i*64+j*4);
 at=64+s.count*64;s.cpuTick=rd(p+at);s.cpuRandom=rd(p+at+4);at+=8;
 for(i=0;i<s.count;i++)for(j=0;j<5;j++,at+=4)s.decision[i][j]=rd(p+at);
 for(i=0;i<s.count;i++)for(j=0;j<s.count;j++)for(k=0;k<2;k++,at+=4)s.threat[i][j][k]=rd(p+at);
 if(!TcControl_Valid(&s))return 0;*out=s;return 1;
}
