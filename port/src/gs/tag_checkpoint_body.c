#include "../../include/tag_checkpoint_body.h"
#include <string.h>
/* Transform through scale, zone, matrix cache flag; both sweep spheres' known
   centre/radius lanes; push, radii, sphere index and teleport flag. No padding,
   part/resource pointers or native sphere addresses are serialized. The two
   secondary-motion tables use matching model topology plus parent indices;
   only their numeric rotation/velocity/phases and local noise state are applied. */
static const struct {unsigned offset,words;} lanes[]={
 {0x950,53},{0xa24,1},{0xa30,1},{0xf60,6},{0xf80,6},{0xfb0,4},{0x1004,2},{0xfa8,1},{0x100c,1}
};
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int valid(const TcBody *s){
 unsigned i;if(!s || s->present>1 || s->cur>2 || s->prev>2)return 0;
 if(s->present && (!s->cur || !s->prev || s->cur==s->prev))return 0;
 if(!s->present && (s->cur || s->prev))return 0;
 if(s->word[53]!=UINT32_MAX && s->word[53]>=65536)return 0;
 if(s->word[54] && s->word[54]!=UINT32_MAX && s->word[54]!=UINT32_MAX-1)return 0;
 for(i=0;i<TC_BODY_WORDS;i++){
  if(i==53 || i==54 || i==73 || i==74)continue;
  if((s->word[i]&0x7f800000u)==0x7f800000u)return 0;
 }
 if(s->word[73]>1 || s->word[74]>1)return 0;
 if(!s->present){for(i=55;i<TC_BODY_WORDS;i++)if(s->word[i])return 0;}
 if(s->chain[0]>16 || s->chain[1]>8)return 0;
 for(i=0;i<24;i++){
  const uint32_t *l=s->chain+2+i*16;unsigned j,n=i<16?s->chain[0]:s->chain[1],index=i<16?i:i-16;
  if(index>=n){for(j=0;j<16;j++)if(l[j])return 0;continue;}
  if((l[0]&255)>=(i<16?16:8) || ((l[0]>>8)&255)>=169 || (l[1]!=UINT32_MAX && l[1]>=index))return 0;
  for(j=2;j<16;j++)if((l[j]&0x7f800000u)==0x7f800000u)return 0;
 }
 for(i=386;i<396;i++)if((s->chain[i]&0x7f800000u)==0x7f800000u)return 0;
 if(s->chain[396]>1)return 0;
 return 1;
}
static int binding(const TcBodyBinding *b){return b && b->object && b->bytes>=TC_BODY_NATIVE_BYTES && (!b->address || b->address<=UINT32_MAX-TC_BODY_NATIVE_BYTES);}
static unsigned selector(const TcBodyBinding *b,unsigned offset){
 uint32_t p=rd(b->object+offset);if(!p)return 0;
 if(b->address && p==b->address+0xf60)return 1;
 if(b->address && p==b->address+0xf80)return 2;
 return 3;
}
int TcBody_Capture(const TcBodyBinding *b,TcBody *out){
 TcBody s;unsigned i,j,n=0;if(!out || !binding(b))return 0;memset(&s,0,sizeof(s));s.present=rd(b->object+0xf50)!=0;
 s.cur=selector(b,0xfa0);s.prev=selector(b,0xfa4);
 for(i=0;i<sizeof(lanes)/sizeof(lanes[0]);i++)for(j=0;j<lanes[i].words;j++,n++)if(i<3 || s.present)s.word[n]=rd(b->object+lanes[i].offset+4*j);
 s.chain[0]=rd(b->object+0x1410);s.chain[1]=rd(b->object+0x1620);
 if(s.chain[0]>16 || s.chain[1]>8)return 0;
 for(i=0;i<24;i++){
  unsigned index=i<16?i:i-16,base=i<16?0x1010:0x1420,count=i<16?s.chain[0]:s.chain[1];const unsigned char *l=b->object+base+index*64;uint32_t *d=s.chain+2+i*16,parent;
  if(index>=count)continue;if(!b->address)return 0;
  d[0]=rd(l+32);parent=rd(l+36);d[1]=UINT32_MAX;
  if(parent){uint32_t first=b->address+base;if(parent<first || (parent-first)%64 || (parent-first)/64>=index)return 0;d[1]=(parent-first)/64;}
  for(j=0;j<8;j++)d[2+j]=rd(l+j*4);for(j=0;j<6;j++)d[10+j]=rd(l+40+j*4);
 }
 for(i=0;i<11;i++)s.chain[386+i]=rd(b->object+0x1630+i*4);
 if(n!=TC_BODY_WORDS || !valid(&s))return 0;*out=s;return 1;
}
int TcBody_Apply(const TcBody *s,const TcBodyBinding *b){
 TcBody local;unsigned i,j,n=0;if(!valid(s) || !TcBody_Capture(b,&local) || s->present!=local.present || (s->present && !b->address))return 0;
 for(i=0;i<24;i++)if(s->chain[0]!=local.chain[0] || s->chain[1]!=local.chain[1] || s->chain[2+i*16]!=local.chain[2+i*16] || s->chain[3+i*16]!=local.chain[3+i*16])return 0;
 for(i=0;i<sizeof(lanes)/sizeof(lanes[0]);i++)for(j=0;j<lanes[i].words;j++,n++)if(i<3 || s->present)wr(b->object+lanes[i].offset+4*j,s->word[n]);
 for(i=0;i<24;i++){
  unsigned index=i<16?i:i-16,count=i<16?s->chain[0]:s->chain[1],base=i<16?0x1010:0x1420;unsigned char *l=b->object+base+index*64;const uint32_t *d=s->chain+2+i*16;
  if(index>=count)continue;for(j=0;j<8;j++)wr(l+j*4,d[2+j]);for(j=0;j<6;j++)wr(l+40+j*4,d[10+j]);
 }
 for(i=0;i<11;i++)wr(b->object+0x1630+i*4,s->chain[386+i]);
 if(s->present){wr(b->object+0xfa0,b->address+0xf60+(s->cur-1)*0x20);wr(b->object+0xfa4,b->address+0xf60+(s->prev-1)*0x20);}return 1;
}
int TcBody_Encode(const TcBody *s,unsigned char *p,size_t bytes){unsigned i;if(!p || bytes!=TC_BODY_BYTES || !valid(s))return 0;memset(p,0,32);memcpy(p,"TCBODY02",8);wr(p+8,TC_BODY_BYTES);wr(p+12,s->present);wr(p+16,s->cur);wr(p+20,s->prev);wr(p+24,TC_BODY_WORDS+TC_BODY_CHAIN_WORDS);for(i=0;i<TC_BODY_WORDS;i++)wr(p+32+4*i,s->word[i]);for(i=0;i<TC_BODY_CHAIN_WORDS;i++)wr(p+32+4*(TC_BODY_WORDS+i),s->chain[i]);return 1;}
int TcBody_Decode(const unsigned char *p,size_t bytes,TcBody *out){TcBody s;unsigned i;if(!p || !out || bytes!=TC_BODY_BYTES || memcmp(p,"TCBODY02",8) || rd(p+8)!=TC_BODY_BYTES || rd(p+24)!=TC_BODY_WORDS+TC_BODY_CHAIN_WORDS || rd(p+28))return 0;memset(&s,0,sizeof(s));s.present=rd(p+12);s.cur=rd(p+16);s.prev=rd(p+20);for(i=0;i<TC_BODY_WORDS;i++)s.word[i]=rd(p+32+4*i);for(i=0;i<TC_BODY_CHAIN_WORDS;i++)s.chain[i]=rd(p+32+4*(TC_BODY_WORDS+i));if(!valid(&s))return 0;*out=s;return 1;}
