/* Opt-in trusted local charged-effect reconstruction. No room admission path. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_restore.h"
#include "battle/btl_scene.h"
#include "battle/tag_team.h"
#include "battle/eft_r.h"
#include "battle/eft_i.h"
#include "battle/eft_aa.h"
#include "battle/eft_z.h"
#include "battle/eft_y.h"
#include "battle/effect_capacity.h"
#include "../../port/include/tag_checkpoint_charge_graph.h"
#include <string.h>
extern BtlTaskList *gEftPtclList,*gEftAnimPartList;extern void *gEftAnimPartClass[6],*D_002C40F0[6];
extern EftSprSlot *gEftSprAnimPool;extern EftRClass gEftBlastChargeClass;
extern void *EftChar_GetList(s32,s32);extern int TagCheckpointEmitterContext(unsigned,TcEmitterResourceContext *);
extern BtlTask *BtlTaskList_AddTail(BtlTaskList *,BtlTaskCls *,void *);extern void BtlTask_Kill(BtlTask *);
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32),Port_CheckpointRngRead(u32,u32,u32,u32);
extern s32 Port_CheckpointChargeGraphMode(void),Port_CheckpointChargeGraphTransfer(u32,u32,u32,u32);
extern void Port_CheckpointChargeGraphReport(u32,u32,u32,u32);
extern s32 Battle_GetStage(void);
typedef struct Resource {TcEmitterResourceContext context;EftSprPack *pack;void *res,*a,*b;unsigned relative;u32 hash[2];} Resource;
static int rng(u8 *p,int write){return gBtlScene && (write?Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p):Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p));}
static int zeros(const void *p,unsigned n){const u8 *a=p;unsigned i;for(i=0;i<n;i++)if(a[i])return 0;return 1;}
static u64 hash(u64 h,const void *p,unsigned n){const u8 *a=p;unsigned i;for(i=0;i<n;i++){h^=a[i];h*=1099511628211ull;}return h;}
static void hashOut(u64 h,u32 *out){out[0]=h;out[1]=h>>32;}
static void taskCapture(const BtlTask *t,u32 *p){p[0]=t->bits;p[1]=t->chr;p[2]=t->tag;p[3]=(u16)t->unk8;p[4]=t->unkA;p[5]=t->unkB;p[6]=p[7]=0;memcpy(p+8,&t->pos,16);}
static void taskApply(BtlTask *t,const u32 *p){t->bits=p[0];t->chr=p[1];t->tag=p[2];t->unk8=p[3];t->unkA=p[4];t->unkB=p[5];/* Unknown task lanes remain receiver-local. */memcpy(&t->pos,p+8,16);}
static int slot(BtlTaskList *l,unsigned cap,BtlTask *p){unsigned i;if(!l || !l->tasks)return -1;for(i=0;i<cap;i++)if(l->tasks+i==p)return i;return -1;}
static int checkList(BtlTaskList *l,unsigned cap,unsigned stride,const void *cls,unsigned *count){
 BtlTask *p,*prev=NULL;u64 seen=0;unsigned n=0;int i;
 if(!l || !l->tasks || !l->work || cap>60)return 0;
 for(p=l->head;p;prev=p,p=p->next){if(++n>cap || (i=slot(l,cap,p))<0 || (seen&(1ull<<i)) || p->index!=i || p->list!=l || p->prev!=prev || p->work!=(u8 *)l->work+i*stride || (void *)p->cls!=cls || p->child || (p->bits&1))return 0;seen|=1ull<<i;}
 if(prev!=l->tail)return 0;*count=n;return 1;
}
static int empty(BtlTaskList *l,unsigned cap,unsigned stride){
 BtlTask *p;u64 seen=0;unsigned n=0,i;
 if(!l || !l->tasks || !l->work || l->head || l->tail || cap>60)return 0;
 for(i=0;i<cap;i++)if(l->tasks[i].index!=i || l->tasks[i].list!=l || l->tasks[i].child || l->tasks[i].work!=(u8 *)l->work+i*stride)return 0;
 for(p=l->free;p;p=p->nextFree){int at=slot(l,cap,p);if(at<0 || (seen&(1ull<<at)) || ++n>cap)return 0;seen|=1ull<<at;}
 return n==cap;
}
static int group(EftSet *s,unsigned part,unsigned *relative){unsigned i;int found=-1;if(!s || !s->head || s->head->nParts>40 || !s->parts || part>=s->head->nParts)return -1;
 for(i=0;i<19;i++)if(s->head->mask&(1u<<i)){EftSetGroup *g=s->group+i;if(!g->entry || g->entry->kind!=i || (unsigned)g->firstPart+g->entry->nParts>s->head->nParts)return -1;
  if(part>=g->firstPart && part<(unsigned)g->firstPart+g->entry->nParts){if(found>=0)return -1;found=i;*relative=part-g->firstPart;}}
 return found;
}
extern void *gEftCharKindClass[11];
/* Only these default managers have the single generic EftSet layout. Special
   ki managers and the shock manager must never be interpreted as that layout. */
static int setResource(unsigned actor,unsigned manager,TcEmitterResourceContext *c,u32 *out){
 BtlTaskList *l;EftRMgr *m;u64 h;
 if(manager!=0 && manager!=1 && manager!=2 && manager!=3 && manager!=5 && manager!=7)return 0;
 if(!(l=EftChar_GetList(actor,manager)) || !l->parent || (void *)l->parent->cls!=gEftCharKindClass[manager] || !(m=l->parent->work) || !m->set)return 0;
 c->actor=actor;c->chara=BtlCharApi_GetChara(actor);c->costume=BtlCharApi_GetCostume(actor);c->manager=manager;c->set=(EftSet *)m->set;
 if(!c->set->head || !c->set->parts || c->set->head->nParts>40)return 0;
 h=hash(14695981039346656037ull,c->set->head,sizeof(EftSetHead));h=hash(h,c->set->parts,c->set->head->nParts*sizeof(EftSetDef));hashOut(h,out);return 1;
}
static int parentResource(unsigned actor,TcEmitterResourceContext *c,u32 *out){return setResource(actor,3,c,out);}
static int leafResourceSet(const TcChargeParent *parent,const TcChargeLeaf *leaf,Resource *r,unsigned manager){
 EftSet *s;EftSetGroup *g;EftSetDef *d;unsigned relative,pair,texture,i;u64 h;
 if(!setResource(parent->actor,manager,&r->context,r->hash) || memcmp(r->hash,parent->hash,8))return 0;s=r->context.set;
 if(group(s,leaf->part,&relative)!=(int)leaf->kind)return 0;g=s->group+leaf->kind;d=s->parts+leaf->part;pair=g->firstPair+relative;texture=g->catFirst+d->res;
 if(pair>=40 || d->res>=g->entry->nRes)return 0;r->relative=relative;r->a=s->pair[pair].a;r->b=s->pair[pair].b;r->pack=NULL;
 h=hash(14695981039346656037ull,d,sizeof(*d));
 if(leaf->kind==14){
  EftSprKey *keys;EftSprPack *p=(EftSprPack *)r->a;
  if(g->cat!=0 || !s->array[0] || s->count[0]<1 || texture>=(unsigned)s->count[0] || !p || p->magic!=0x30303056u || !p->layerCount || p->layerCount>16 || p->keysOfs<32+32*p->layerCount || p->keysOfs>1048576)return 0;
  r->res=s->array[0]+texture*0x208;r->pack=p;keys=(EftSprKey *)((u8 *)p+p->keysOfs);h=hash(h,p,32);
  for(i=0;i<p->layerCount;i++){EftSprLayerDef *ld=p->layer+i;if(!ld->keyCount || (ld->keys && ld->keys!=keys))return 0;h=hash(h,ld,20);h=hash(h,(u8 *)ld+24,8);h=hash(h,keys,ld->keyCount*sizeof(EftSprKey));keys+=ld->keyCount;}
 }else if(leaf->kind==16){
  if(g->cat!=1 || !s->array[1] || s->count[1]<1 || texture>=(unsigned)s->count[1] || !r->a || !r->b)return 0;
  r->res=s->array[1]+texture*0x108;h=hash(h,r->a,sizeof(EftLineDef));h=hash(h,r->b,sizeof(EftLineDef2));
 }else return 0;
 hashOut(h,r->hash);return 1;
}
static int leafResource(const TcChargeParent *parent,const TcChargeLeaf *leaf,Resource *r){return leafResourceSet(parent,leaf,r,3);}
extern void Port_CheckpointDetachedCandidate(unsigned,unsigned,unsigned,unsigned);
/* Read-only attribution. Unknown/ambiguous resources remain rejected. */
static void diagnoseDetached(BtlTask *t,unsigned actor,unsigned kind){
 static const unsigned managers[]={0,1,2,3,5,7};unsigned m,j,relative,matches;TcChargeParent p;TcChargeLeaf l;Resource r;TcEmitterResourceContext c;
 for(m=0;m<sizeof(managers)/sizeof(managers[0]);m++){
  memset(&p,0,sizeof(p));p.actor=actor;if(!setResource(actor,managers[m],&c,p.hash))continue;matches=0;
  for(j=0;j<c.set->head->nParts;j++){
   if(group(c.set,j,&relative)!=(int)kind)continue;
   memset(&l,0,sizeof(l));l.kind=kind;l.part=j;if(!leafResourceSet(&p,&l,&r,managers[m]))continue;
   if(kind==14){EftAnimPart *w=t->work;if(w->arg.tex==r.pack && w->arg.res==r.res)matches++;}
   else {EftBill *w=t->work;if(w->arg.res==r.res && w->arg.def==r.a && w->arg.unk38==r.b)matches++;}
  }
  Port_CheckpointDetachedCandidate(actor,managers[m],matches,((BtlTaskList *)EftChar_GetList(actor,managers[m]))->head!=NULL);
 }
}
static int parentCapture(BtlTask *t,TcChargeParent *out){
 EftBlastCharge *w=t->work;EftSetState *s=(EftSetState *)&w->state;EftEmitNodes *nodes=(EftEmitNodes *)&w->nodes;TcEmitterResourceContext c;unsigned i,j;EftEmitNode *node;
 if(t->unkC || t->unk3C || nodes->unkC || !parentResource(w->arg.objId,&c,out->hash) || (void *)w->set!=(void *)c.set || !zeros(w->unk578,sizeof(w->unk578)))return 0;
 out->actor=c.actor;out->chara=c.chara;out->costume=c.costume;taskCapture(t,out->task);
 memcpy(out->word,&w->pos,32);memcpy(out->word+8,&w->arg.pos,16);out->word[12]=w->arg.node;out->word[13]=w->arg.unk18;out->word[14]=w->arg.unk1C;
 for(i=0;i<40;i++)out->word[15+i/4]|=(u32)s->flag[i]<<(8*(i%4));
 memcpy(out->word+25,s->unk168,160);memcpy(out->word+65,s->unk208,160);memcpy(out->word+105,&s->unk2A8,32);
 out->word[113]=nodes->flags;out->word[114]=nodes->flagsC;out->word[115]=nodes->fixed;out->word[116]=nodes->unkC;
 for(i=0;i<18;i++){node=i<12?&nodes->n[i/2][i%2]:&nodes->c[i-12];if(!zeros(node->pad,sizeof(node->pad)))return 0;out->word[117+i*5]=node->id;memcpy(out->word+118+i*5,&node->pos,16);}
 out->word[207]=w->flags;out->word[208]=w->unk564;memcpy(out->word+209,&w->scale,16);return 1;
}
static void parentApply(BtlTask *t,const TcChargeParent *in){
 EftBlastCharge *w=t->work;EftSetState *s=(EftSetState *)&w->state;EftEmitNodes *nodes=(EftEmitNodes *)&w->nodes;unsigned i;EftEmitNode *node;
 taskApply(t,in->task);memcpy(&w->pos,in->word,32);memcpy(&w->arg.pos,in->word+8,16);w->arg.node=in->word[12];w->arg.unk18=in->word[13];w->arg.unk1C=in->word[14];
 for(i=0;i<40;i++)s->flag[i]=in->word[15+i/4]>>(8*(i%4));memcpy(s->unk168,in->word+25,160);memcpy(s->unk208,in->word+65,160);memcpy(&s->unk2A8,in->word+105,32);
 nodes->flags=in->word[113];nodes->flagsC=in->word[114];nodes->fixed=in->word[115];nodes->unkC=in->word[116];
 for(i=0;i<18;i++){node=i<12?&nodes->n[i/2][i%2]:&nodes->c[i-12];node->id=in->word[117+i*5];memcpy(&node->pos,in->word+118+i*5,16);}
 w->flags=in->word[207];w->unk564=in->word[208];memcpy(&w->scale,in->word+209,16);
}
static int leafCapture(BtlTask *t,const TcChargeParent *parent,TcChargeLeaf *out){
 Resource r;unsigned i;u32 *p=out->word;if(t->unkC || t->unk3C || !leafResource(parent,out,&r))return 0;memcpy(out->hash,r.hash,8);taskCapture(t,out->task);
 if(out->kind==14){EftAnimPart *w=t->work;EftSprAnim *a=(EftSprAnim *)w;int local=-1;
  for(i=0;i<32;i++)if(a->slot==gEftSprAnimPool+i){local=i;break;}
  if(local<0 || !a->slot->used || w->arg.chr!=(s32)parent->actor || w->arg.tex!=r.pack || w->arg.res!=r.res || a->pack!=r.pack || (void *)a->tex!=r.res || w->taskId!=t->index || !zeros(w->arg.unkC,4) || !zeros(w->arg.unk3C,4))return 0;
  memcpy(p,&w->arg.pos,32);p[8]=w->arg.mode;memcpy(p+9,&w->arg.life,4);memcpy(p+10,&w->arg.size,4);p[11]=w->type;p[12]=a->drawFlags;memcpy(p+13,&a->pos,64);p[29]=w->flags;memcpy(p+30,&w->delay,20);p[35]=a->slot->flag;out->layers=a->pack->layerCount;
  for(i=0;i<out->layers;i++){EftSprLayer *l=a->slot->layer+i;if(l->def!=a->pack->layer+i || !zeros(l->unk54,12))return 0;memcpy(out->layer[i],l,80);}
 }else {EftBill *w=t->work;
  if(w->arg.chr!=(s32)parent->actor || w->arg.res!=r.res || w->arg.def!=r.a || w->arg.unk38!=r.b || !zeros(w->unkB5,2))return 0;
  memcpy(p,&w->arg.pos,32);p[8]=w->arg.unk24;memcpy(p+9,&w->arg.life,8);p[11]=w->type;memcpy(p+12,&w->key,80);memcpy(p+32,&w->color,32);p[40]=w->flags;p[41]=w->frame;p[42]=w->frameCount;memcpy(p+43,&w->du,88);
 }
 return 1;
}
static void leafApply(BtlTask *t,const TcChargeLeaf *in){const u32 *p=in->word;unsigned i;taskApply(t,in->task);
 if(in->kind==14){EftAnimPart *w=t->work;EftSprAnim *a=(EftSprAnim *)w;
  memcpy(&w->arg.pos,p,32);w->arg.mode=p[8];memcpy(&w->arg.life,p+9,4);memcpy(&w->arg.size,p+10,4);w->type=p[11];a->drawFlags=p[12];memcpy(&a->pos,p+13,64);w->flags=p[29];memcpy(&w->delay,p+30,20);a->slot->flag=p[35];
  for(i=0;i<in->layers;i++)memcpy(a->slot->layer+i,in->layer[i],80);
 }else {EftBill *w=t->work;memcpy(&w->arg.pos,p,32);w->arg.unk24=p[8];memcpy(&w->arg.life,p+9,8);w->type=p[11];memcpy(&w->key,p+12,80);memcpy(&w->color,p+32,32);w->flags=p[40];w->frame=p[41];w->frameCount=p[42];memcpy(&w->du,p+43,88);}
}
extern void Port_CheckpointDetachedReport(unsigned,unsigned,unsigned,unsigned);
/* Resolve an unowned leaf through its actual fighter's checked local resource
   table. Ambiguous aliases or an active parent for that owner stay unsupported. */
static int detached(TcChargeGraph *s,BtlTask *t,unsigned kind){
 TcChargeParent owner,*p;TcEmitterResourceContext c;TcChargeLeaf leaf,chosen;
 Resource res;unsigned actor,i,j,relative,matches=0,index,bank;EftSet *set;
 actor=kind==14?((EftAnimPart *)t->work)->arg.chr:((EftBill *)t->work)->arg.chr;
 if(actor>=(unsigned)TagTeam_Count())return 0;
 memset(&owner,0,sizeof(owner));if(!parentResource(actor,&c,owner.hash))return 0;
 owner.actor=actor;owner.chara=c.chara;owner.costume=c.costume;owner.task[6]=TC_CG_RESOURCE_ONLY;set=c.set;
 index=s->parents;for(i=0;i<s->parents;i++)if(s->parent[i].actor==actor){index=i;break;}
 if(index<s->parents && s->parent[index].task[6]!=TC_CG_RESOURCE_ONLY)return 0;
 for(j=0;j<set->head->nParts;j++){
  if(group(set,j,&relative)!=(int)kind)continue;
  memset(&leaf,0,sizeof(leaf));leaf.parent=index;leaf.part=j;leaf.kind=kind;
  if(!leafResource(&owner,&leaf,&res))continue;
  if(kind==14){EftAnimPart *w=t->work;if(w->arg.tex!=res.pack || w->arg.res!=res.res)continue;}
  else {EftBill *w=t->work;if(w->arg.res!=res.res || w->arg.def!=res.a || w->arg.unk38!=res.b)continue;}
  chosen=leaf;matches++;
 }
 if(matches!=1 || s->leaves>=92 || (index==s->parents && s->parents>=15)){diagnoseDetached(t,actor,kind);Port_CheckpointDetachedReport(0,actor,kind,matches);return 0;}
 if(index==s->parents){s->parent[index]=owner;s->parents++;}p=s->parent+index;
 for(bank=0;bank<2;bank++)if(!p->handle[40*bank+chosen.part])break;
 if(bank==2)return 0;chosen.bank=bank;
 if(!leafCapture(t,p,&chosen))return 0;
 s->leaf[s->leaves]=chosen;p->handle[40*bank+chosen.part]=0x10000u|(++s->leaves);
 Port_CheckpointDetachedReport(1,actor,kind,matches);return 1;
}
static int captureWithMask(TcChargeGraph *out,BtlTask *const *emitter,unsigned emitters,u64 external){
 TcChargeGraph s;BtlTaskList *bill=gEftBillList;BtlTask *p,*child;unsigned nSprites,nBills,nParent,actor,i,j,k,found,rel;int kind;BtlTask *represented[92]={0};
 if(emitters>60 || !checkList(gEftAnimPartList,32,sizeof(EftAnimPart),gEftAnimPartClass,&nSprites) || !checkList(bill,60,sizeof(EftBill),D_002C40F0,&nBills))return 0;
 memset(&s,0,sizeof(s));s.emitters=emitters;
 for(actor=0;actor<(unsigned)TagTeam_Count();actor++){
  BtlTaskList *list=EftChar_GetList(actor,3);if(!checkList(list,10,sizeof(EftBlastCharge),&gEftBlastChargeClass,&nParent) || nParent>1)return 0;
  for(p=list->head;p;p=p->next){TcChargeParent *parent;EftSetState *state;EftSet *set;
   if(s.parents>=15 || EftCharSlot_Get1(actor)!=p)return 0;parent=s.parent+s.parents;state=(EftSetState *)&((EftBlastCharge *)p->work)->state;set=(EftSet *)((EftBlastCharge *)p->work)->set;
   if(!parentCapture(p,parent))return 0;
   for(i=0;i<2;i++)for(j=0;j<40;j++)if((child=state->handle[i][j])){
    found=0;for(k=0;k<emitters;k++)if(child==emitter[k]){parent->handle[40*i+j]=k+1;found++;}
    if(found){TcEmitterResource checked;TcEmitterResourceContext c;
     if(found!=1 || group(set,j,&rel)!=5 || !TagCheckpointEmitterContext(actor,&c) || !TagCheckpointEmitterResource_Capture(&c,rel,child->work,&checked))return 0;continue;}
    kind=group(set,j,&rel);if(s.leaves>=92 || (kind!=14 && kind!=16))return 0;
    {TcChargeLeaf *leaf=s.leaf+s.leaves;BtlTaskList *l=kind==14?gEftAnimPartList:bill;unsigned cap=kind==14?32:60;int at=slot(l,cap,child);BtlTask *check;found=0;
     for(check=l->head;check;check=check->next)if(check==child)found++;
     if(at<0 || found!=1)return 0;leaf->parent=s.parents;leaf->bank=i;leaf->part=j;leaf->kind=kind;
     if(!leafCapture(child,parent,leaf))return 0;represented[s.leaves]=child;parent->handle[40*i+j]=0x10000u|(++s.leaves);
    }
   }
   s.parents++;
  }
 }
 for(kind=14;kind<=16;kind+=2)for(p=(kind==14?gEftAnimPartList:bill)->head;p;p=p->next){
  for(i=0;i<s.leaves;i++)if(represented[i]==p)break;
  if(i==s.leaves){unsigned at=s.leaves;if(!detached(&s,p,kind))return 0;represented[at]=p;}
 }
 found=0;for(i=0;i<s.leaves;i++)if(s.leaf[i].kind==14)found++;if(found!=nSprites || s.leaves-found!=nBills || !TcChargeGraph_ValidExternal(&s,external))return 0;*out=s;return 1;
}
static int capture(TcChargeGraph *out,BtlTask *const *emitter,unsigned emitters){return captureWithMask(out,emitter,emitters,0);}
/* All snapshots below are receiver-local transaction backups, never wire data. */
typedef struct Backup {BtlTaskList list;BtlTask task[60];unsigned char work[60*sizeof(EftBill)];} Backup;
static void backup(Backup *b,BtlTaskList *l,unsigned cap,unsigned stride){b->list=*l;memcpy(b->task,l->tasks,cap*sizeof(BtlTask));memcpy(b->work,l->work,cap*stride);}
static void undo(Backup *b,BtlTaskList *l,unsigned cap,unsigned stride){memcpy(b->list.tasks,b->task,cap*sizeof(BtlTask));memcpy(b->list.work,b->work,cap*stride);*l=b->list;}
static int unchanged(const Backup *b,BtlTaskList *l,unsigned cap,unsigned stride){return !memcmp(&b->list,l,sizeof(*l)) && !memcmp(b->task,l->tasks,cap*sizeof(BtlTask)) && !memcmp(b->work,l->work,cap*stride);}
extern s32 Port_CheckpointUndoRemember(u32,u32);
extern EftCharSlots *gEftCharSlot;
static int rememberList(BtlTaskList *l,unsigned cap,unsigned stride){return Port_CheckpointUndoRemember((u32)l,sizeof(*l)) && Port_CheckpointUndoRemember((u32)l->tasks,cap*sizeof(BtlTask)) && Port_CheckpointUndoRemember((u32)l->work,cap*stride);}
static int restore(const TcChargeGraph *s,BtlTask *const *emitters,unsigned count,const u8 *wanted,int failAfter){
 Resource res[92];TcEmitterResourceContext contexts[15];BtlTaskList *parents[15],*bill=gEftBillList;BtlTask *madeParent[15],*madeLeaf[92];
 Backup beforeParent[15],beforeSprite,beforeBill;EftSprSlot slots[32];EftSprKey *keys[92][16];
 u8 beforeRng[2528];unsigned i,j,np=0,nl=0,stage=1;TcChargeGraph again;int ok=0;
 if(!TcChargeGraph_Valid(s) || s->emitters!=count || !gEftSprAnimPool || !empty(gEftAnimPartList,32,sizeof(EftAnimPart)) || !empty(bill,60,sizeof(EftBill)) || !rng(beforeRng,1))goto early;
 for(i=0;i<32;i++)if(gEftSprAnimPool[i].used)goto early;
 for(i=0;i<s->parents;i++){
  u32 h[2];const TcChargeParent *p=s->parent+i;parents[i]=EftChar_GetList(p->actor,3);
  if(!empty(parents[i],10,sizeof(EftBlastCharge)) || EftCharSlot_Get1(p->actor) || !parentResource(p->actor,contexts+i,h) || contexts[i].chara!=p->chara || contexts[i].costume!=p->costume || memcmp(h,p->hash,8))goto early;
  for(j=0;j<80;j++)if(p->handle[j] && p->handle[j]<=60){unsigned k=p->handle[j]-1,rel;EftUPtclWork *w;
   TcEmitterResource checked;
   if(k>=count || !emitters[k] || !(w=emitters[k]->work) || w->arg.objId!=(s32)p->actor || group(contexts[i].set,j%40,&rel)!=5 || !TagCheckpointEmitterResource_Capture(contexts+i,rel,w,&checked))goto early;
  }
 }
 for(i=0;i<s->leaves;i++)if(!leafResource(s->parent+s->leaf[i].parent,s->leaf+i,res+i) || memcmp(res[i].hash,s->leaf[i].hash,8) || (s->leaf[i].kind==14 && res[i].pack->layerCount!=s->leaf[i].layers))goto early;
 if(!rememberList(gEftAnimPartList,32,sizeof(EftAnimPart)) || !rememberList(bill,60,sizeof(EftBill)) || !Port_CheckpointUndoRemember((u32)gEftSprAnimPool,32*sizeof(EftSprSlot)) || !Port_CheckpointUndoRemember((u32)gEftCharSlot,sizeof(*gEftCharSlot)))goto early;
 for(i=0;i<s->parents;i++)if(!rememberList(parents[i],10,sizeof(EftBlastCharge)))goto early;
 for(i=0;i<s->leaves;i++)if(res[i].pack)for(j=0;j<res[i].pack->layerCount;j++)if(!Port_CheckpointUndoRemember((u32)&res[i].pack->layer[j].keys,sizeof(res[i].pack->layer[j].keys)))goto early;
 for(i=0;i<s->parents;i++)backup(beforeParent+i,parents[i],10,sizeof(EftBlastCharge));
 backup(&beforeSprite,gEftAnimPartList,32,sizeof(EftAnimPart));backup(&beforeBill,bill,60,sizeof(EftBill));memcpy(slots,gEftSprAnimPool,sizeof(slots));
 for(i=0;i<s->leaves;i++)if(res[i].pack)for(j=0;j<res[i].pack->layerCount;j++)keys[i][j]=res[i].pack->layer[j].keys;
 stage=2;memset(madeParent,0,sizeof(madeParent));
 for(i=0;i<s->parents;i++){
  if(s->parent[i].task[6]==TC_CG_RESOURCE_ONLY){madeParent[i]=NULL;continue;}
  EftBlastChargeArg arg;memset(&arg,0,sizeof(arg));memcpy(&arg.pos,s->parent[i].word+8,16);arg.objId=s->parent[i].actor;arg.node=s->parent[i].word[12];arg.unk18=s->parent[i].word[13];arg.unk1C=s->parent[i].word[14];
  madeParent[i]=BtlTaskList_AddTail(parents[i],(BtlTaskCls *)&gEftBlastChargeClass,&arg);if(!madeParent[i])goto fail;np++;
  parentApply(madeParent[i],s->parent+i);
 }
 stage=3;
 for(i=0;i<s->leaves;i++){
  const TcChargeLeaf *l=s->leaf+i;const u32 *p=l->word;if(failAfter==(int)i)goto fail;
  if(l->kind==14){EftAnimPartArg arg;memset(&arg,0,sizeof(arg));arg.chr=s->parent[l->parent].actor;arg.mode=p[8];memcpy(&arg.life,p+9,4);memcpy(&arg.pos,p,32);memcpy(&arg.size,p+10,4);arg.tex=res[i].pack;arg.res=res[i].res;madeLeaf[i]=(BtlTask *)EftAnimPart_Create(&arg);}
  else {EftBillArg arg;memset(&arg,0,sizeof(arg));memcpy(&arg.pos,p,32);arg.chr=s->parent[l->parent].actor;arg.unk24=p[8];memcpy(&arg.life,p+9,8);arg.res=res[i].res;arg.def=res[i].a;arg.unk38=res[i].b;madeLeaf[i]=(BtlTask *)EftBill_Create(&arg);}
  if(!madeLeaf[i])goto fail;nl++;leafApply(madeLeaf[i],l);
 }
 if(failAfter==(int)s->leaves)goto fail;
 stage=4;
 for(i=0;i<s->parents;i++){
  if(s->parent[i].task[6]==TC_CG_RESOURCE_ONLY)continue;
  EftSetState *state=(EftSetState *)&((EftBlastCharge *)madeParent[i]->work)->state;
  for(j=0;j<80;j++){u32 h=s->parent[i].handle[j];state->handle[j/40][j%40]=!h?NULL:h<=60?emitters[h-1]:madeLeaf[(h&65535)-1];}
  EftCharSlot_Set1(s->parent[i].actor,madeParent[i]);
 }
 if(!rng((u8 *)wanted,0) || !capture(&again,emitters,count) || memcmp(s,&again,sizeof(again)))goto fail;
 Port_CheckpointChargeGraphReport(1,s->parents,s->leaves,4);return 1;
fail:
 for(i=0;i<nl;i++)BtlTask_Kill(madeLeaf[i]);for(i=0;i<s->parents;i++)if(madeParent[i])BtlTask_Kill(madeParent[i]);
 for(i=0;i<s->parents;i++){undo(beforeParent+i,parents[i],10,sizeof(EftBlastCharge));EftCharSlot_Clear1(s->parent[i].actor);}
 undo(&beforeSprite,gEftAnimPartList,32,sizeof(EftAnimPart));undo(&beforeBill,bill,60,sizeof(EftBill));memcpy(gEftSprAnimPool,slots,sizeof(slots));
 for(i=0;i<s->leaves;i++)if(res[i].pack)for(j=0;j<res[i].pack->layerCount;j++)res[i].pack->layer[j].keys=keys[i][j];
 if(!rng(beforeRng,0))return -1;
 for(i=0;i<s->parents;i++)if(!unchanged(beforeParent+i,parents[i],10,sizeof(EftBlastCharge)) || EftCharSlot_Get1(s->parent[i].actor))return -1;
 if(!unchanged(&beforeSprite,gEftAnimPartList,32,sizeof(EftAnimPart)) || !unchanged(&beforeBill,bill,60,sizeof(EftBill)) || memcmp(gEftSprAnimPool,slots,sizeof(slots)))return -1;
 for(i=0;i<s->leaves;i++)if(res[i].pack)for(j=0;j<res[i].pack->layerCount;j++)if(res[i].pack->layer[j].keys!=keys[i][j])return -1;
early:Port_CheckpointChargeGraphReport(0,s?s->parents:0,s?s->leaves:0,stage);return 0;
}
extern s32 Port_CheckpointCurrentGraph(u32,u32,u32,u32),Port_CheckpointInspectGraph(u32,u32,u32,u32);
/* Fresh prepared captures cannot omit a live per-character task just because
   it currently has no visible child. Only manager 3 is covered by this graph.
   Other global task families still require separate coverage before admission. */
extern void Port_CheckpointUnsupportedManager(unsigned,unsigned);
static int currentManagers(void){unsigned actor,kind;
 for(actor=0;actor<(unsigned)TagTeam_Count();actor++)for(kind=0;kind<10;kind++)if(kind!=3){
  BtlTaskList *l=EftChar_GetList(actor,kind);
  if(l && (l->head || l->tail)){Port_CheckpointUnsupportedManager(actor,kind);return 0;}
 }
 return 1;
}
int TagCheckpointEffectPlanGraph(BtlTask *const *emitter,unsigned count,u64 external,TcChargeGraph *out){return currentManagers() && captureWithMask(out,emitter,count,external);}
int TagCheckpointInspectGraph(BtlTask *const *emitter,unsigned count){TcChargeGraph s;return currentManagers() && capture(&s,emitter,count) && Port_CheckpointInspectGraph((u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count());}
int TagCheckpointCurrentGraph(BtlTask *const *emitter,unsigned count){TcChargeGraph s;return currentManagers() && capture(&s,emitter,count) && Port_CheckpointCurrentGraph((u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count());}
int TagCheckpointChargeGraph_Export(BtlTask *const *emitter,unsigned count){TcChargeGraph s;int mode=Port_CheckpointChargeGraphMode();if(!mode)return 1;if(mode!=1)return 0;
 if(!capture(&s,emitter,count) || !Port_CheckpointChargeGraphTransfer((u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count())){Port_CheckpointChargeGraphReport(0,0,0,0);return 0;}Port_CheckpointChargeGraphReport(1,s.parents,s.leaves,0);return 1;}
extern void Port_CheckpointChargeGraphRollbackReport(void);
int TagCheckpointChargeGraph_Restore(BtlTask *const *emitter,unsigned count,const u8 *wanted){TcChargeGraph s,bad;u8 before[2528],after[2528];int mode=Port_CheckpointChargeGraphMode();if(!mode)return 1;if(mode!=2 || !Port_CheckpointChargeGraphTransfer((u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count()) || !rng(before,1))return 0;
 if(!s.leaves){
  if(s.parents || count || s.emitters)return 0;
  return restore(&s,emitter,count,wanted,-1)==1;
 }
 bad=s;bad.leaf[bad.leaves-1].hash[0]^=1;
 if(restore(&bad,emitter,count,wanted,-1) || !rng(after,1) || memcmp(before,after,sizeof(before)))return 0;
 if(restore(&s,emitter,count,wanted,1) || !rng(after,1) || memcmp(before,after,sizeof(before)))return 0;
 Port_CheckpointChargeGraphRollbackReport();
 return restore(&s,emitter,count,wanted,-1)==1;
}
#endif
