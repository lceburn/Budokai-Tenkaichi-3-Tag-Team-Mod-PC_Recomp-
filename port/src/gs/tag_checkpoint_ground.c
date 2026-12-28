#include "../../include/tag_checkpoint_ground.h"
#include <string.h>
/* Current/previous contact word; ground position/normal/flags; polygon flags
   and plane. The polygon's unknown 0x04..0x0f fields are NOT assumed numeric. */
static const unsigned offsets[TC_GROUND_WORDS]={0,4,0x10,0x14,0x18,0x1c,0x20,0x24,0x28,0x2c,0x30,0x40,0x50,0x54,0x58,0x5c};
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int valid(const TcGround *s){unsigned i;if(!s)return 0;for(i=2;i<TC_GROUND_WORDS;i++){if(i==10 || i==11)continue;if((s->word[i]&0x7f800000u)==0x7f800000u)return 0;}return 1;}
static int binding(const TcGroundBinding *b){return b && b->tail && b->bytes>=TC_GROUND_NATIVE_BYTES;}
int TcGround_Capture(const TcGroundBinding *b,TcGround *out){TcGround s;unsigned i;if(!out || !binding(b))return 0;for(i=0;i<TC_GROUND_WORDS;i++)s.word[i]=rd(b->tail+offsets[i]);if(!valid(&s))return 0;*out=s;return 1;}
int TcGround_Apply(const TcGround *s,const TcGroundBinding *b){unsigned i;if(!valid(s) || !binding(b))return 0;for(i=0;i<TC_GROUND_WORDS;i++)wr(b->tail+offsets[i],s->word[i]);return 1;}
int TcGround_Encode(const TcGround *s,unsigned char *p,size_t bytes){unsigned i;if(!p || bytes!=TC_GROUND_BYTES || !valid(s))return 0;memset(p,0,32);memcpy(p,"TCGRND01",8);wr(p+8,TC_GROUND_BYTES);wr(p+12,TC_GROUND_WORDS);for(i=0;i<TC_GROUND_WORDS;i++)wr(p+32+i*4,s->word[i]);return 1;}
int TcGround_Decode(const unsigned char *p,size_t bytes,TcGround *out){TcGround s;unsigned i;if(!p || !out || bytes!=TC_GROUND_BYTES || memcmp(p,"TCGRND01",8) || rd(p+8)!=TC_GROUND_BYTES || rd(p+12)!=TC_GROUND_WORDS)return 0;for(i=16;i<32;i++)if(p[i])return 0;for(i=0;i<TC_GROUND_WORDS;i++)s.word[i]=rd(p+32+i*4);if(!valid(&s))return 0;*out=s;return 1;}
