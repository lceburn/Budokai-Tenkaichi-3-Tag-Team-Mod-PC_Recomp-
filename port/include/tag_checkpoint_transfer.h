#ifndef TAG_CHECKPOINT_TRANSFER_H
#define TAG_CHECKPOINT_TRANSFER_H
#include <stddef.h>
#include <stdint.h>
enum {TC_WIRE_BEGIN=1,TC_WIRE_CHUNK=2,TC_WIRE_END=3,TC_WIRE_HEADER=96,
 TC_WIRE_CHUNK_HEADER=24,TC_WIRE_PAYLOAD=3072,TC_WIRE_PACKET=3096,
 TC_WIRE_SNAPSHOT_MAX=8*1024*1024,TC_WIRE_TAIL_MAX=96+600*180};
typedef struct TcTransferInfo {
 uint64_t build,data,epoch,serial,boundary,snapshotHash,tailHash;
 uint32_t mask,snapshotBytes,tailBytes,sourceTick;
} TcTransferInfo;
typedef struct TcTransferRx {
 uint64_t build,data,epoch,lastSerial;
 unsigned char *snapshot,*tail;size_t snapshotCapacity,tailCapacity;
 TcTransferInfo info;uint32_t snapshotUsed,tailUsed;int state;
} TcTransferRx;
/* Room connection owns the buffers and receiver. Reinitialize only for a NEW
   connection/epoch, never to accept a replay on the same connection. This layer
   checks bounds/order/integrity, not authentication or the typed battle schema.
   state 2 means transferred; caller MUST preflight both schemas before ACK/apply.
   No function applies battle state or admits a player. */
/* Optional v2 source clock. Zero preserves the exact v1 wire format.
   The clock advances once per two native input frames in this prototype. */
static inline int TcTransfer_ClockMatches(uint32_t oldTick,uint64_t oldFrame,uint32_t tick,uint64_t frame){
 return oldTick>=31 && tick>=oldTick && tick<=UINT32_MAX-4096 && oldFrame<=frame && frame<=UINT32_MAX-4096 && frame-oldFrame==2*(uint64_t)(tick-oldTick);
}
uint64_t TcTransfer_Hash(const unsigned char *,size_t);
int TcTransfer_Begin(const TcTransferInfo *,unsigned char *,size_t);
int TcTransfer_Chunk(uint64_t,unsigned,unsigned,const unsigned char *,unsigned,unsigned char *,size_t,size_t *);
int TcTransfer_End(const TcTransferInfo *,unsigned char *,size_t);
int TcTransfer_Init(TcTransferRx *,uint64_t,uint64_t,uint64_t,unsigned char *,size_t,unsigned char *,size_t);
void TcTransfer_Abort(TcTransferRx *);
/* Rejection leaves metadata AND payload buffers unchanged. */
int TcTransfer_Receive(TcTransferRx *,int,const unsigned char *,size_t);
#endif
