#include "../../include/tag_checkpoint_look.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int valid(const TcLook *s){unsigned i;if(!s)return 0;for(i=0;i<TC_LOOK_WORDS;i++){if(i>=9 && i<12){if(s->word[i]>1)return 0;}else if((s->word[i]&0x7f800000u)==0x7f800000u)return 0;}return 1;}
static int binding(const TcLookBinding *b){return b && b->fighter && b->object && b->fighterBytes>=TC_LOOK_FIGHTER_BYTES && b->objectBytes>=TC_LOOK_OBJECT_BYTES;}
int TcLook_Capture(const TcLookBinding *b,TcLook *out){TcLook s;unsigned i;if(!out || !binding(b))return 0;for(i=0;i<12;i++)s.word[i]=rd(b->fighter+0x15a0+i*4);for(i=0;i<14;i++)s.word[12+i]=rd(b->object+0xd20+i*4);if(!valid(&s))return 0;*out=s;return 1;}
int TcLook_Apply(const TcLook *s,const TcLookBinding *b){unsigned i;if(!valid(s) || !binding(b))return 0;for(i=0;i<12;i++)wr(b->fighter+0x15a0+i*4,s->word[i]);for(i=0;i<14;i++)wr(b->object+0xd20+i*4,s->word[12+i]);return 1;}
int TcLook_Encode(const TcLook *s,unsigned char *p,size_t bytes){unsigned i;if(!p || bytes!=TC_LOOK_BYTES || !valid(s))return 0;memset(p,0,32);memcpy(p,"TCLOOK01",8);wr(p+8,TC_LOOK_BYTES);wr(p+12,TC_LOOK_WORDS);for(i=0;i<TC_LOOK_WORDS;i++)wr(p+32+i*4,s->word[i]);return 1;}
int TcLook_Decode(const unsigned char *p,size_t bytes,TcLook *out){TcLook s;unsigned i;if(!p || !out || bytes!=TC_LOOK_BYTES || memcmp(p,"TCLOOK01",8) || rd(p+8)!=TC_LOOK_BYTES || rd(p+12)!=TC_LOOK_WORDS)return 0;for(i=16;i<32;i++)if(p[i])return 0;for(i=0;i<TC_LOOK_WORDS;i++)s.word[i]=rd(p+32+i*4);if(!valid(&s))return 0;*out=s;return 1;}
