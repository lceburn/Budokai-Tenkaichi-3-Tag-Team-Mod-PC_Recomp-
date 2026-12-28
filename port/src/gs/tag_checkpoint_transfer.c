#include "../../include/tag_checkpoint_transfer.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t r64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=n>>(8*i);}
static void w64(unsigned char *p,uint64_t n){wr(p,n);wr(p+4,n>>32);}
uint64_t TcTransfer_Hash(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int valid(const TcTransferInfo *c){return c && (!c->sourceTick || (c->sourceTick>=31 && c->sourceTick<=UINT32_MAX-4096 && c->boundary<=UINT32_MAX-4096)) && c->build && c->data && c->epoch && c->serial && c->boundary<UINT64_MAX-601 && c->mask && !(c->mask>>10) && c->snapshotBytes>=280 && c->snapshotBytes<=TC_WIRE_SNAPSHOT_MAX && c->tailBytes>=276 && c->tailBytes<=TC_WIRE_TAIL_MAX && !((c->tailBytes-96)%180);}
int TcTransfer_Begin(const TcTransferInfo *c,unsigned char *p,size_t cap){
 if(!p || cap<TC_WIRE_HEADER || !valid(c))return 0;
 memset(p,0,TC_WIRE_HEADER);memcpy(p,c->sourceTick?"TCWIRE02":"TCWIRE01",8);wr(p+8,TC_WIRE_HEADER);wr(p+12,c->mask);
 w64(p+16,c->build);w64(p+24,c->data);w64(p+32,c->epoch);w64(p+40,c->serial);w64(p+48,c->boundary);w64(p+56,c->snapshotHash);w64(p+64,c->tailHash);wr(p+72,c->snapshotBytes);wr(p+76,c->tailBytes);wr(p+80,c->sourceTick);w64(p+88,TcTransfer_Hash(p,88));return 1;
}
int TcTransfer_Chunk(uint64_t serial,unsigned kind,unsigned offset,const unsigned char *data,unsigned bytes,unsigned char *p,size_t cap,size_t *written){
 if(!serial || kind>1 || !data || !p || !written || !bytes || bytes>TC_WIRE_PAYLOAD || cap<TC_WIRE_CHUNK_HEADER+(size_t)bytes || offset>UINT32_MAX-bytes)return 0;
 w64(p,serial);wr(p+8,kind);wr(p+12,offset);wr(p+16,bytes);wr(p+20,0);memcpy(p+24,data,bytes);*written=24+bytes;return 1;
}
int TcTransfer_End(const TcTransferInfo *c,unsigned char *p,size_t cap){unsigned char b[TC_WIRE_HEADER];if(!p || cap<16 || !TcTransfer_Begin(c,b,sizeof(b)))return 0;w64(p,c->serial);w64(p+8,r64(b+88));return 1;}
int TcTransfer_Init(TcTransferRx *r,uint64_t build,uint64_t data,uint64_t epoch,unsigned char *snapshot,size_t sc,unsigned char *tail,size_t tc){
 if(!r || !build || !data || !epoch || !snapshot || !tail || sc<280 || tc<276)return 0;
 memset(r,0,sizeof(*r));r->build=build;r->data=data;r->epoch=epoch;r->snapshot=snapshot;r->tail=tail;r->snapshotCapacity=sc;r->tailCapacity=tc;return 1;
}
void TcTransfer_Abort(TcTransferRx *r){if(r){r->state=0;r->snapshotUsed=r->tailUsed=0;memset(&r->info,0,sizeof(r->info));}}
int TcTransfer_Receive(TcTransferRx *r,int type,const unsigned char *p,size_t bytes){
 if(!r || !p)return 0;
 if(type==TC_WIRE_BEGIN){TcTransferInfo c;
  if(r->state || bytes!=TC_WIRE_HEADER || (memcmp(p,"TCWIRE01",8) && memcmp(p,"TCWIRE02",8)) || rd(p+8)!=TC_WIRE_HEADER || rd(p+84) || (!memcmp(p,"TCWIRE01",8)?rd(p+80)!=0:rd(p+80)==0) || r64(p+88)!=TcTransfer_Hash(p,88))return 0;
  memset(&c,0,sizeof(c));c.mask=rd(p+12);c.build=r64(p+16);c.data=r64(p+24);c.epoch=r64(p+32);c.serial=r64(p+40);c.boundary=r64(p+48);c.snapshotHash=r64(p+56);c.tailHash=r64(p+64);c.snapshotBytes=rd(p+72);c.tailBytes=rd(p+76);c.sourceTick=rd(p+80);
  if(!valid(&c) || c.build!=r->build || c.data!=r->data || c.epoch!=r->epoch || c.serial<=r->lastSerial || c.snapshotBytes>r->snapshotCapacity || c.tailBytes>r->tailCapacity)return 0;
  r->info=c;r->lastSerial=c.serial;r->snapshotUsed=r->tailUsed=0;r->state=1;return 1;
 }
 if(r->state!=1)return 0;
 if(type==TC_WIRE_CHUNK){unsigned kind,offset,n,used,total;unsigned char *dst;
  if(bytes<TC_WIRE_CHUNK_HEADER || r64(p)!=r->info.serial || r64(p)==0 || rd(p+20))return 0;
  kind=rd(p+8);offset=rd(p+12);n=rd(p+16);if(kind>1 || !n || n>TC_WIRE_PAYLOAD || bytes!=TC_WIRE_CHUNK_HEADER+(size_t)n)return 0;
  if(kind && r->snapshotUsed!=r->info.snapshotBytes)return 0;
  used=kind?r->tailUsed:r->snapshotUsed;total=kind?r->info.tailBytes:r->info.snapshotBytes;dst=kind?r->tail:r->snapshot;
  if(offset!=used || used>total || n>total-used)return 0;
  memcpy(dst+used,p+24,n);if(kind)r->tailUsed+=n;else r->snapshotUsed+=n;return 1;
 }
 if(type==TC_WIRE_END){unsigned char end[16];
  if(bytes!=16 || !TcTransfer_End(&r->info,end,sizeof(end)) || memcmp(p,end,16) || r->snapshotUsed!=r->info.snapshotBytes || r->tailUsed!=r->info.tailBytes || TcTransfer_Hash(r->snapshot,r->snapshotUsed)!=r->info.snapshotHash || TcTransfer_Hash(r->tail,r->tailUsed)!=r->info.tailHash)return 0;
  r->state=2;return 1;
 }
 return 0;
}
