#include "../../include/tag_checkpoint_glow.h"
#include <string.h>
#define NONE UINT32_MAX
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static int finiteWords(const unsigned char *p,unsigned bytes){unsigned i;for(i=0;i<bytes;i+=4)if((rd(p+i)&0x7f800000u)==0x7f800000u)return 0;return 1;}
static unsigned bits(unsigned n){unsigned c=0;for(;n;n>>=1)c+=n&1;return c;}
size_t TcGlow_Bytes(unsigned n){return n && n<=TC_GLOW_ACTORS?64+n*(TC_GLOW_WORK+70*TC_GLOW_PART):0;}
static uint32_t slot(uint32_t p,uint32_t base,unsigned max){return !p?NONE:p>=base && (p-base)%0xc0==0 && (p-base)/0xc0<max?(p-base)/0xc0:max;}
static uint32_t address(uint32_t id,uint32_t base){return id==NONE?0:base+id*0xc0;}
int TcGlow_Validate(const unsigned char *p,size_t bytes){
 unsigned n,max,used,mask,i,j,total=0,heads[2];unsigned char seen[TC_GLOW_ACTORS*70]={0};const unsigned char *parts;
 if(!p || bytes<64 || memcmp(p,"TCGL0001",8))return 0;
 n=rd(p+12);if(!TcGlow_Bytes(n) || bytes!=TcGlow_Bytes(n) || rd(p+8)!=bytes)return 0;
 max=n*70;used=rd(p+20);mask=rd(p+32);
 if(rd(p+16)!=max || used>max || (mask>>n) || rd(p+36)!=bits(mask))return 0;
 for(i=40;i<64;i++)if(p[i])return 0;
 for(i=0;i<n;i++){
  const unsigned char *w=p+64+i*TC_GLOW_WORK;
  if(!(mask&(1u<<i))){for(j=0;j<TC_GLOW_WORK;j++)if(w[j])return 0;continue;}
  if((rd(w)&~0x3fu) || (rd(w+4)&~0x3ffu) || rd(w+0xc)>5 || rd(w+0x10)>2 || rd(w+0x14)>9 || rd(w+0x18)>4 || (!rd(w+0x24) || rd(w+0x24)>2) || rd(w+0x28)>31 || rd(w+0x2c)>8 || rd(w+0x30)>max || rd(w+0x34)>2 || rd(w+0x4c)!=i || !finiteWords(w+0x38,0x14) || !finiteWords(w+0x50,0x250))return 0;
 }
 parts=p+64+n*TC_GLOW_WORK;heads[0]=rd(p+24);heads[1]=rd(p+28);
 for(j=0;j<2;j++)for(i=heads[j];i!=NONE;i=rd(parts+i*TC_GLOW_PART+0xb0)){
  const unsigned char *q;
  if(i>=used || seen[i]++)return 0;
  total++;q=parts+i*TC_GLOW_PART;
  if(j && (q[7]>=n || !(mask&(1u<<q[7])) || (rd(q)&~0x1ffu) || q[4]>1 || q[5]>3 || ((rd(q)&0x10) && q[6]>=8) || q[8]>4 || q[9]>1 || q[10]>1 || q[12]>3 || q[13]>9 || q[14]>19 || !finiteWords(q+0x10,0xa0)))return 0;
 }
 if(total!=used)return 0;
 for(i=used*TC_GLOW_PART;i<max*TC_GLOW_PART;i++)if(parts[i])return 0;
 return 1;
}
static int binding(const TcGlowBinding *b){
 return b && TcGlow_Bytes(b->count) && b->manager && b->parts && b->partBase &&
 b->partBase<=UINT32_MAX-b->count*70*0xc0 && rd(b->manager)==b->count && rd(b->manager+4)==b->count*70 && rd(b->manager+8)==b->partBase;
}
int TcGlow_Capture(const TcGlowBinding *b,unsigned char *p,size_t bytes){
 unsigned i,mask=0,used,max;unsigned char *q;
 if(!binding(b) || !p || bytes!=TcGlow_Bytes(b->count))return 0;
 used=rd(b->manager+0x14);max=b->count*70;if(used>max)return 0;
 memset(p,0,bytes);memcpy(p,"TCGL0001",8);wr(p+8,bytes);wr(p+12,b->count);wr(p+16,max);wr(p+20,used);
 wr(p+24,slot(rd(b->manager+0xc),b->partBase,max));wr(p+28,slot(rd(b->manager+0x10),b->partBase,max));wr(p+36,rd(b->manager+0x18));
 for(i=0;i<b->count;i++)if(b->work[i]){mask|=1u<<i;memcpy(p+64+i*TC_GLOW_WORK,b->work[i],TC_GLOW_WORK);}
 wr(p+32,mask);
 q=p+64+b->count*TC_GLOW_WORK;
 for(i=0;i<used;i++){memcpy(q+i*TC_GLOW_PART,b->parts+i*0xc0,0xb0);wr(q+i*TC_GLOW_PART+0xb0,slot(rd(b->parts+i*0xc0+0xb0),b->partBase,max));}
 return TcGlow_Validate(p,bytes);
}
int TcGlow_Preflight(const TcGlowBinding *b,const unsigned char *p,size_t bytes){
 unsigned i,mask=0;
 if(!binding(b) || !TcGlow_Validate(p,bytes) || rd(p+12)!=b->count)return 0;
 for(i=0;i<b->count;i++)if(b->work[i]){
  const unsigned char *w=p+64+i*TC_GLOW_WORK;mask|=1u<<i;
  /* Constructors must bind the same type/texture variant to local handles. */
  if(memcmp(b->work[i]+0x1c,w+0x1c,0x14) || rd(b->work[i]+0x4c)!=i || ((rd(b->work[i])^rd(w))&0x20))return 0;
 }
 if(mask!=rd(p+32))return 0;
 return 1;
}
int TcGlow_Apply(const TcGlowBinding *b,const unsigned char *p,size_t bytes){
 unsigned i,used;const unsigned char *q;
 if(!TcGlow_Preflight(b,p,bytes))return 0;
 used=rd(p+20);q=p+64+b->count*TC_GLOW_WORK;
 for(i=0;i<b->count;i++)if(b->work[i])memcpy(b->work[i],p+64+i*TC_GLOW_WORK,TC_GLOW_WORK);
 for(i=0;i<used;i++){memcpy(b->parts+i*0xc0,q+i*TC_GLOW_PART,0xb0);wr(b->parts+i*0xc0+0xb0,address(rd(q+i*TC_GLOW_PART+0xb0),b->partBase));}
 /* The allocation cursor never returns to these source slots: they are
    still zero from manager initialization. Reusing a receiver with a larger
    old cursor must not leak conditional/unused fields into future quads.
    Preserve native padding, as for allocated records. */
 for(i=used;i<b->count*70;i++)memset(b->parts+i*0xc0,0,0xb4);
 wr(b->manager+0xc,address(rd(p+24),b->partBase));wr(b->manager+0x10,address(rd(p+28),b->partBase));wr(b->manager+0x14,used);wr(b->manager+0x18,rd(p+36));
 return 1;
}

/* Task slots/order and numeric metadata, never callbacks/native links. */
size_t TcGlowFrame_Bytes(unsigned n){size_t b=TcGlow_Bytes(n);return b?32+86*n+b:0;}
int TcGlowFrame_Validate(const unsigned char *p,size_t bytes){
 unsigned n,active,i,j,mask=0,seen=0;const unsigned char *numeric;
 if(!p || bytes<32 || memcmp(p,"TCGF0002",8))return 0;
 n=rd(p+12);active=rd(p+16);
 if(!TcGlowFrame_Bytes(n) || bytes!=TcGlowFrame_Bytes(n) || rd(p+8)!=bytes || active>n || rd(p+20)!=TcGlow_Bytes(n) || rd(p+24) || rd(p+28))return 0;
 numeric=p+32+86*n;if(!TcGlow_Validate(numeric,TcGlow_Bytes(n)) || rd(numeric+12)!=n || rd(numeric+36)!=active)return 0;
 for(i=0;i<n;i++){
  unsigned id=rd(p+32+64*n+4*i),actor;const unsigned char *t;
  if(id>=n || (seen&(1u<<id)))return 0;seen|=1u<<id;t=p+32+64*id;actor=rd(t);
  if(i>=active){if(actor!=NONE)return 0;for(j=4;j<64;j++)if(t[j])return 0;continue;}
  if(actor>=n || (mask&(1u<<actor)) || rd(t+4)>255 || (rd(t+4)&1) || rd(t+8)>255 || rd(t+16)>65535 || rd(t+20)>255 || rd(t+24)>255 || rd(t+28) || !finiteWords(t+32,16))return 0;
  for(j=48;j<64;j++)if(t[j])return 0;mask|=1u<<actor;
 }
 return mask==rd(numeric+32);
}
