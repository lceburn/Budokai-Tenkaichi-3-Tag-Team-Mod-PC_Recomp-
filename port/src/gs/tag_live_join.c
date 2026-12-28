#include "../../include/tag_live_join.h"
#include <string.h>
static int same(const unsigned char *a,const unsigned char *b) {
    unsigned i,difference=0;if(!a || !b)return 0;
    for(i=0;i<LJ_HASH_BYTES;i++)difference|=a[i]^b[i];
    return !difference;
}
static int ticket_ok(const LjPeer *p,uint64_t ticket) {
    return p && ticket && p->ticket==ticket;
}
static void retry(LjPeer *p) {
    p->state=LJ_CHECKPOINT;p->checkpoint=p->frame=p->admission=0;
}
int Lj_Begin(LjPeer *p,uint64_t epoch,uint64_t ticket,int role,const unsigned char *assets) {
    if(!p || !epoch || !ticket || !assets || (role!=LJ_PLAYER && role!=LJ_SPECTATOR))return 0;
    memset(p,0,sizeof(*p));p->epoch=epoch;p->ticket=ticket;p->role=role;p->state=LJ_ASSETS;
    memcpy(p->assets,assets,LJ_HASH_BYTES);return 1;
}
int Lj_AssetsReady(LjPeer *p,uint64_t epoch,uint64_t ticket,const unsigned char *actual) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_ASSETS || p->epoch!=epoch || !same(p->assets,actual))return 0;
    p->state=LJ_CHECKPOINT;return 1;
}
int Lj_UseCheckpoint(LjPeer *p,uint64_t ticket,const LjCheckpoint *c,uint64_t liveFrame) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_CHECKPOINT || !c || !c->serial || c->epoch!=p->epoch ||
       !same(p->assets,c->assets) || c->frame>liveFrame || liveFrame-c->frame>LJ_MAX_GAP)return 0;
    p->checkpoint=c->serial;p->frame=c->frame;p->state=LJ_CATCHUP;return 1;
}
int Lj_ReplayAvailable(LjPeer *p,uint64_t ticket,uint64_t oldest,uint64_t liveFrame) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_CATCHUP)return 0;
    if(oldest>liveFrame || p->frame<oldest || p->frame>liveFrame || liveFrame-p->frame>LJ_MAX_GAP) {
        retry(p);return 0;
    }
    return 1;
}
int Lj_Replayed(LjPeer *p,uint64_t ticket,uint64_t frame,uint64_t liveFrame) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_CATCHUP || frame<p->frame || frame>liveFrame)return 0;
    if(liveFrame-frame>LJ_MAX_GAP){retry(p);return 0;}
    p->frame=frame;return 1;
}
int Lj_Verify(LjPeer *p,uint64_t ticket,uint64_t checkpoint,uint64_t frame,
              uint64_t liveFrame,const unsigned char *expected,const unsigned char *actual) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_CATCHUP || checkpoint!=p->checkpoint ||
       frame<p->frame || frame>liveFrame)return 0;
    if(liveFrame-frame>LJ_MAX_LEAD || !same(expected,actual)){retry(p);return 0;}
    p->frame=frame;p->state=LJ_VERIFIED;return 1;
}
int Lj_Schedule(LjPeer *p,uint64_t ticket,uint64_t liveFrame,unsigned lead) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_VERIFIED || !lead || lead>LJ_MAX_LEAD ||
       liveFrame<p->frame || liveFrame-p->frame>LJ_MAX_LEAD || liveFrame>UINT64_MAX-lead)return 0;
    p->admission=liveFrame+lead;p->state=LJ_SCHEDULED;return 1;
}
int Lj_Admit(LjPeer *p,uint64_t ticket,uint64_t frame) {
    if(!ticket_ok(p,ticket) || p->state!=LJ_SCHEDULED || frame!=p->admission)return 0;
    p->frame=frame;p->state=LJ_ACTIVE;return 1;
}
int Lj_ProducesInput(const LjPeer *p) {
    return p && p->state==LJ_ACTIVE && p->role==LJ_PLAYER;
}
void Lj_Cancel(LjPeer *p) {
    if(p){p->state=LJ_CANCELLED;p->admission=0;}
}

int Lj_SeatsInit(LjSeats *s,uint64_t epoch,unsigned occupied) {
    if(!s || !epoch || occupied>>LJ_FIGHTERS)return 0;
    memset(s,0,sizeof(*s));s->epoch=epoch;s->occupied=occupied;
    return 1;
}
/* Verification may finish out of order. Keep a bounded replay window
   for used tickets, including cancelled and retired reservations. */
static int unused_ticket(const LjSeats *s,uint64_t ticket) {
    uint64_t age;
    if(ticket>s->highestTicket)return 1;
    age=s->highestTicket-ticket;
    return ticket && age<64 && !(s->usedTickets&(UINT64_C(1)<<age));
}
int Lj_Reserve(LjSeats *s,LjPeer *p,unsigned seat,uint64_t now,unsigned lead) {
    LjWindow *w;
    if(!s || !p || !s->epoch || p->epoch!=s->epoch || p->role!=LJ_PLAYER ||
       seat>=LJ_FIGHTERS || (s->occupied&(1u<<seat)) || s->seat[seat].ticket ||
       !unused_ticket(s,p->ticket) || now>=UINT64_MAX-lead ||
       !Lj_Schedule(p,p->ticket,now,lead))return 0;
    w=&s->seat[seat];w->ticket=p->ticket;w->start=p->admission;
    w->end=UINT64_MAX;
    if(p->ticket>s->highestTicket){
        uint64_t gap=p->ticket-s->highestTicket;
        s->usedTickets=gap>=64?0:s->usedTickets<<gap;
        s->highestTicket=p->ticket;
    }
    s->usedTickets|=UINT64_C(1)<<(s->highestTicket-p->ticket);
    return 1;
}
static int bound(const LjSeats *s,const LjPeer *p,unsigned seat) {
    return s && p && seat<LJ_FIGHTERS && p->role==LJ_PLAYER && p->epoch==s->epoch &&
           p->ticket && p->ticket==s->seat[seat].ticket &&
           p->admission==s->seat[seat].start && s->seat[seat].end==UINT64_MAX;
}
int Lj_Activate(LjSeats *s,LjPeer *p,unsigned seat,uint64_t now) {
    if(!bound(s,p,seat) || s->seat[seat].admitted || !Lj_Admit(p,p->ticket,now))return 0;
    s->seat[seat].admitted=1;
    return 1;
}
int Lj_Depart(LjSeats *s,LjPeer *p,unsigned seat,uint64_t firstAbsent) {
    LjWindow *w;
    if(!bound(s,p,seat))return 0;
    w=&s->seat[seat];
    if(!w->admitted)memset(w,0,sizeof(*w));
    else {
        if(firstAbsent<=w->start || firstAbsent==UINT64_MAX)return 0;
        w->end=firstAbsent;
    }
    Lj_Cancel(p);
    return 1;
}
/* Historical ownership for rollback. Live packet acceptance also requires
   the authenticated active peer, input bounds and an unconfirmed frame. */
int Lj_OwnsFrame(const LjSeats *s,unsigned seat,uint64_t epoch,uint64_t ticket,uint64_t frame) {
    const LjWindow *w;
    if(!s || seat>=LJ_FIGHTERS || epoch!=s->epoch)return 0;
    w=&s->seat[seat];
    return w->admitted && ticket==w->ticket && frame>=w->start && frame<w->end;
}
void Lj_Retire(LjSeats *s,uint64_t oldestReplayable) {
    unsigned i;
    if(!s)return;
    for(i=0;i<LJ_FIGHTERS;i++){
        LjWindow *w=&s->seat[i];
        if(w->end!=UINT64_MAX && w->end<=oldestReplayable)memset(w,0,sizeof(*w));
    }
}
