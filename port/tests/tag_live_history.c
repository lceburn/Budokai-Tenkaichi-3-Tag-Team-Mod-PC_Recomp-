#include "../include/tag_live_history.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static LhHistory history;
static void frame_input(uint64_t frame,unsigned char *out) {
    unsigned p,n;
    for(p=0;p<LH_PLAYERS;p++)for(n=0;n<LH_PAD_BYTES;n++)
        out[p*LH_PAD_BYTES+n]=(unsigned char)(frame*(n+1)+p*23+(frame>>8));
}
int main(void) {
    unsigned char input[LH_FRAME_BYTES],out[LH_BATCH*LH_FRAME_BYTES],expected[LH_FRAME_BYTES];
    unsigned char assets[LJ_HASH_BYTES]={1};LjPeer peer;LjCheckpoint checkpoint={7,1,0,{1}};
    uint64_t frame;unsigned i;
    assert(!Lh_Init(&history,0,0));assert(Lh_Init(&history,7,0));
    memset(out,0xa5,sizeof(out));assert(!Lh_Copy(&history,7,0,1,out,sizeof(out)));
    /* Simulated frame counters, not a claim of a two-hour live gameplay test. */
    for(frame=0;frame<432000;frame++) {
        frame_input(frame,input);assert(Lh_Append(&history,7,frame,input,sizeof(input)));
        if(frame%600==599) {
            assert(history.next-history.first==LH_CAPACITY);
            assert(Lh_Copy(&history,7,history.first,LH_BATCH,out,sizeof(out)));
            for(i=0;i<LH_BATCH;i++) {
                frame_input(history.first+i,expected);
                assert(!memcmp(out+i*LH_FRAME_BYTES,expected,LH_FRAME_BYTES));
            }
        }
    }
    assert(history.first==432000-LH_CAPACITY && history.next==432000);
    memset(out,0xa5,sizeof(out));
    assert(!Lh_Copy(&history,7,history.first-1,1,out,sizeof(out)));
    assert(!Lh_Copy(&history,8,history.first,1,out,sizeof(out)));
    assert(!Lh_Copy(&history,7,history.next-1,2,out,sizeof(out)));
    assert(!Lh_Copy(&history,7,history.first,LH_BATCH+1,out,sizeof(out)));
    assert(!Lh_Copy(&history,7,history.first,1,out,LH_FRAME_BYTES-1));
    for(i=0;i<sizeof(out);i++)assert(out[i]==0xa5);
    assert(!Lh_Append(&history,7,history.next+1,input,sizeof(input)));
    assert(!Lh_Append(&history,8,history.next,input,sizeof(input)));
    assert(Lj_Begin(&peer,7,1,LJ_PLAYER,assets));assert(Lj_AssetsReady(&peer,7,1,assets));
    checkpoint.frame=history.first;assert(Lj_UseCheckpoint(&peer,1,&checkpoint,history.next));
    frame_input(history.next,input);assert(Lh_Append(&history,7,history.next,input,sizeof(input)));
    assert(!Lj_ReplayAvailable(&peer,1,history.first,history.next));
    assert(peer.state==LJ_CHECKPOINT && !Lj_ProducesInput(&peer));
    assert(Lh_Init(&history,8,0));assert(!Lh_Copy(&history,7,0,1,out,sizeof(out)));
    assert(!Lh_Copy(&history,8,0,1,out,sizeof(out)));
    assert(Lh_Init(&history,9,UINT64_MAX-1));
    assert(Lh_Append(&history,9,UINT64_MAX-1,input,sizeof(input)));
    assert(!Lh_Append(&history,9,UINT64_MAX,input,sizeof(input)));
    assert(Lh_Copy(&history,9,UINT64_MAX-1,1,out,sizeof(out)));
    puts("PASS bounded experimental replay storage: wraparound, all ten input rows, stale epochs, atomic rejection, expired checkpoint retry and frame overflow");
    return 0;
}
