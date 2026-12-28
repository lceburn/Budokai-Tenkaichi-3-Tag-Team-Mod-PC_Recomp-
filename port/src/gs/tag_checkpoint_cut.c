#include "../../include/tag_checkpoint_cut.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int valid(const TcCut *s){unsigned i;if(!s || s->word[0]>1 || (s->word[1]>=65536 && s->word[1]!=UINT32_MAX))return 0;
 for(i=2;i<32;i++)if((s->word[i]&0x7f800000u)==0x7f800000u)return 0;
 for(i=32;i<36;i++)if(s->word[i]!=UINT32_MAX && (s->word[i]&0x9fffffffu)>=169)return 0;
 return s->word[36]<=s->word[37] && s->word[37]<=0x7fffffffu && !(s->word[38]&~0x1ffu);}
static int binding(const TcCutBinding *b){return b && b->fighter && b->bytes>=TC_CUT_NATIVE_BYTES;}
int TcCut_Capture(const TcCutBinding *b,TcCut *out){TcCut s;unsigned i;if(!out || !binding(b))return 0;s.word[0]=rd(b->fighter+0x4c0);s.word[1]=rd(b->fighter+0x4c4);for(i=2;i<TC_CUT_WORDS;i++)s.word[i]=rd(b->fighter+0x4d0+(i-2)*4);if(!valid(&s))return 0;*out=s;return 1;}
int TcCut_Apply(const TcCut *s,const TcCutBinding *b){unsigned i;if(!valid(s) || !binding(b))return 0;wr(b->fighter+0x4c0,s->word[0]);wr(b->fighter+0x4c4,s->word[1]);for(i=2;i<TC_CUT_WORDS;i++)wr(b->fighter+0x4d0+(i-2)*4,s->word[i]);return 1;}
int TcCut_Encode(const TcCut *s,unsigned char *p,size_t bytes){unsigned i;if(!p || bytes!=TC_CUT_BYTES || !valid(s))return 0;memset(p,0,32);memcpy(p,"TCCUT001",8);wr(p+8,TC_CUT_BYTES);wr(p+12,TC_CUT_WORDS);for(i=0;i<TC_CUT_WORDS;i++)wr(p+32+i*4,s->word[i]);return 1;}
int TcCut_Decode(const unsigned char *p,size_t bytes,TcCut *out){TcCut s;unsigned i;if(!p || !out || bytes!=TC_CUT_BYTES || memcmp(p,"TCCUT001",8) || rd(p+8)!=TC_CUT_BYTES || rd(p+12)!=TC_CUT_WORDS)return 0;for(i=16;i<32;i++)if(p[i])return 0;for(i=0;i<TC_CUT_WORDS;i++)s.word[i]=rd(p+32+i*4);if(!valid(&s))return 0;*out=s;return 1;}
