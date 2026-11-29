int main(void){
    /* Standard duel, local split-screen, replay and legacy network view. */
    assert(BtlCam_UpdateOverride()==1 && selected==0);
    split=1;selected=-1;assert(!BtlCam_UpdateOverride() && selected==-1);
    local=1;assert(BtlCam_UpdateOverride()==1 && selected==1);local=-1;
    replay=1;assert(BtlCam_UpdateOverride()==1 && selected==0);replay=0;
    demo=1;blocked=1;selected=-1;assert(!BtlCam_UpdateOverride() && selected==-1 && updates==1);
    blocked=0;assert(BtlCam_UpdateOverride()==1 && updates==2);demo=0;
    /* Tag/FFA/native multiplayer: no promoted cut; each view stays independent. */
    tag=1;selected=-1;assert(!BtlCam_UpdateOverride() && nativeSharedActor==-1 && selected==-1);
    demo=1;blocked=1;assert(!BtlCam_UpdateOverride() && updates==3 && selected==-1);
    blocked=0;assert(BtlCam_UpdateOverride()==1 && selected==0 && updates==4);demo=0;
    priority=2;assert(BtlCam_UpdateOverride()==1 && nativeSharedActor==2);
    priority=-1;net=1;visible=1;assert(!BtlCam_UpdateOverride() && nativeSharedActor==-1);
    net=0;assert(BtlCam_UpdateOverride()==1 && nativeSharedActor==0);
    puts("PASS actual camera dispatch: duel/split/replay/online/tag/FFA views, hidden demo progression, ultimate and single-view fallbacks.");
}
