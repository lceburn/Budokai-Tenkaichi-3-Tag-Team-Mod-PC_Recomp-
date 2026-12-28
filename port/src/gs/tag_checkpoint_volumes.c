#include "../../include/tag_checkpoint_volumes.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int finiteWords(const uint32_t *p,unsigned n){unsigned i;for(i=0;i<n;i++)if((p[i]&0x7f800000u)==0x7f800000u)return 0;return 1;}
/* Known OBB floats: xyz of centre/extents/axes; complete matrix, local corners
   and transformed corners. Five unused vector-w lanes are preserved locally. */
static unsigned obbOffset(unsigned i){if(i<15)return (i/3)*16+(i%3)*4;return 0x50+(i-15)*4;}
static void readObb(uint32_t *v,const unsigned char *p){unsigned i;for(i=0;i<TC_VOL_OBB_WORDS;i++)v[i]=rd(p+obbOffset(i));}
static void writeObb(unsigned char *p,const uint32_t *v){unsigned i;for(i=0;i<TC_VOL_OBB_WORDS;i++)wr(p+obbOffset(i),v[i]);}
static size_t measured(const TcVolumes *s){return 104+(size_t)s->count*412+(size_t)s->spheres*24+(size_t)s->boxes*380;}
static int valid(const TcVolumes *s){unsigned i;if(!s || s->count>TC_VOL_PARTS || s->spheres>19 || s->boxes>19 || s->spheres+s->boxes>19 || !finiteWords(s->bounds,18))return 0;
 for(i=0;i<s->count;i++)if(s->part[i].node>=169 || !!(s->part[i].flags&1)!=(i+1==s->count) || !finiteWords(s->part[i].sphere,6) || !finiteWords(s->part[i].obb,95))return 0;
 for(i=0;i<s->spheres;i++)if(!finiteWords(s->sphere[i],6))return 0;
 for(i=0;i<s->boxes;i++)if(!finiteWords(s->obb[i],95))return 0;return 1;}
static int binding(const TcVolumeBinding *b){unsigned i;if(!b || !b->object || !b->work || b->objectBytes<TC_VOL_OBJECT_BYTES || b->workBytes<TC_VOL_WORK_BYTES || b->count>169)return 0;
 for(i=0;i<b->count;i++)if(!b->part[i].data || b->part[i].bytes<TC_VOL_PART_BYTES || b->part[i].node>=169 || rd(b->part[i].data+4)!=b->part[i].node || rd(b->part[i].data)!=b->part[i].flags || !!(b->part[i].flags&1)!=(i+1==b->count))return 0;return 1;}
int TcVolumes_Capture(const TcVolumeBinding *b,TcVolumes *out){TcVolumes s;unsigned i,j;if(!out || !binding(b))return 0;memset(&s,0,sizeof(s));s.count=b->count;s.spheres=rd(b->work+0x2030);s.boxes=rd(b->work+0x2034);if(s.spheres>19 || s.boxes>19 || s.spheres+s.boxes>19)return 0;
 for(i=0;i<12;i++)s.bounds[i]=rd(b->object+0xfc0+i*4);for(i=0;i<6;i++)s.bounds[12+i]=rd(b->work+i*4);
 for(i=0;i<s.count;i++){s.part[i].node=b->part[i].node;s.part[i].flags=b->part[i].flags;for(j=0;j<6;j++)s.part[i].sphere[j]=rd(b->part[i].data+0x20+j*4);readObb(s.part[i].obb,b->part[i].data+0x40);}
 for(i=0;i<s.spheres;i++)for(j=0;j<6;j++)s.sphere[i][j]=rd(b->work+0x20+i*32+j*4);
 for(i=0;i<s.boxes;i++)readObb(s.obb[i],b->work+0x280+i*0x190);
 if(!valid(&s))return 0;*out=s;return 1;}
int TcVolumes_Preflight(const TcVolumes *s,const TcVolumeBinding *b){unsigned i;if(!valid(s) || !binding(b) || s->count!=b->count)return 0;for(i=0;i<s->count;i++)if(s->part[i].node!=b->part[i].node || s->part[i].flags!=b->part[i].flags)return 0;return 1;}
int TcVolumes_Apply(const TcVolumes *s,const TcVolumeBinding *b){unsigned i,j;if(!TcVolumes_Preflight(s,b))return 0;
 for(i=0;i<12;i++)wr(b->object+0xfc0+i*4,s->bounds[i]);for(i=0;i<6;i++)wr(b->work+i*4,s->bounds[12+i]);
 for(i=0;i<s->count;i++){for(j=0;j<6;j++)wr(b->part[i].data+0x20+j*4,s->part[i].sphere[j]);writeObb(b->part[i].data+0x40,s->part[i].obb);}
 for(i=0;i<s->spheres;i++)for(j=0;j<6;j++)wr(b->work+0x20+i*32+j*4,s->sphere[i][j]);for(i=0;i<s->boxes;i++)writeObb(b->work+0x280+i*0x190,s->obb[i]);
 wr(b->work+0x2030,s->spheres);wr(b->work+0x2034,s->boxes);return 1;}
int TcVolumes_Encode(const TcVolumes *s,unsigned char *p,size_t capacity,size_t *written){size_t n,at=32;unsigned i,j;if(!p || !written || !valid(s) || (n=measured(s))>capacity)return 0;memset(p,0,32);memcpy(p,"TCVOL001",8);wr(p+8,n);wr(p+12,s->count);wr(p+16,s->spheres);wr(p+20,s->boxes);
 for(i=0;i<18;i++,at+=4)wr(p+at,s->bounds[i]);
 for(i=0;i<s->count;i++){wr(p+at,s->part[i].node);wr(p+at+4,s->part[i].flags);at+=8;for(j=0;j<6;j++,at+=4)wr(p+at,s->part[i].sphere[j]);for(j=0;j<95;j++,at+=4)wr(p+at,s->part[i].obb[j]);}
 for(i=0;i<s->spheres;i++)for(j=0;j<6;j++,at+=4)wr(p+at,s->sphere[i][j]);for(i=0;i<s->boxes;i++)for(j=0;j<95;j++,at+=4)wr(p+at,s->obb[i][j]);*written=at;return at==n;}
int TcVolumes_Decode(const unsigned char *p,size_t bytes,TcVolumes *out){TcVolumes s;size_t at=32;unsigned i,j;if(!p || !out || bytes<104 || bytes>TC_VOL_PACKET_MAX || memcmp(p,"TCVOL001",8) || rd(p+8)!=bytes || rd(p+24) || rd(p+28))return 0;memset(&s,0,sizeof(s));s.count=rd(p+12);s.spheres=rd(p+16);s.boxes=rd(p+20);if(s.count>169 || s.spheres>19 || s.boxes>19 || s.spheres+s.boxes>19 || measured(&s)!=bytes)return 0;
 for(i=0;i<18;i++,at+=4)s.bounds[i]=rd(p+at);
 for(i=0;i<s.count;i++){s.part[i].node=rd(p+at);s.part[i].flags=rd(p+at+4);at+=8;for(j=0;j<6;j++,at+=4)s.part[i].sphere[j]=rd(p+at);for(j=0;j<95;j++,at+=4)s.part[i].obb[j]=rd(p+at);}
 for(i=0;i<s.spheres;i++)for(j=0;j<6;j++,at+=4)s.sphere[i][j]=rd(p+at);for(i=0;i<s.boxes;i++)for(j=0;j<95;j++,at+=4)s.obb[i][j]=rd(p+at);if(!valid(&s))return 0;*out=s;return 1;}
