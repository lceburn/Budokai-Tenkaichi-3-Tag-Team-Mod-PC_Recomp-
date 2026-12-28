#ifndef TAG_LIVE_WARRIOR_H
#define TAG_LIVE_WARRIOR_H
#include "tag_live_join.h"
#include "warrior_net_transfer.h"
#include "warrior_net_pack.h"
#include "warrior_net_recipe.h"
#include <string.h>

/* One host-approved selection. Keep the room manifest separate from the
   package digest. Zero initialize and cancel on disconnect or replacement.
   No registration or writes to the running battle. */
typedef struct LjWarrior {
    uint64_t epoch,ticket;
    unsigned form,costume;
    WntReceive package;
} LjWarrior;

static inline void LjWarrior_Clear(LjWarrior *w) {
    Wnt_Cancel(&w->package);
    memset(w,0,sizeof(*w));
}
static inline int LjWarrior_Begin(LjWarrior *w,const LjPeer *p,WntBudget *budget,
        unsigned id,unsigned generation,unsigned size,unsigned forms,
        const unsigned char *hash,unsigned form,unsigned costume,uint64_t now) {
    if(!p || p->state!=LJ_ASSETS || p->role!=LJ_PLAYER || form>=forms || costume>=4 ||
       !Wnt_Begin(&w->package,budget,id,generation,size,forms,hash,now))return 0;
    w->epoch=p->epoch;w->ticket=p->ticket;w->form=form;w->costume=costume;
    return 1;
}
static inline int LjWarrior_Current(const LjWarrior *w,const LjPeer *p) {
    return p && p->state==LJ_ASSETS && p->epoch==w->epoch && p->ticket==w->ticket;
}
/* Only call after matching the transfer id and generation to the offer.
   A mismatch leaves the full-file receiver available at offset zero. */
static inline int LjWarrior_Recipe(LjWarrior *w,const LjPeer *p,const void *data,unsigned size,uint64_t now) {
    WntReceive *r=&w->package;
    unsigned char *full=NULL;
    unsigned bytes=0;
    if(!LjWarrior_Current(w,p) || r->state!=WNT_RECEIVING || r->received ||
       Wnt_Expire(r,now) || !data || size>WNR_MAX_BYTES ||
       WarriorNetRecipe_Check(data,size)!=(int)r->forms)return 0;
    int n=WarriorNetRecipe_Rebuild(data,size,r->size,r->hash,&full,&bytes);
    int ok=n==(int)r->forms && bytes==r->size && full;
    if(ok){memcpy(r->data,full,bytes);r->received=bytes;}
    WarriorNetPack_Free(full);
    return ok;
}
static inline int LjWarrior_Verify(LjWarrior *w,const LjPeer *p,uint64_t now) {
    WntReceive *r=&w->package;
    if(!LjWarrior_Current(w,p) || !Wnt_Finish(r,r->id,r->generation,now))return 0;
    if(WarriorNetPack_CheckSelection(r->data,r->size,w->form,w->costume))return 1;
    LjWarrior_Clear(w);
    return 0;
}
/* Host freezes the required peer mask for this selection. Restart the
   offer on membership change. Peer index comes from the connection.
   Acknowledgements are keyed to the entire selection, never just a slot. */
typedef struct LjWarriorBarrier {
    uint64_t epoch,ticket;
    unsigned required,ready,id,generation,form,costume;
    unsigned char hash[WNT_HASH];
} LjWarriorBarrier;
static inline int LjWarrior_Open(LjWarriorBarrier *b,const LjWarrior *w,
        const LjPeer *p,unsigned required) {
    const WntReceive *r=&w->package;
    if(!required || !LjWarrior_Current(w,p) || r->state!=WNT_VERIFIED)return 0;
    b->epoch=w->epoch;b->ticket=w->ticket;b->required=required;b->ready=0;
    b->id=r->id;b->generation=r->generation;b->form=w->form;b->costume=w->costume;
    memcpy(b->hash,r->hash,WNT_HASH);
    return 1;
}
static inline int LjWarrior_Ack(LjWarriorBarrier *b,unsigned peer,uint64_t epoch,
        uint64_t ticket,unsigned id,unsigned generation,unsigned form,unsigned costume,
        const unsigned char *hash) {
    if(peer>=32 || !(b->required&(1u<<peer)) || b->epoch!=epoch || b->ticket!=ticket ||
       b->id!=id || b->generation!=generation || b->form!=form || b->costume!=costume ||
       !hash || memcmp(b->hash,hash,WNT_HASH))return 0;
    b->ready|=1u<<peer;
    return 1;
}
static inline int LjWarrior_Ready(const LjWarriorBarrier *b,const LjWarrior *w,
        LjPeer *p,unsigned current,const unsigned char *roomManifest) {
    const WntReceive *r=&w->package;
    if(!current || current!=b->required || b->ready!=current || !LjWarrior_Current(w,p) ||
       b->epoch!=w->epoch || b->ticket!=w->ticket || r->state!=WNT_VERIFIED ||
       b->id!=r->id || b->generation!=r->generation || b->form!=w->form ||
       b->costume!=w->costume || memcmp(b->hash,r->hash,WNT_HASH))return 0;
    return Lj_AssetsReady(p,w->epoch,w->ticket,roomManifest);
}
#endif
