/* Opt-in local round trip. Restores the original native bytes before returning;
   this neither constructs missing emitters nor imports another client's pool. */
#ifdef PORT
#include "battle/tag_checkpoint_particles_native.h"
#include "battle/eft_ae.h"
#include <string.h>
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList;extern void *gEftPtclClass[6];
extern s32 Port_CheckpointParticlesEnabled(void),Port_CheckpointParticlesCodec(u32,u32,u32);
extern void Port_CheckpointParticlesReport(u32,u32,u32);
int TagCheckpointParticles_Probe(void){
    EftUPtclWork *map[TC_PARTICLES_EMITTERS];BtlTask *task,*prev=NULL;
    TcParticles saved,decoded,again;EftUPtcl original[TC_PARTICLES_CAPACITY];EftUPtclMgr manager;
    struct {EftUPtcl *head,*tail;s16 count;} links[TC_PARTICLES_EMITTERS];
    unsigned count=0,i,j;int ok=0;
    if(!Port_CheckpointParticlesEnabled())return 1;
    if(sizeof(EftUPtcl)!=0x130 || sizeof(EftUPtclWork)!=0x250 || !gEftPtcl || !gEftPtclList || !gEftPtclList->tasks || !gEftPtclList->work)return 0;
    for(task=gEftPtclList->head;task;prev=task,task=task->next){
        if(count>=TC_PARTICLES_EMITTERS)return 0;
        for(j=0;j<TC_PARTICLES_EMITTERS;j++)if(task==gEftPtclList->tasks+j)break;
        if(j==TC_PARTICLES_EMITTERS || task->index!=j || task->prev!=prev || task->list!=gEftPtclList || (void *)task->cls!=(void *)gEftPtclClass || task->work!=(unsigned char *)gEftPtclList->work+j*sizeof(EftUPtclWork))return 0;
        map[count++]=task->work;
    }
    if(prev!=gEftPtclList->tail || !TagCheckpointParticles_Capture(gEftPtcl,map,count,&saved) || !Port_CheckpointParticlesCodec((u32)&saved,(u32)&decoded,sizeof(saved)))return 0;
    manager=*gEftPtcl;memcpy(original,gEftPtcl->pool,sizeof(original));
    for(i=0;i<count;i++){links[i].head=map[i]->head;links[i].tail=map[i]->tail;links[i].count=map[i]->count;map[i]->head=map[i]->tail=NULL;map[i]->count=0;}
    for(i=0;i<TC_PARTICLES_CAPACITY;i++)gEftPtcl->pool[i].flags=0;
    gEftPtcl->next=(gEftPtcl->next+1)%TC_PARTICLES_CAPACITY;gEftPtcl->used=0;
    ok=TagCheckpointParticles_Apply(&decoded,gEftPtcl,map,count) && TagCheckpointParticles_Capture(gEftPtcl,map,count,&again) && !memcmp(&saved,&again,sizeof(saved));
    /* Free slots' stale bytes/links are local, so put back the exact originals. */
    memcpy(manager.pool,original,sizeof(original));*gEftPtcl=manager;
    for(i=0;i<count;i++){map[i]->head=links[i].head;map[i]->tail=links[i].tail;map[i]->count=links[i].count;}
    Port_CheckpointParticlesReport(ok,count,saved.used);return ok;
}
#endif
