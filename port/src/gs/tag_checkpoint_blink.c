#include "../../include/tag_checkpoint_blink.h"
#include <string.h>
#define EYE_MASK 0x0c000000u
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int valid(const TcBlink *s){unsigned i;if(!s || s->present>1 || s->flags>3 || (s->eyeMask&~EYE_MASK))return 0;
 if(!s->present){if(s->flags)return 0;for(i=0;i<4;i++)if(s->word[i])return 0;return 1;}
 return (s->word[0]<=100000 || s->word[0]==UINT32_MAX) && s->word[1]<=5 && s->word[2]<65536 && s->word[3]<65536;}
static int binding(const TcBlinkBinding *b){return b && b->object && b->objectBytes>=TC_BLINK_OBJECT_BYTES && (!b->face || b->faceBytes>=TC_BLINK_FACE_BYTES);}
int TcBlink_Capture(const TcBlinkBinding *b,TcBlink *out){TcBlink s;unsigned i;if(!out || !binding(b))return 0;memset(&s,0,sizeof(s));s.present=b->face!=NULL;s.eyeMask=rd(b->object+0xa40)&EYE_MASK;if(s.present){s.flags=rd(b->face+4);for(i=0;i<4;i++)s.word[i]=rd(b->face+8+i*4);}if(!valid(&s))return 0;*out=s;return 1;}
int TcBlink_Apply(const TcBlink *s,const TcBlinkBinding *b){unsigned i;if(!valid(s) || !binding(b) || s->present!=(b->face!=NULL) || (s->present && s->flags!=rd(b->face+4)))return 0;wr(b->object+0xa40,(rd(b->object+0xa40)&~EYE_MASK)|s->eyeMask);if(s->present)for(i=0;i<4;i++)wr(b->face+8+i*4,s->word[i]);return 1;}
int TcBlink_Encode(const TcBlink *s,unsigned char *p,size_t bytes){unsigned i;if(!p || bytes!=TC_BLINK_BYTES || !valid(s))return 0;memset(p,0,32);memcpy(p,"TCBLNK01",8);wr(p+8,TC_BLINK_BYTES);wr(p+12,s->present);wr(p+16,s->flags);wr(p+20,s->eyeMask);wr(p+24,4);for(i=0;i<4;i++)wr(p+32+i*4,s->word[i]);return 1;}
int TcBlink_Decode(const unsigned char *p,size_t bytes,TcBlink *out){TcBlink s;unsigned i;if(!p || !out || bytes!=TC_BLINK_BYTES || memcmp(p,"TCBLNK01",8) || rd(p+8)!=TC_BLINK_BYTES || rd(p+24)!=4 || rd(p+28))return 0;s.present=rd(p+12);s.flags=rd(p+16);s.eyeMask=rd(p+20);for(i=0;i<4;i++)s.word[i]=rd(p+32+i*4);if(!valid(&s))return 0;*out=s;return 1;}
