#include "../include/tag_live_join.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static LjPeer verified(uint64_t ticket,int role) {
    LjPeer p;
    LjCheckpoint c={7,2,90,{1}};
    unsigned char hash[32]={2};
    assert(Lj_Begin(&p,7,ticket,role,c.assets));
    assert(Lj_AssetsReady(&p,7,ticket,c.assets));
    assert(Lj_UseCheckpoint(&p,ticket,&c,100));
    assert(Lj_Replayed(&p,ticket,100,100));
    assert(Lj_Verify(&p,ticket,2,100,100,hash,hash));
    return p;
}
static void seats(void) {
    LjSeats s;
    LjPeer a=verified(1,LJ_PLAYER),b=verified(2,LJ_PLAYER),watch=verified(3,LJ_SPECTATOR);
    LjPeer stale=a;
    assert(!Lj_SeatsInit(&s,0,0) && !Lj_SeatsInit(&s,7,1024));
    assert(Lj_SeatsInit(&s,7,511));
    assert(!Lj_Reserve(&s,&watch,9,100,5));
    assert(!Lj_Reserve(&s,&a,8,100,5) && !Lj_Reserve(&s,&a,10,100,5));
    assert(Lj_Reserve(&s,&a,9,100,5));
    assert(!Lj_Reserve(&s,&b,9,100,5) && b.state==LJ_VERIFIED);
    assert(!Lj_Activate(&s,&a,9,104) && !Lj_OwnsFrame(&s,9,7,1,105));
    assert(Lj_Activate(&s,&a,9,105) && Lj_ProducesInput(&a));
    assert(!Lj_OwnsFrame(&s,9,7,1,104) && Lj_OwnsFrame(&s,9,7,1,105));
    assert(!Lj_OwnsFrame(&s,9,8,1,105) && !Lj_OwnsFrame(&s,9,7,2,105));
    assert(!Lj_Depart(&s,&a,9,105) && Lj_Depart(&s,&a,9,125));
    assert(!Lj_ProducesInput(&a) && Lj_OwnsFrame(&s,9,7,1,124));
    assert(!Lj_OwnsFrame(&s,9,7,1,125));
    Lj_Retire(&s,124);
    assert(!Lj_Reserve(&s,&b,9,130,5));
    Lj_Retire(&s,125);
    assert(!Lj_Reserve(&s,&stale,9,130,5));
    assert(Lj_Reserve(&s,&b,9,130,5) && Lj_Activate(&s,&b,9,135));
    assert(!Lj_OwnsFrame(&s,9,7,1,135) && Lj_OwnsFrame(&s,9,7,2,135));
    assert(Lj_SeatsInit(&s,8,0) && !Lj_OwnsFrame(&s,9,7,2,135));
    assert(!Lj_Reserve(&s,&stale,9,140,5));
    assert(Lj_SeatsInit(&s,7,0) && Lj_Reserve(&s,&stale,0,100,5));
    assert(!Lj_Activate(&s,&stale,0,106) && Lj_Depart(&s,&stale,0,106));
    assert(!Lj_OwnsFrame(&s,0,7,1,105));
    a=verified(68,LJ_PLAYER);b=verified(5,LJ_PLAYER);stale=verified(4,LJ_PLAYER);
    assert(Lj_Reserve(&s,&a,0,100,5));
    assert(Lj_Reserve(&s,&b,1,100,5));
    assert(!Lj_Reserve(&s,&stale,2,100,5));
    stale=verified(5,LJ_PLAYER);
    assert(!Lj_Reserve(&s,&stale,2,100,5));
    assert(Lj_Activate(&s,&a,0,105) && Lj_Activate(&s,&b,1,105));
    puts("PASS seat reservation, admission, rollback, stale tickets and replacement");
}
int main(void) {
    seats();
    unsigned char assets[32]={1},edited[32]={2},state[32]={3},wrong[32]={4};
    LjPeer p;LjCheckpoint c={1,1,100,{1}};
    assert(!Lj_Begin(&p,0,1,LJ_PLAYER,assets));
    assert(Lj_Begin(&p,1,1,LJ_PLAYER,assets));
    assert(!Lj_ProducesInput(&p));
    assert(!Lj_AssetsReady(&p,1,1,edited));
    assert(!Lj_AssetsReady(&p,2,1,assets));
    assert(Lj_AssetsReady(&p,1,1,assets));
    assert(!Lj_UseCheckpoint(&p,1,&c,99));
    assert(!Lj_UseCheckpoint(&p,1,&c,701));
    assert(Lj_UseCheckpoint(&p,1,&c,120));
    assert(!Lj_Verify(&p,1,2,120,120,state,state));
    assert(!Lj_Verify(&p,1,1,120,120,state,wrong));
    assert(p.state==LJ_CHECKPOINT && !Lj_ProducesInput(&p));
    c.serial=2;c.frame=120;
    assert(Lj_UseCheckpoint(&p,1,&c,130));
    assert(!Lj_ReplayAvailable(&p,1,121,130));
    c.serial=3;c.frame=130;
    assert(Lj_UseCheckpoint(&p,1,&c,140));
    assert(Lj_ReplayAvailable(&p,1,130,140));
    assert(!Lj_Replayed(&p,1,141,140));
    assert(Lj_Replayed(&p,1,135,140));
    assert(!Lj_Replayed(&p,1,134,140));
    assert(Lj_ReplayAvailable(&p,1,135,140));
    assert(Lj_Verify(&p,1,3,140,140,state,state));
    assert(!Lj_Schedule(&p,1,140,0));
    assert(Lj_Schedule(&p,1,142,6));
    assert(!Lj_ProducesInput(&p) && !Lj_Admit(&p,1,147));
    assert(Lj_Admit(&p,1,148) && Lj_ProducesInput(&p));
    Lj_Cancel(&p);assert(!Lj_ProducesInput(&p));
    /* Same seat, updated character: stale content and prior connection work
       cannot authorize the new fighter. */
    assert(Lj_Begin(&p,1,2,LJ_PLAYER,edited));
    assert(!Lj_AssetsReady(&p,1,1,edited));
    assert(!Lj_AssetsReady(&p,1,2,assets));
    assert(Lj_AssetsReady(&p,1,2,edited));
    assert(!Lj_UseCheckpoint(&p,2,&c,150));
    c.assets[0]=2;c.serial=4;c.frame=150;
    assert(Lj_UseCheckpoint(&p,2,&c,155));
    /* Room age does not expand the allowed replay window. No join operation
       changes the server's clock or asks it to wait for an unready peer. */
    for(uint64_t live=1000;live<432000;live+=60) {
        assert(Lj_Begin(&p,9,live,LJ_SPECTATOR,assets));
        assert(Lj_AssetsReady(&p,9,live,assets));
        c.epoch=9;c.serial=live;c.frame=live-60;c.assets[0]=1;
        assert(Lj_UseCheckpoint(&p,live,&c,live));
        assert(Lj_ReplayAvailable(&p,live,live-100,live));
        assert(Lj_Verify(&p,live,c.serial,live,live,state,state));
        assert(Lj_Schedule(&p,live,live,6));
        assert(Lj_Admit(&p,live,live+6));assert(!Lj_ProducesInput(&p));
    }
    assert(Lj_Begin(&p,10,99,LJ_PLAYER,assets));
    assert(Lj_AssetsReady(&p,10,99,assets));
    assert(!Lj_UseCheckpoint(&p,99,&c,432000));
    puts("PASS experimental join admission: assets, edited rejoin, stale epochs/tickets, bounded catch-up, verification, scheduled spawn and spectator isolation");
}
