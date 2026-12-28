/* Opt-in trusted-local body-glow reconstruction, not room admission. */
#ifdef PORT
#include "battle/eft_ae.h"
#include "battle/btl_scene.h"
#include "../../port/include/tag_checkpoint_glow.h"
#include <string.h>
extern u8 *gEftGlow;extern BtlTaskList *gEftGlowList;extern void *gEftGlowClass[];
extern void *BtlChar_Get(s32);
extern s32 EftGlow_Start(s32);extern void BtlTask_Kill(BtlTask *);
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointGlowNumeric(u32,u32,u32,u32),Port_CheckpointGlowTransfer(u32,u32,u32),Port_CheckpointGlowValidate(u32,u32);
extern s32 Port_CheckpointUndoRemember(u32,u32),Port_CheckpointRngWrite(u32,u32,u32,u32),Port_CheckpointRngRead(u32,u32,u32,u32);
extern s32 Port_CheckpointGlowMode(void),Port_CheckpointContinuationObserving(u32);
static u8 frame[TC_GLOW_FRAME_MAX],observed[TC_GLOW_FRAME_MAX],savedRng[2528];
static u32 rd(const u8 *p){u32 x;memcpy(&x,p,4);return x;}static void wr(u8 *p,u32 x){memcpy(p,&x,4);}
static int slot(BtlTask *t,unsigned n){unsigned i;for(i=0;i<n;i++)if(t==gEftGlowList->tasks+i)return i;return -1;}
static int capture(u8 *p,unsigned n,unsigned bytes){
 BtlTaskList *l=gEftGlowList;BtlTask *t,*prev=NULL;BtlTask **table;unsigned i,k=0,seen=0;int at;
 if(!gEftGlow || !l || !l->tasks || !l->work || !n || n>15 || rd(gEftGlow+4)!=n*70)return 0;
 table=*(BtlTask ***)(gEftGlow+0x6f0);
 if(!table)return 0;
 memset(p,0,bytes);memcpy(p,"TCGF0002",8);wr(p+8,bytes);wr(p+12,n);wr(p+20,64+n*(TC_GLOW_WORK+70*TC_GLOW_PART));
 for(i=0;i<n;i++)wr(p+32+64*i,0xffffffffu);
 for(t=l->head;t;prev=t,t=t->next){
  u8 *m;unsigned actor=rd((u8 *)t->work+0x4c);
  if(k>=n || (at=slot(t,n))<0 || (seen&(1u<<at)) || t->index!=at || t->list!=l || t->work!=(u8 *)l->work+at*0x2e0 || t->child || t->prev!=prev || t->nextFree || (void *)t->cls!=(void *)gEftGlowClass || t->unkC || t->unk3C || actor>=n || table[actor]!=t)return 0;
  seen|=1u<<at;wr(p+32+64*n+4*k++,at);m=p+32+64*at;
  wr(m,actor);wr(m+4,t->bits);wr(m+8,t->chr);wr(m+12,t->tag);wr(m+16,(u16)t->unk8);wr(m+20,t->unkA);wr(m+24,t->unkB);memcpy(m+32,&t->pos,16);
 }
 if(prev!=l->tail)return 0;wr(p+16,k);
 for(t=l->free;t;t=t->nextFree){if(k>=n || (at=slot(t,n))<0 || (seen&(1u<<at)) || t->index!=at || t->list!=l || t->child || t->work!=(u8 *)l->work+at*0x2e0)return 0;seen|=1u<<at;wr(p+32+64*n+4*k++,at);}
 for(i=0;i<n;i++){u8 *fighter=BtlChar_Get(i);if(!fighter)return 0;memcpy(p+32+68*n+18*i,fighter+0x1262,18);}
 if(k!=n || !Port_CheckpointGlowNumeric(0,(u32)gEftGlow,(u32)(p+32+86*n),rd(p+20)))return 0;
 return Port_CheckpointGlowValidate((u32)p,bytes);
}
extern s32 Port_CheckpointBattlePlanEnabled(void),Port_CheckpointAuraForBattleAudit(u32,u32,u32);
int TagCheckpointGlowForBattleAudit(unsigned aura){
 unsigned n,bytes;if(!Port_CheckpointBattlePlanEnabled())return 1;
 if(!gEftGlow)return 0;n=rd(gEftGlow);if(!n || n>15)return 0;
 bytes=32+86*n+64+n*(TC_GLOW_WORK+70*TC_GLOW_PART);
 return capture(observed,n,bytes) && Port_CheckpointAuraForBattleAudit(aura,(u32)observed,bytes);
}
static int restore(const u8 *p,unsigned n,unsigned bytes){
 BtlTaskList *l=gEftGlowList;BtlTask **table=*(BtlTask ***)(gEftGlow+0x6f0);unsigned i,active=rd(p+16);int ok=1;
 if(!Port_CheckpointGlowValidate((u32)p,bytes) || !gBtlScene ||
 !Port_CheckpointUndoRemember((u32)gEftGlow,0x700) || !Port_CheckpointUndoRemember(rd(gEftGlow+8),n*70*0xc0) ||
 !Port_CheckpointUndoRemember((u32)table,n*4) || !Port_CheckpointUndoRemember((u32)l,sizeof(*l)) || !Port_CheckpointUndoRemember((u32)l->tasks,n*sizeof(BtlTask)) || !Port_CheckpointUndoRemember((u32)l->work,n*0x2e0) ||
 !Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)savedRng))return 0;
 for(i=0;i<n;i++){u8 *fighter=BtlChar_Get(i);if(!fighter || !Port_CheckpointUndoRemember((u32)(fighter+0x1262),18))return 0;}
 for(i=0;i<n;i++)memcpy((u8 *)BtlChar_Get(i)+0x1262,p+32+68*n+18*i,18);
 while(l->head)BtlTask_Kill(l->head);
 for(i=0;i<n;i++){unsigned at=rd(p+32+64*n+4*i);l->tasks[at].nextFree=i+1<n?l->tasks+rd(p+32+64*n+4*(i+1)):NULL;}
 l->free=l->tasks+rd(p+32+64*n);
 for(i=0;i<active && ok;i++){
  unsigned at=rd(p+32+64*n+4*i);const u8 *m=p+32+64*at;unsigned actor=rd(m);BtlTask *t;
  if(!EftGlow_Start(actor) || (t=table[actor])!=l->tasks+at){ok=0;break;}
  t->bits=rd(m+4);t->chr=rd(m+8);t->tag=rd(m+12);t->unk8=rd(m+16);t->unkA=rd(m+20);t->unkB=rd(m+24);memcpy(&t->pos,m+32,16);
 }
 /* Constructors consume random values. Local rebinding must not advance the
    checkpoint's random sequence, on success or a rejected construction. */
 if(!Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)savedRng))return 0;
 return ok && Port_CheckpointGlowNumeric(1,(u32)gEftGlow,(u32)(p+32+86*n),rd(p+20));
}
int TagCheckpointGlow_Tick(unsigned tick){
 unsigned n,bytes,index=Port_CheckpointContinuationObserving(tick)?9:tick<=38?tick-30:9;int mode=Port_CheckpointGlowMode();
 if(!mode)return 1;if(tick<30 || !gEftGlow)return 0;n=rd(gEftGlow);if(!n || n>15)return 0;bytes=32+86*n+64+n*(TC_GLOW_WORK+70*TC_GLOW_PART);
 if(!capture(frame,n,bytes))return 0;
 if(!Port_CheckpointGlowTransfer(index,(u32)frame,bytes))return 0;
 if(mode==2 && tick==30){if(!restore(frame,n,bytes) || !capture(observed,n,bytes) || memcmp(frame,observed,bytes))return 0;}
 return 1;
}
#endif
