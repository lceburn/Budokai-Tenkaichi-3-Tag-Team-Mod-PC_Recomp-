#ifndef TAG_COMBAT_OPTIONS_H
#define TAG_COMBAT_OPTIONS_H

/* Ranged technique handler triples; the third member is always Ultimate.
   A firing motion latches the launch bit even if a repeat handler returns to
   its charge loop. The bit belongs to the native per-action work, so both
   action entry cleanup and rollback handle it without a second state store. */
#define TAG_SUPER_LAUNCHED 0x10000000
#define TAG_SUPER_DEFLECTED 0x20000000
#define TAG_SUPER_COST_PENDING 0x08000000
static inline int TagCombat_IsRangedBlast2(int action) {
    /* 115..11A are combo energy finishers, never selected as a Blast 2. */
    return action>=0x106 && action<=0x114 && (action-0x106)%3!=2;
}
static inline int TagCombat_SuperMotionStage(int action,int motion) {
    int base;
    if(!TagCombat_IsRangedBlast2(action))return -1;
    base=0x105+((action-0x106)%3)*0x22;
    return motion>=base && motion<base+21?(motion-base)%7:-1;
}
static inline int TagCombat_CanCancelSuper(int action,int motion,int launched) {
    int stage=TagCombat_SuperMotionStage(action,motion);
    return !launched && (stage==0 || stage==1);
}
int TagCombat_SuperProjectileSupported(void *task);
int TagCombat_SuperDeflectedBy(void *task);
void TagCombat_SuperSwatImpact(int objId);
int TagCombat_SuperSwatEnter(void *fighter);
int TagCombat_SuperSwatHold(void *fighter);
void TagCombat_ResetSwat(int side);
void TagCombat_DrawSwat(void *fighter);
void TagCombat_SwatPart(void *set,void *state,void *nodes,void *head,void *origin,void *dir,
                        int defender,int age,int ending,int group,int index,float scale);
void TagCombat_MarkSuperLaunched(int objId,int slot);
void TagCombat_BeginSuperCost(void *fighter,int slot);
void TagCombat_GetSuperDeflectDir(int objId,void *incoming,void *output);

/* Explicit wind-up/hold windows. Release animations, rush techniques and
   fully charged strikes are deliberately absent. Native action/motion IDs. */
static inline int TagCombat_CanGuardCancel(int action,int motion) {
    int first=-1;
    switch(action) {
    /* Standing/combo smashes use a rotated entry order, not 4A + 3*n. */
    case 0x47:first=0x50;break;
    case 0x48:first=0x53;break;
    case 0x49:first=0x56;break;
    case 0x4A:first=0x59;break;
    case 0x4B:first=0x4A;break;
    case 0x4C:first=0x4D;break;
    case 0x53:first=0x65;break;
    case 0x54:first=0x68;break;
    case 0x55:first=0x5F;break;
    case 0x56:first=0x62;break;
    case 0x57:first=0x5C;break;
    case 0x58:first=0x6B;break;
    case 0x5E:first=0x41;break;
    case 0x5F:first=0x44;break;
    case 0x60:first=0x47;break;
    case 0x61:case 0x62:first=0x90;break;
    case 0x64:first=0x56;break;
    case 0x65:first=0x59;break;
    case 0x66:first=0x199;break;
    case 0xAF:first=0x7B;break;
    case 0xB1:
        return motion==0x84 || motion==0x85 || motion==0x87 ||
               motion==0x88 || motion==0x8A || motion==0x8B;
    case 0xB3:first=0x8D;break;
    }
    return first>=0 && (motion==first || motion==first+1);
}

/* Native reverse sequence ED and scripted changes/defusion (index -1) must
   never acquire a power-up burst. Giant transformations can use kind 3. */
static inline int TagCombat_IsPowerUp(int action,int motion,int index) {
    return index>=0 && index<4 && motion==0x179 &&
           (action==0xEC || action==0xEE || action==0xEF || action==0xF0);
}
int TagCombat_TransformBurstActive(void *fighter);
int TagCombat_TransformBurstReady(void *fighter);
void TagCombat_Reset(int player);
#endif
