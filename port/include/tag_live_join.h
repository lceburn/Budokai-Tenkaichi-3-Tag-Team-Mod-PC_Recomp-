#ifndef TAG_LIVE_JOIN_H
#define TAG_LIVE_JOIN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental admission policy, not yet connected to the room transport.
   No process memory, pointers, stacks or execution contexts are wire state.
   A joiner never supplies live inputs until its future admission is confirmed. */
enum { LJ_HASH_BYTES=32, LJ_MAX_GAP=600, LJ_MAX_LEAD=120 };
enum { LJ_IDLE, LJ_ASSETS, LJ_CHECKPOINT, LJ_CATCHUP, LJ_VERIFIED,
       LJ_SCHEDULED, LJ_ACTIVE, LJ_CANCELLED };
enum { LJ_PLAYER, LJ_SPECTATOR };
typedef struct LjCheckpoint {
    uint64_t epoch, serial, frame;
    unsigned char assets[LJ_HASH_BYTES];
} LjCheckpoint;
typedef struct LjPeer {
    uint64_t epoch, ticket, checkpoint, frame, admission;
    int state, role;
    unsigned char assets[LJ_HASH_BYTES];
} LjPeer;
/* The caller owns room epochs and per-connection tickets. Reusing a display
   name or fighter slot does not make an old content hash or ticket valid. */
int Lj_Begin(LjPeer *,uint64_t epoch,uint64_t ticket,int role,const unsigned char *assets);
int Lj_AssetsReady(LjPeer *,uint64_t epoch,uint64_t ticket,const unsigned char *actual);
int Lj_UseCheckpoint(LjPeer *,uint64_t ticket,const LjCheckpoint *,uint64_t liveFrame);
/* Call before advancing replay. Falling outside retained history requests a
   new checkpoint; it never asks existing players to stop or rewind. */
int Lj_ReplayAvailable(LjPeer *,uint64_t ticket,uint64_t oldest,uint64_t liveFrame);
int Lj_Replayed(LjPeer *,uint64_t ticket,uint64_t frame,uint64_t liveFrame);
int Lj_Verify(LjPeer *,uint64_t ticket,uint64_t checkpoint,uint64_t frame,
              uint64_t liveFrame,const unsigned char *expected,const unsigned char *actual);
int Lj_Schedule(LjPeer *,uint64_t ticket,uint64_t liveFrame,unsigned lead);
int Lj_Admit(LjPeer *,uint64_t ticket,uint64_t frame);
int Lj_ProducesInput(const LjPeer *);
void Lj_Cancel(LjPeer *);

/* Host-owned control windows. Tickets are unique and issued in increasing
   order per epoch. Existing players remain reserved in the occupied mask. */
enum { LJ_FIGHTERS=10 };
typedef struct LjWindow {
    uint64_t ticket, start, end;
    int admitted;
} LjWindow;
typedef struct LjSeats {
    uint64_t epoch, highestTicket, usedTickets;
    unsigned occupied;
    LjWindow seat[LJ_FIGHTERS];
} LjSeats;
int Lj_SeatsInit(LjSeats *,uint64_t epoch,unsigned occupied);
int Lj_Reserve(LjSeats *,LjPeer *,unsigned seat,uint64_t now,unsigned lead);
int Lj_Activate(LjSeats *,LjPeer *,unsigned seat,uint64_t now);
int Lj_Depart(LjSeats *,LjPeer *,unsigned seat,uint64_t firstAbsent);
int Lj_OwnsFrame(const LjSeats *,unsigned seat,uint64_t epoch,uint64_t ticket,uint64_t frame);
void Lj_Retire(LjSeats *,uint64_t oldestReplayable);
#ifdef __cplusplus
}
#endif
#endif
