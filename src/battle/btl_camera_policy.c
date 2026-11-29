#ifdef PORT
#include "common.h"
#include "battle/btl_camera_policy.h"
#include "battle/btl_char_mgr.h"
#include "battle/btl_char_coll.h"
#include "battle/btl_seq.h"
#include "battle/tag_options.h"
#include "battle/tag_team.h"
extern BtlMgrChr *BtlChar_FindByObjId(s32);
extern BtlMgrChr *BtlChar_Get(s32);
extern s32 BtlChar_GetCount(void);
extern s32 BtlAct_GetCurrentClass(BtlMgrChr *);
extern s32 BtlCharApi_IsChanging(s32),BtlCharApi_IsInRushSequence(s32);
extern s32 BtlCharApi_HasAuthoredCamera(s32),BattleSide_GetObjId(s32);

s32 Battle_CameraBlock(s32 objId) {
    BtlMgrChr *chr;BtlCollThrow *pair;s32 owner;
    if(!Port_TagOption(TAG_OPT_KEEP_NONULT_CAMERA) || !gBtlSeq || !BtlSeq_IsFighting() ||
       (Battle_GetWork()->flags&BATTLE_FLAG_LOADING))return 0;
    chr=BtlChar_FindByObjId(objId);if(!chr)return 0;
    if(BtlCharApi_IsChanging(objId))return 1;
    if(BtlAct_GetCurrentClass(chr)==4)return 0;
    /* The caught fighter can be in a reaction action rather than the
       ultimate's action. Resolve the actual rush owner for both participants. */
    if(BtlCharApi_IsInRushSequence(objId)) {
        pair=&((BtlCollChr *)chr)->thr;owner=pair->atkSide;
        if((u32)owner<(u32)BtlChar_GetCount() && BtlAct_GetCurrentClass(BtlChar_Get(owner))==4)return 0;
    }
    return 1;
}
s32 Battle_CameraViewActor(s32 actor) {
    s32 owner;
    if(!TagTeam_Active())return actor;
    owner=TagTeam_CameraActor(actor);
    if((u32)actor<(u32)BtlChar_GetCount() && Battle_CameraBlock(BattleSide_GetObjId(actor))) {
        /* Supporting participants can inherit an ultimate owner's view even
           while their own action belongs to a different technique class. */
        if((u32)owner<(u32)BtlChar_GetCount() &&
           !Battle_CameraBlock(BattleSide_GetObjId(owner)))return owner;
        return actor;
    }
    return owner;
}
s32 Battle_CameraHasAuthored(s32 objId) {
    return !Battle_CameraBlock(objId) && BtlCharApi_HasAuthoredCamera(objId);
}
#endif
