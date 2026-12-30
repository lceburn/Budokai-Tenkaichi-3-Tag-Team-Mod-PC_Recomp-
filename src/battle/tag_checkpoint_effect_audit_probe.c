/* Read-only, opt-in graph inventory for trusted local checkpoint fixtures.
   This describes missing tasks; it is not a serializer or restoration path. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_restore.h"
#include "battle/btl_scene.h"
#include "battle/tag_team.h"
#include "battle/eft_r.h"
#include "battle/eft_aa.h"
#include <string.h>
extern BtlTaskList *gEftPtclList,*gEftAnimPartList;
extern EftUPtclMgr *gEftPtcl;extern EftSprSlot *gEftSprAnimPool;
extern void *gEftPtclClass[6],*gEftAnimPartClass[6];extern EftRClass gEftBlastChargeClass,gEftKiBlastClass;
extern void *EftChar_GetList(s32,s32);
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32);
extern s32 Port_CheckpointEffectAuditEnabled(void),Port_CheckpointEffectAuditWrite(u32,u32);
extern void Port_CheckpointEffectAuditError(u32,u32,u32);
enum { AUDIT_ROWS=1024,AUDIT_WORDS=16 };
static unsigned bits(f32 f){unsigned n;memcpy(&n,&f,4);return n;}
static int localSlot(BtlTaskList *l,unsigned capacity,const void *p){unsigned i;for(i=0;i<capacity;i++)if(p==l->tasks+i)return i;return -1;}
static int list(BtlTaskList *l,unsigned capacity,unsigned stride,const void *cls,u64 *active,unsigned *count){
    BtlTask *p,*prev=NULL;u64 mask=0;unsigned n=0;int slot;
    if(!l || !l->tasks || !l->work || capacity>60)return 0;
    for(p=l->head;p;prev=p,p=p->next){
        if(++n>capacity || (slot=localSlot(l,capacity,p))<0 || (mask&(1ull<<slot)) || p->index!=slot || p->list!=l || p->prev!=prev || p->work!=(unsigned char *)l->work+slot*stride || (void *)p->cls!=cls || p->child)return 0;
        mask|=1ull<<slot;
    }
    if(prev!=l->tail)return 0;*active=mask;*count=n;return 1;
}
static unsigned *row(unsigned data[AUDIT_ROWS][AUDIT_WORDS],unsigned *count,unsigned type,unsigned tick,unsigned phase){
    unsigned *p;if(*count>=AUDIT_ROWS)return NULL;p=data[(*count)++];memset(p,0,AUDIT_WORDS*4);p[0]=type;p[1]=tick;p[2]=phase;return p;
}
static int group(EftSet *s,unsigned part,unsigned *relative){
    unsigned i;int found=-1;
    for(i=0;i<19;i++)if(s->head->mask&(1u<<i)){
        EftSetGroup *g=s->group+i;
        if(!g->entry || g->entry->kind!=i || (unsigned)g->firstPart+g->entry->nParts>s->head->nParts)return -2;
        if(part>=g->firstPart && part<(unsigned)g->firstPart+g->entry->nParts){if(found>=0)return -2;found=i;*relative=part-g->firstPart;}
    }
    return found;
}
int TagCheckpointEffectsAudit(unsigned tick,unsigned phase){
    unsigned data[AUDIT_ROWS][AUDIT_WORDS],rows=0,*out,*summary;
    unsigned char before[2528],after[2528];u64 spriteActive,emitterActive,parentActive;
    unsigned sprites,emitters,parents=0,layers=0,slots=0,actor,i,j,ordinal,error=1;
    BtlTask *p;int slot;
    if(!Port_CheckpointEffectAuditEnabled())return 1;
    if(!gBtlScene || !gEftPtcl || !gEftSprAnimPool || !Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)before))goto fail;
    error=2;if(!list(gEftPtclList,60,sizeof(EftUPtclWork),gEftPtclClass,&emitterActive,&emitters) || !list(gEftAnimPartList,32,sizeof(EftAnimPart),gEftAnimPartClass,&spriteActive,&sprites))goto fail;
    summary=row(data,&rows,0,tick,phase);if(!summary)goto fail;
    error=3;
    for(actor=0;actor<(unsigned)TagTeam_Count();actor++){
        BtlTaskList *l=EftChar_GetList(actor,3);unsigned count;
        /* Compare actual replayed flight, independent of task addresses. */
        for(i=1;i<=2;i++){
            BtlTaskList *shots=EftChar_GetList(actor,i);
            unsigned capacity=i==1?20:10;
            if(!shots || !shots->tasks || !shots->work)goto fail;
            ordinal=0;
            for(p=shots->head;p;p=p->next){
                EftKiBlast *shot;
                if(++ordinal>capacity || (slot=localSlot(shots,capacity,p))<0 ||
                   p->list!=shots || p->index!=slot)goto fail;
                if((void *)p->cls!=&gEftKiBlastClass)continue;
                if(p->work!=(unsigned char *)shots->work+slot*sizeof(EftKiBlast))goto fail;
                shot=p->work;
                out=row(data,&rows,5,tick,phase);if(!out)goto fail;
                summary[11]++;
                out[3]=actor;out[4]=i;out[5]=slot;out[6]=shot->life;out[7]=shot->flags;
                memcpy(out+8,&shot->pose.pos,12);memcpy(out+11,&shot->pose.dir,12);
                out[14]=bits(shot->radius);out[15]=shot->mask;
            }
        }
        if(!list(l,10,sizeof(EftBlastCharge),&gEftBlastChargeClass,&parentActive,&count))goto fail;
        ordinal=0;
        for(p=l->head;p;p=p->next,ordinal++){
            EftBlastCharge *w=p->work;EftSetState *s=(EftSetState *)&w->state;EftSet *set=(EftSet *)w->set;
            if(w->arg.objId!=(s32)actor || !set || !set->head || set->head->nParts>40)goto fail;
            out=row(data,&rows,1,tick,phase);if(!out)goto fail;parents++;
            out[3]=actor;out[4]=ordinal;out[5]=p->index;out[6]=w->arg.node;out[7]=w->flags;out[8]=w->mask;out[9]=w->arg.unk18;out[10]=w->arg.unk1C;out[11]=bits(w->scale);out[12]=bits(w->life);out[13]=set->head->nParts;out[14]=p->bits;out[15]=p->tag;
            for(i=0;i<2;i++)for(j=0;j<40;j++)if(s->handle[i][j]){
                void *h=s->handle[i][j];unsigned relative=0;int kind=0,match=0,g=group(set,j,&relative);
                if(g==-2)goto fail;
                slot=localSlot(gEftPtclList,60,h);if(slot>=0 && (emitterActive&(1ull<<slot)))kind=1;
                if(!kind){slot=localSlot(gEftAnimPartList,32,h);if(slot>=0 && (spriteActive&(1ull<<slot)))kind=2;}
                if(kind==2 && g==14){
                    EftAnimPart *sw=((BtlTask *)h)->work;EftSprAnim *anim=(EftSprAnim *)sw;EftSetGroup *gr=set->group+14;EftSetDef *d;
                    unsigned pair=gr->firstPair+relative,texture;
                    if(!set->parts || pair>=40 || j>=set->head->nParts)goto fail;d=set->parts+j;texture=gr->catFirst+d->res;
                    if(gr->cat!=0 || !set->array[0] || d->res>=gr->entry->nRes || set->count[0]<0 || texture>=(unsigned)set->count[0])goto fail;
                    match=sw->arg.chr==(s32)actor && sw->arg.tex==(void *)set->pair[pair].a && sw->arg.res==(void *)(set->array[0]+texture*0x208) && anim->pack==sw->arg.tex && (void *)anim->tex==sw->arg.res;
                }
                out=row(data,&rows,2,tick,phase);if(!out)goto fail;
                out[3]=actor;out[4]=ordinal;out[5]=i;out[6]=j;out[7]=g;out[8]=relative;out[9]=kind;out[10]=kind?slot:~0u;out[11]=s->flag[j];out[12]=bits(s->unk168[j]);out[13]=match;
            }
        }
    }
    error=4;ordinal=0;
    for(p=gEftAnimPartList->head;p;p=p->next,ordinal++){
        EftAnimPart *w=p->work;EftSprAnim *a=(EftSprAnim *)w;int animSlot=-1;
        for(i=0;i<32;i++)if(a->slot==gEftSprAnimPool+i){animSlot=i;break;}
        if(animSlot<0 || !a->slot->used || !a->pack || a->pack->layerCount>16 || a->pack!=w->arg.tex || (void *)a->tex!=w->arg.res)goto fail;
        out=row(data,&rows,3,tick,phase);if(!out)goto fail;
        out[3]=w->arg.chr;out[4]=ordinal;out[5]=p->index;out[6]=animSlot;out[7]=a->pack->layerCount;out[8]=w->flags;out[9]=w->type;out[10]=bits(w->delay);out[11]=bits(w->life);out[12]=bits(w->hold);out[13]=bits(w->fade);out[14]=w->arg.mode;out[15]=a->slot->used;
        layers+=a->pack->layerCount;
        for(i=0;i<a->pack->layerCount;i++){
            EftSprLayer *s=a->slot->layer+i;out=row(data,&rows,4,tick,phase);if(!out)goto fail;
            out[3]=w->arg.chr;out[4]=ordinal;out[5]=i;out[6]=bits(s->frame);out[7]=bits(s->time);out[8]=s->flags;out[9]=s->loops;out[10]=s->rand1;out[11]=s->rand2;out[12]=bits(s->fadeLeft);out[13]=bits(s->alpha);out[14]=bits(s->speed);out[15]=s->def==a->pack->layer+i;
        }
    }
    for(i=0;i<32;i++)if(gEftSprAnimPool[i].used)slots++;
    error=5;if(!Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) || memcmp(before,after,sizeof(before)))goto fail;
    summary[3]=TagTeam_Count();summary[4]=parents;summary[5]=sprites;summary[6]=layers;summary[7]=emitters;summary[8]=gEftPtcl->used;summary[9]=1;summary[10]=slots;
    error=6;if(!Port_CheckpointEffectAuditWrite((u32)data,rows))goto fail;return 1;
fail:
    /* A transformation can temporarily leave the charge/sprite graph
       outside the audit schema. Never submit a partial effects proof.
       The live server can wait for the next complete sample. */
    if(phase==1 && (error==3 || error==4)){
        extern int TagNet_PersistentFfa(void);
        if(TagNet_PersistentFfa() && Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) && !memcmp(before,after,sizeof(before))){
            Port_CheckpointEffectAuditError(tick,phase,error+100);
            return 1;
        }
    }
    Port_CheckpointEffectAuditError(tick,phase,error);return 0;
}
#endif
