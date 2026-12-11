#ifndef TAG_COMBAT_OPTIONS_H
#define TAG_COMBAT_OPTIONS_H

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
