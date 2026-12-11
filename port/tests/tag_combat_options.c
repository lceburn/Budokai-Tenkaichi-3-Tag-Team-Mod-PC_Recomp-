#include <assert.h>
#include <stdio.h>
#include "battle/tag_options.h"
#include "battle/tag_combat_options.h"
int main(void) {
    int action,motion;
    /* Native SmashChargeHandler entry order is not sorted by animation ID. */
    static const int standing[][2]={{0x47,0x50},{0x48,0x53},{0x49,0x56},
                                  {0x4A,0x59},{0x4B,0x4A},{0x4C,0x4D}};
    int i;
    assert(tagOptionInfo[TAG_OPT_CHARGE_GUARD_CANCEL].initial==0);
    assert(tagOptionInfo[TAG_OPT_TRANSFORM_BURST].initial==0);
    assert(tagOptionInfo[TAG_OPT_CHARGE_GUARD_CANCEL].group==1);
    assert(tagOptionInfo[TAG_OPT_TRANSFORM_BURST].group==1);
    assert(!TagOption_IsPresentation(TAG_OPT_CHARGE_GUARD_CANCEL));
    assert(!TagOption_IsPresentation(TAG_OPT_TRANSFORM_BURST));
    assert(TAG_OPT_CHARGE_GUARD_CANCEL==TAG_OPT_KEEP_NONULT_CAMERA+1);
    assert(TAG_OPT_TRANSFORM_BURST==TAG_OPT_CHARGE_GUARD_CANCEL+1);
    for(i=0;i<6;i++) {
        assert(TagCombat_CanGuardCancel(standing[i][0],standing[i][1]));
        assert(TagCombat_CanGuardCancel(standing[i][0],standing[i][1]+1));
        assert(!TagCombat_CanGuardCancel(standing[i][0],standing[i][1]+2));
    }
    /* The entire technique range and already-released pursuit attacks must
       remain outside the cancel window, irrespective of donor animations. */
    for(action=0x105;action<=0x132;action++)for(motion=0;motion<0x200;motion++)
        assert(!TagCombat_CanGuardCancel(action,motion));
    for(action=0x6A;action<=0xAD;action++)for(motion=0;motion<0x200;motion++)
        assert(!TagCombat_CanGuardCancel(action,motion));
    for(action=0x4D;action<=0x52;action++)for(motion=0;motion<0x200;motion++)
        assert(!TagCombat_CanGuardCancel(action,motion));
    for(motion=0;motion<0x200;motion++)assert(!TagCombat_CanGuardCancel(0x37,motion));
    assert(TagCombat_CanGuardCancel(0xAF,0x7C));
    assert(!TagCombat_CanGuardCancel(0xAF,0x7D));
    assert(TagCombat_CanGuardCancel(0x66,0x19A));
    assert(!TagCombat_CanGuardCancel(0x66,0x19B));
    for(action=0;action<0x140;action++) {
        int up=action==0xEC || action==0xEE || action==0xEF || action==0xF0;
        assert(TagCombat_IsPowerUp(action,0x179,0)==up);
        assert(!TagCombat_IsPowerUp(action,0x179,-1));
        assert(!TagCombat_IsPowerUp(action,0x179,4));
        assert(!TagCombat_IsPowerUp(action,0x178,0));
        assert(!TagCombat_IsPowerUp(action,0x191,0));
    }
    puts("Combat option defaults, host ownership and charge/power-down boundaries passed");
    return 0;
}
