/* Private, sequential-arrival prototype. One reliable ordered transfer at a
   time: newcomer -> host -> original guest. Slot activation is separate. */
enum { FX_IDLE,FX_WAIT,FX_WORK,FX_NEED,FX_FULL,FX_READY,FX_SENT,FX_DONE,FX_FAILED };
typedef struct {
 Peer *peer;
 unsigned offset;
 int requested,acked;
 Uint64 deadline;
} FfaSend;
static struct {
 FfaSend sends[RELAY_CAP+1];
 unsigned parallel;
 int enabled,state,tx,historySending,receivedFull,sentHistoryFile;
 unsigned historyIndex,historyOffset,historyAt;
 LjWarrior historical;
 LjPeer historicalPeer;
 unsigned len,offset,distributionFrame,prepareFrame;
 unsigned char recipe[MAX_PACKET-64];
 Peer *from,*to,*member[RELAY_CAP];
 unsigned members,abandoned;
 LjPeer peer;
 SDL_Thread *worker;
 SDL_AtomicInt done;
 Uint64 deadline;
} ffaX;
static int ffa_member(Peer *p){
 for(unsigned i=0;i<ffaX.members;i++)if(ffaX.member[i]==p)return (int)i;
 return -1;
}
static unsigned ffa_required_mask(void){return (1u<<(3+ffaX.members))-1;}
/* Prepare a cached fighter only while the battle registry is idle. */
static char ffaRoots[PORT_WARRIOR_SESSION_MAX][WNP_ROOT_SIZE];
static unsigned char ffaReplacementHash[32];
static int ffaCold;
/* Bounded chronological selections. Resource IDs are immutable for
   rollback. A returning package with the same digest reuses its ID. */
enum { FFA_SELECTIONS=16 };
static struct FfaSelection {
 unsigned id,at,len,lane;
 unsigned char *full;
 unsigned char hash[32],wire[MAX_PACKET];
} ffaHistory[FFA_SELECTIONS];
static unsigned ffaPreparedId[RELAY_CAP],ffaLastHostBind,ffaLane;
/* The private test clock is limited to 29 bits. Roster records carry
   the lane in the high three bits of their scheduled frame. */
static unsigned ffa_when(unsigned value){return value&((1u<<FFA_LANE_SHIFT)-1);}
static unsigned ffaPriorId,ffaPriorAt,ffaRosterSeen,ffaCount;
static unsigned ffaRootCount,ffaReplacement,ffaSwapFrame;
/* Session IDs are append-only. Each verified selection (including equipment)
   keeps its own immutable data for late receivers and rollback. */
static TlLoadout ffaLoadouts[PORT_WARRIOR_SESSION_MAX];
/* Nonzero timeline keys, separate from both session and native fighter IDs.
   Keep the native ID (including zero) intact in the actual battle member. */
enum { FFA_STOCK_KEY=1024, FFA_BOT_KEY=2048 };
static TlLoadout ffaStock[FFA_SELECTIONS];
static unsigned ffaModel[10],ffaCostume[10],ffaPackage[PORT_WARRIOR_SESSION_MAX];
static int ffaAuraMask=-1;
int TagNet_FfaWarmAura(void){
 return checkpointObserver && TagNet_PersistentFfa()?ffaAuraMask:-1;
}
/* Resolve only on the private receiver. Keep the original selection key
   and items so subsequent timeline updates don't reload the base form. */
int TagNet_FfaWarmModel(int actor,unsigned address){
 if(!checkpointObserver || replayLoaded || !TagNet_PersistentFfa() || ffaAuraMask<0)return 1;
 if((unsigned)actor>=10)return 0;
 TlLoadout *pick=(TlLoadout *)(uintptr_t)address;
 unsigned id=ffaModel[actor],base=pick->chara,costume=ffaCostume[actor];
 if(id==base && costume==(unsigned)pick->costume)return 1;
 if(id>=PORT_WARRIOR_SESSION_FIRST+PORT_WARRIOR_SESSION_MAX || costume>=4 || !PortGame_IsOnlineCharacter(id) || (int)costume>=PortGame_Costumes(id))return 0;
 if(base>=PORT_WARRIOR_SESSION_FIRST){
  unsigned a=base-PORT_WARRIOR_SESSION_FIRST,b=id-PORT_WARRIOR_SESSION_FIRST;
  if(a>=ffaRootCount || b>=ffaRootCount || !ffaPackage[a] || ffaPackage[a]!=ffaPackage[b])return 0;
 }else if(id>=250)return 0;
 fprintf(stderr,"FFA warm form actor=%d selected=%u active=%u costume=%u\n",actor,base,id,costume);
 pick->chara=id;pick->costume=costume;return 1;
}
void TagNet_FfaLoadout(int id,unsigned address){
 unsigned index=(unsigned)id-PORT_WARRIOR_SESSION_FIRST;
 if((unsigned)id-FFA_BOT_KEY<250){
  ((TlLoadout *)(uintptr_t)address)->chara=id-FFA_BOT_KEY;
  return;
 }
 if((unsigned)id-FFA_STOCK_KEY<FFA_SELECTIONS){
  memcpy((void *)(uintptr_t)address,&ffaStock[id-FFA_STOCK_KEY],sizeof(TlLoadout));
  return;
 }
 if(index<ffaRootCount && ffaLoadouts[index].chara==id)
  memcpy((void *)(uintptr_t)address,&ffaLoadouts[index],sizeof(TlLoadout));
}
static unsigned ffa_at(uint64_t at,unsigned *scheduled,unsigned lane){
 unsigned i=ffaCount;
 if(ffaLane==lane && ffaSwapFrame && at>=ffaSwapFrame){if(scheduled)*scheduled=ffaSwapFrame;return ffaReplacement;}
 while(i){
  struct FfaSelection *e=&ffaHistory[--i];
  if(e->lane==lane && e->at<=at){if(scheduled)*scheduled=e->at;return e->id;}
 }
 return 0;
}
static int ffa_models_changed(uint64_t a,uint64_t b){
 for(unsigned i=0;i<relay_count();i++)if(ffa_at(a,NULL,i)!=ffa_at(b,NULL,i))return 1;
 return 0;
}
static int ffa_reserve(const char *path){
 char roots[PORT_WARRIOR_SESSION_MAX][WNP_ROOT_SIZE];
 const char *list[PORT_WARRIOR_SESSION_MAX];int n,i;
 if(customWorldLive || customRoot[0] || PortWarriors_SessionActive())return 0;
 ffa_preload(path);
 if(ffaLocal.package.state!=WNT_VERIFIED || !WarriorNetPack_CreateRoom(customRoot))return 0;
 n=WarriorNetPack_Install(ffaLocal.package.data,ffaLocal.package.size,customRoot,0,roots,PORT_WARRIOR_SESSION_MAX);
 if(n<=0)return 0;
 for(i=0;i<n;i++)list[i]=roots[i];
 if(!PortWarriors_Session(list,n))return 0;
 memcpy(ffaRoots,roots,n*sizeof(*roots));ffaRootCount=n;ffaReplacement=ffaSwapFrame=0;
 memcpy(ffaReservedHash,ffaLocal.package.hash,32);ffaReserved=1;
 fprintf(stderr,"FFA reserved custom forms=%d\n",n);
 return 1;
}
/* Append to the private test registry. No loaded resource ID is reused.
   Keep the original roster through checkpoint replay. */
static int ffa_stage_replacement(WntReceive *r){
 const char *list[PORT_WARRIOR_SESSION_MAX];unsigned first=ffaRootCount,i,id=0;int n;
 if(!getenv("BT3_CHECKPOINT_SWAP_TEST") || (!ffaReserved && !ffaCold) ||
    (ffaReplacement && (!ffaCold || !ffaSwapFrame || ffaCount+1>=FFA_SELECTIONS)) ||
    !r->forms || r->state!=WNT_VERIFIED)return 0;
 /* Sharing resource bytes must not merge distinct timeline entries. */
 if(ffaReplacement && !memcmp(ffaReplacementHash,r->hash,32))id=ffaReplacement;
 for(i=0;i<ffaCount;i++)if(!memcmp(ffaHistory[i].hash,r->hash,32)){
  id=ffaHistory[i].id;break;
 }
 if(r->size==48 && !memcmp(r->data,"TTWSTK01",8)){
  if(!ffaCold || r->forms!=1 || WarriorNetPack_Check(r->data,r->size)!=1)return 0;
  if(!id){
   unsigned slot=ffaCount+(ffaReplacement!=0);
   if(slot>=FFA_SELECTIONS)return 0;
   TlLoadout *pick=&ffaStock[slot];
   pick->chara=get32(r->data+8);pick->costume=get32(r->data+12);
   for(i=0;i<8;i++)pick->items[i]=get32(r->data+16+4*i);
   id=FFA_STOCK_KEY+slot;
   fprintf(stderr,"FFA stock selection key=%u native=%d costume=%d\n",id,pick->chara,pick->costume);
  }
  goto staged;
 }
 if(!id && first+r->forms>PORT_WARRIOR_SESSION_MAX)return 0;
 if(first){
  if(!PortWarriors_SessionActive() || PortWarriors_Count()!=(int)first)return 0;
 }else if(!ffaCold || customRoot[0] || PortWarriors_SessionActive() ||
          !WarriorNetPack_CreateRoom(customRoot))return 0;
 if(!id){
  n=WarriorNetPack_Install(r->data,r->size,customRoot,first,ffaRoots+first,PORT_WARRIOR_SESSION_MAX-first);
  if(n!=(int)r->forms)return 0;
  for(i=0;i<first+r->forms;i++)list[i]=ffaRoots[i];
  if(!PortWarriors_Session(list,first+r->forms))return 0;
  unsigned selected=0;
  TlLoadout pick={0};
  /* WarriorNetPack_Install has validated the entire package and trailer. */
  if(r->size>=44 && !memcmp(r->data,"TTWFFA01",8)){
   const unsigned char *tail=r->data+r->size-44;
   selected=get32(tail+4);pick.costume=get32(tail+8);
   for(i=0;i<8;i++)pick.items[i]=get32(tail+12+4*i);
  }
  if(selected>=r->forms)return 0;
  for(i=0;i<r->forms;i++){
   pick.chara=PORT_WARRIOR_SESSION_FIRST+first+i;
   ffaLoadouts[first+i]=pick;ffaPackage[first+i]=first+1;
  }
  ffaRootCount+=r->forms;id=PORT_WARRIOR_SESSION_FIRST+first+selected;
  fprintf(stderr,"FFA verified loadout id=%u forms=%u costume=%d items=%d,%d,%d,%d,%d,%d,%d,%d\n",
          id,r->forms,pick.costume,pick.items[0],pick.items[1],pick.items[2],pick.items[3],
          pick.items[4],pick.items[5],pick.items[6],pick.items[7]);
 }else fprintf(stderr,"FFA reused verified character=%u\n",id);
staged:
 if(ffaReplacement){
  struct FfaSelection *prev=&ffaHistory[ffaCount++];
  prev->lane=ffaLane;prev->id=ffaReplacement;prev->at=ffaSwapFrame;
  memcpy(prev->hash,ffaReplacementHash,32);
  ffaPriorId=ffaReplacement;ffaPriorAt=ffaSwapFrame;ffaSwapFrame=0;
 }
 memcpy(ffaReplacementHash,r->hash,32);
 ffaReplacement=id;
 fprintf(stderr,"FFA staged replacement character=%u frame=%u\n",ffaReplacement,frame);
 return 1;
}
/* Only pause private intro progression. The native job queue must keep
   updating until the checkpoint occupant has actually been bound. */
static unsigned ffaDamagePending,ffaBotPending;
int TagNet_FfaDamagePending(void){
 return checkpointObserver && !replayLoaded && !replayError && frame>=100 &&
        peers[0].checkpointDone==1 && TagNet_PersistentFfa() ? (int)ffaDamagePending : 0;
}
void TagNet_FfaDamageReady(int actor){
 if((unsigned)actor<15 && (TagNet_FfaDamagePending()&(1u<<actor))){
  ffaDamagePending&=~(1u<<actor);
  fprintf(stderr,"FFA damaged model prepared actor=%d warmup=%u\n",actor,frame);
 }
}
int TagNet_WaitForCheckpointModel(void){
 if(!ffaCold || !checkpointObserver || !fast_receiver_test() || replayLoaded || replayError)return 0;
 if(peers[0].checkpointDone!=1 || !begun || ffaDamagePending || ffaBotPending)return 1;
 for(unsigned lane=0;lane<relay_count();lane++){
  unsigned wanted=ffa_at(peers[0].checkpointRx.info.boundary,NULL,lane);
  if(wanted && ffaPreparedId[lane]!=wanted)return 1;
 }
 return 0;
}
int TagNet_FfaReplacement(int pad){
 if(TagNet_PersistentFfa() && (unsigned)pad<10){
  if(checkpointObserver && !replayLoaded){
   if(frame>=100 && peers[0].checkpointDone==1 && (ffaBotPending&(1u<<pad)))
    return FFA_BOT_KEY+(int)ffaModel[pad];
  }else{
   unsigned char input[PAD];
   TagNet_Input(pad,input);
   if(input[15]==0xb0 && input[14] && input[14]<=250 && PortGame_IsOnlineCharacter(input[14]-1))
    return FFA_BOT_KEY+input[14]-1;
  }
 }
 if(pad!=2 && (!ffaCold || pad<2 || pad>=2+(int)relay_count()))return 0;
 unsigned at;
 if((!ffaReserved && !ffaCold) || !ffaX.enabled || !ffaReplacement || !independent_seat())return 0;
 if(checkpointObserver && !replayLoaded){
  /* The selected checkpoint may already contain the previous join.
     Prepare its model on this receiver during the private warmup. */
  if(!ffaCold || frame<100 || peers[0].checkpointDone!=1)return 0;
  return (int)ffa_at(peers[0].checkpointRx.info.boundary,NULL,pad-2);
 }
 if(checkpointObserver && frame<replayBase)return 0;
 at=checkpointObserver?replayTail.boundary+(frame-replayBase):frame;
 /* A returning owner can reuse the live model. No reload callback
    occurs in this case, so advance the bind fence at the scheduled frame. */
 if(ffaCold && TagNet_DualSeat() && ffaSwapFrame && at==ffaSwapFrame &&
    pad==2+(int)ffaLane && ffa_at(at-1,NULL,ffaLane)==ffaReplacement){
  if(host && at>ffaLastHostBind)ffaLastHostBind=at;
  fprintf(stderr,"FFA unchanged character=%u pad=%d source=%u\n",ffaReplacement,pad,at);
 }
 return (int)ffa_at(at,NULL,pad-2);
}
void TagNet_FfaBound(int id,int pad){
 if((unsigned)id-FFA_BOT_KEY<250 && (unsigned)pad<10){
  if(checkpointObserver && !replayLoaded)ffaBotPending&=~(1u<<pad);
  if(host && frame>ffaLastHostBind)ffaLastHostBind=frame;
  fprintf(stderr,"FFA live bot bound pad=%d fighter=%d frame=%u\n",pad,id-FFA_BOT_KEY,frame);
  return;
 }
 unsigned at=checkpointObserver?replayTail.boundary+(frame-replayBase):frame;
 if(checkpointObserver && !replayLoaded){
  if(pad>=2 && pad<2+RELAY_CAP)ffaPreparedId[pad-2]=(unsigned)id;
  fprintf(stderr,"FFA prepared character=%d pad=%d boundary=%llu warmup=%u\n",id,pad,(unsigned long long)peers[0].checkpointRx.info.boundary,frame);
  return;
 }
 /* Only the host uses this as a lower bound for the next receiver.
    A rollback must never move an already observed bind earlier. */
 if(host && ffaCold && pad==2+(int)ffaLane && at>ffaLastHostBind)ffaLastHostBind=at;
 if(checkpointObserver && relayStart && pad==(int)relaySlot && !ffaModelReadyAt)
  ffaModelReadyAt=SDL_GetTicks()+200;
 unsigned scheduled=ffaSwapFrame;
 if(!scheduled || at<scheduled)ffa_at(at,&scheduled,pad-2);
 fprintf(stderr,"FFA bound character=%d pad=%d source=%u scheduled=%u\n",id,pad,at,scheduled);
}
/* One speculative build, owned by the room. The worker only sees a
   private copy, never a socket, live fighter or admission buffer. */
static struct {
 Uint64 order;
 SDL_Thread *thread;
 SDL_AtomicInt done;
 LjWarrior upload;
 LjPeer uploader;
 unsigned len,size;
 unsigned char offer[MAX_PACKET],*data;
} ffaNext;
static int SDLCALL ffa_prepare_next(void *unused){
 const unsigned char *b=ffaNext.offer;
 int forms=WarriorNetRecipe_Rebuild(b+44,ffaNext.len-44,get32(b+4),b+12,&ffaNext.data,&ffaNext.size);
 SDL_SetAtomicInt(&ffaNext.done,forms>0 && (unsigned)forms==get32(b+8)?1:2);
 return 0;
}
static void ffa_forget_next(void){
 if(ffaNext.thread)SDL_WaitThread(ffaNext.thread,NULL);
 LjWarrior_Clear(&ffaNext.upload);
 WarriorNetPack_Free(ffaNext.data);
 memset(&ffaNext,0,sizeof(ffaNext));
}
static void ffa_prefetch(Peer *p){
 if(ffaNext.order || !p->queuedBytes || p->queuedBytes<=44 ||
    get32(p->queuedOffer+4)>WNP_MAX_BYTES || get32(p->queuedOffer+4)<12 ||
    !get32(p->queuedOffer+8) || get32(p->queuedOffer+8)>PORT_WARRIOR_PLAYABLE_MAX)return;
 ffaNext.order=p->admissionOrder;ffaNext.len=p->queuedBytes;
 memcpy(ffaNext.offer,p->queuedOffer,p->queuedBytes);
 ffaNext.thread=SDL_CreateThread(ffa_prepare_next,"ffa-queued",NULL);
 if(!ffaNext.thread){ffa_forget_next();return;}
 fprintf(stderr,"FFA prebuild order=%llu frame=%u\n",(unsigned long long)ffaNext.order,frame);
}
/* Only the network thread owns this bounded receive. The worker has
   finished and the current admission still owns the live transfer. */
static void ffa_prefetch_upload(Peer *p){
 const unsigned char *b=ffaNext.offer;
 if(!p->preloading || !ffaNext.order || ffaNext.order!=p->admissionOrder ||
    SDL_GetAtomicInt(&ffaNext.done)!=2 || get32(b)!=roundId ||
    !getenv("BT3_CHECKPOINT_EARLY_UPLOAD"))return;
 if(ffaNext.upload.package.data){
  if(Wnt_Expire(&ffaNext.upload.package,SDL_GetTicks()))p->gone=GONE_SLOW+1;
  return;
 }
 if(!Lj_Begin(&ffaNext.uploader,roundId,1,LJ_PLAYER,b+12) ||
    !LjWarrior_Begin(&ffaNext.upload,&ffaNext.uploader,&ffaBudget,1,1,
      get32(b+4),get32(b+8),b+12,0,0,SDL_GetTicks()))return;
 send_packet(p,TN_FFA_NEED,b,4);
 fprintf(stderr,"FFA queued upload order=%llu frame=%u\n",(unsigned long long)ffaNext.order,frame);
}
static void ffa_finish_upload(Uint64 now){
 ffaX.state=LjWarrior_Verify(&ffaLocal,&ffaX.peer,now)?FX_READY:FX_FAILED;
 ffaX.receivedFull=ffaX.state==FX_READY;
 fprintf(stderr,"FFA fallback verified=%d bytes=%u frame=%u\n",ffaX.state==FX_READY,ffaLocal.package.size,frame);
}
static int SDLCALL ffa_build(void *unused){
 int ok=LjWarrior_Recipe(&ffaLocal,&ffaX.peer,ffaX.recipe,ffaX.len,SDL_GetTicks());
 if(ok)ok=LjWarrior_Verify(&ffaLocal,&ffaX.peer,SDL_GetTicks());
 SDL_SetAtomicInt(&ffaX.done,ok?1:2);
 return 0;
}
static unsigned ffaRetained;
static void ffa_clear_history(void){
 ffa_forget_next();
 unsigned i;
 for(i=0;i<FFA_SELECTIONS;i++){free(ffaHistory[i].full);ffaHistory[i].full=NULL;}
 ffaRetained=0;
 LjWarrior_Clear(&ffaX.historical);
}
static void ffa_reset(void){
 ffa_clear_history();
 ffaDamagePending=0;memset(ffaPreparedId,0,sizeof(ffaPreparedId));ffaLane=ffaLastHostBind=0;ffaPriorId=ffaPriorAt=ffaRosterSeen=ffaCount=0;
 memset(ffaHistory,0,sizeof(ffaHistory));
 ffaBotPending=0;ffaAuraMask=-1;memset(ffaStock,0,sizeof(ffaStock));
 memset(ffaLoadouts,0,sizeof(ffaLoadouts));
 ffaRootCount=ffaReplacement=ffaSwapFrame=0;
 ffaCold=getenv("BT3_CHECKPOINT_COLD_TEST") && getenv("BT3_CHECKPOINT_SWAP_TEST") &&
         !getenv("BT3_CHECKPOINT_RESERVED_PACKAGE");
 if(ffaX.worker)SDL_WaitThread(ffaX.worker,NULL);
 memset(&ffaX,0,sizeof(ffaX));
 ffaX.enabled=getenv("BT3_CHECKPOINT_LIVE_RECIPE") && getenv("BT3_CHECKPOINT_SEAT_TEST");
}
/* Retire transfer identities on actual transport close, not checkpoint
   refresh. Never free bytes that a worker can still be writing. */
static void ffa_discard(void){
 LjWarrior_Clear(&ffaX.historical);
 LjWarrior_Clear(&ffaLocal);
 memset(&ffaX,0,sizeof(ffaX));
 ffaX.enabled=1;ffaX.state=FX_WAIT;
}
/* close_peer calls us before releasing the relay. Never reselect the
   departing owner, even if its transport slot is immediately reused. */
static void ffa_forward_next(Peer *departing){
  if(ffaX.abandoned){
   fprintf(stderr,"FFA abandoned stream drained frame=%u\n",frame);
   ffa_discard();return;
  }
  if(ffaCold && TagNet_DualSeat()){
   Peer *other=NULL;
   for(unsigned i=0;i<relay_count();i++){
    if(streams[i].owner && streams[i].owner!=departing && ffa_member(streams[i].owner)<0){other=streams[i].owner;break;}
   }
   Peer *viewer=preview_viewer(2);
   if(!other && viewer && viewer!=departing && ffa_member(viewer)<0)other=viewer;
   if(other){
    if(ffaX.members>=RELAY_CAP){ffaX.state=FX_FAILED;return;}
    ffaX.member[ffaX.members++]=other;ffaX.to=NULL;ffaX.offset=ffaX.tx=0;ffaX.state=FX_READY;
    return;
   }
  }
  ffaX.distributionFrame=frame;
  ffaX.state=FX_DONE;fprintf(stderr,"FFA distribution complete frame=%u\n",frame);
}
/* Immutable verified bytes are shared. Each connection has its own
   cursor and must acknowledge the same package before the barrier. */
static FfaSend *ffa_send_for(Peer *p){
 for(unsigned i=0;i<ffaX.parallel;i++)
  if(ffaX.sends[i].peer==p)return &ffaX.sends[i];
 return NULL;
}
static void ffa_parallel_finish(Peer *departing){
 for(unsigned i=0;i<ffaX.parallel;i++)
  if(ffaX.sends[i].peer && !ffaX.sends[i].acked)return;
 ffaX.parallel=0;
 ffa_forward_next(departing);
}
static void ffa_closed(Peer *p){
 if(host && p->admissionOrder && p->admissionOrder==ffaNext.order)
  fprintf(stderr,"FFA prebuild disconnect order=%llu running=%d frame=%u\n",
    (unsigned long long)p->admissionOrder,!SDL_GetAtomicInt(&ffaNext.done),frame);
 if(!ffaX.enabled || (p!=ffaX.from && p!=ffaX.to && ffa_member(p)<0))return;
 int member=ffa_member(p);
 if(host && member>=0 && (!ffaWatch || ffaX.state==FX_DONE) && ffaCold && TagNet_DualSeat() &&
    (ffaX.state==FX_SENT || ffaX.state==FX_READY || ffaX.state==FX_DONE)){
  int current=p==ffaX.to || (ffaX.state==FX_READY && (unsigned)member+1==ffaX.members);
  fprintf(stderr,"FFA recipient left seat=%d current=%d offset=%u total=%u\n",
          relay_owner(p)+2,current,ffaX.offset,ffaLocal.package.size);
  for(unsigned i=member+1;i<ffaX.members;i++)ffaX.member[i-1]=ffaX.member[i];
  ffaX.member[--ffaX.members]=NULL;
  if(ffaWatch){
   /* Keep each surviving ACK paired with its peer after array compaction. */
   unsigned low=(1u<<(3+member))-1;
   ffaBarrier.ready=(ffaBarrier.ready&low)|((ffaBarrier.ready>>1)&~low);
   ffaBarrier.required=ffa_required_mask();
   fprintf(stderr,"FFA confirmation member removed ticket=%u ready=%u required=%u\n",ffaSerial,ffaBarrier.ready,ffaBarrier.required);
  }
  FfaSend *leaving=ffa_send_for(p);
  if(leaving){
   fprintf(stderr,"FFA parallel drop index=%u offset=%u total=%u frame=%u\n",
           (unsigned)(leaving-ffaX.sends),leaving->offset,ffaLocal.package.size,frame);
   leaving->peer=NULL;
   ffa_parallel_finish(p);
   return;
  }
  if(current){
   ffaX.to=NULL;ffaX.offset=ffaX.tx=0;
   if(ffaX.state!=FX_DONE)ffa_forward_next(p);
  }
  return;
 }
 /* After forwarding starts, finish the current ordered stream before
    reusing its receive buffer. The departed sender never gets an offer. */
 if(host && ffaCold && TagNet_DualSeat() && p==ffaX.from && ffaX.state==FX_SENT){
  ffaX.from=NULL;ffaX.abandoned=1;
  fprintf(stderr,"FFA abandoned forwarding offset=%u size=%u\n",ffaX.offset,ffaLocal.package.size);
  return;
 }
 if(host && p==ffaX.from && ffaX.state==FX_FULL)
  fprintf(stderr,"FFA partial upload discarded received=%u total=%u\n",ffaLocal.package.received,ffaLocal.package.size);
 if(ffaX.worker){ffaX.from=ffaX.to=NULL;ffaX.state=FX_FAILED;return;}
 ffa_discard();
}
static void ffa_source(void){
 const char *path=getenv("BT3_CHECKPOINT_RECIPE_PATH");FILE *fp;
 if(!ffaX.enabled)return;
 ffaRequired=1;ffaX.state=FX_WAIT;
 if(viewing_ffa()){ffaX.state=FX_SENT;return;}
 /* A saved library entry may predate recipe support. Only the local
    demo permits a manifest-only offer for an already verified package. */
 if(!path && getenv("BT3_LOCAL_RELAY_DEMO") && getenv("BT3_DEMO_FULL_ONLY") &&
    ffaLocal.package.state==WNT_VERIFIED){
  ffaX.len=0;ffaX.state=FX_READY;return;
 }
 if(!path || ffaLocal.package.state!=WNT_VERIFIED || !(fp=fopen(path,"rb")))return;
 ffaX.len=fread(ffaX.recipe,1,sizeof(ffaX.recipe),fp);
 if(!ferror(fp) && feof(fp) && WarriorNetRecipe_Check(ffaX.recipe,ffaX.len)==(int)ffaLocal.package.forms)
  ffaX.state=FX_READY;
 fclose(fp);
}
static void ffa_xfer_packet(Peer *p,int type,const unsigned char *b,unsigned n){
 WntReceive *r=&ffaLocal.package;Uint64 now=SDL_GetTicks();
 if(type==TN_FFA_SWAP){
  if(!host && p==peers && n==16 && phase==4 && independent_seat() && ffaReplacement &&
     get32(b)==roundId && get32(b+4)==ffaSerial && get32(b+8)==ffaReplacement &&
     ffa_when(get32(b+12))>0 && !ffaSwapFrame && (get32(b+12)>>FFA_LANE_SHIFT)<relay_count()){
   ffaLane=get32(b+12)>>FFA_LANE_SHIFT;ffaSwapFrame=ffa_when(get32(b+12));
   if(TagNet_DualSeat() && checkpointObserver)ffaX.state=FX_DONE;
  }
  return;
 }
 if(!ffaX.enabled || !seat_test() || n<4 || get32(b)!=roundId || !roundId || ffaX.state==FX_FAILED)return;
 if(host && ffaX.parallel && ffaX.state==FX_SENT && (type==TN_FFA_NEED || type==TN_FFA_DONE)){
  FfaSend *tx=ffa_send_for(p);
  if(!tx || tx->acked)return;
  if(type==TN_FFA_NEED && n==4 && !tx->requested){
   tx->requested=1;
   fprintf(stderr,"FFA parallel request index=%u frame=%u\n",(unsigned)(tx-ffaX.sends),frame);
  }else if(type==TN_FFA_DONE && n==36 && tx->requested &&
           tx->offset==r->size && !memcmp(r->hash,b+4,32)){
   tx->acked=1;
   fprintf(stderr,"FFA parallel ack index=%u frame=%u\n",(unsigned)(tx-ffaX.sends),frame);
   ffa_parallel_finish(NULL);
  }
  return;
 }
 /* A 48-byte history header announces verified package bytes instead
    of a recipe. This receive slot never aliases the new selection. */
 if(ffaCold && !host && checkpointObserver && p==peers && !ffaRosterSeen &&
    ffaX.state==FX_SENT && (type==TN_FFA_ROSTER || type==TN_FFA_FULL)){
  LjWarrior *old=&ffaX.historical;
  if(ffaX.historyAt){
   WntReceive *h=&old->package;
   if(type!=TN_FFA_FULL || n<=8 || !Wnt_Chunk(h,1,1,get32(b+4),b+8,n-8,now)){
    ffaX.state=FX_FAILED;return;
   }
   if(h->received==h->size){
    if(!LjWarrior_Verify(old,&ffaX.historicalPeer,now) || !ffa_stage_replacement(h)){
     ffaX.state=FX_FAILED;return;
    }
    ffaLane=ffaX.historyAt>>FFA_LANE_SHIFT;ffaSwapFrame=ffa_when(ffaX.historyAt);ffaX.historyAt=0;
    fprintf(stderr,"FFA verified history character=%u at=%u bytes=%u\n",ffaReplacement,ffaSwapFrame,h->size);
    LjWarrior_Clear(old);
   }
   return;
  }
  if(type==TN_FFA_FULL || (n>=48 && (get32(b+44)>>FFA_LANE_SHIFT)>=relay_count())){ffaX.state=FX_FAILED;return;}
  if(n==48){
   if(ffa_when(get32(b+44))<=ffaSwapFrame || !Lj_Begin(&ffaX.historicalPeer,roundId,1,LJ_PLAYER,b+12) ||
      !LjWarrior_Begin(old,&ffaX.historicalPeer,&ffaBudget,1,1,get32(b+4),get32(b+8),b+12,0,0,now)){
    ffaX.state=FX_FAILED;return;
   }
   ffaX.historyAt=get32(b+44);return;
  }
 }
 if(type==TN_FFA_ROSTER && ffaCold && !host && checkpointObserver && p==peers &&
    !ffaRosterSeen && ffaX.state==FX_SENT){
  int ok=n==4;
  if(n>48 && n<=MAX_PACKET-8 && ffa_when(get32(b+44))>ffaSwapFrame){
   LjWarrior old={0};LjPeer local;
   ok=Lj_Begin(&local,roundId,1,LJ_PLAYER,b+12) &&
      LjWarrior_Begin(&old,&local,&ffaBudget,1,1,get32(b+4),get32(b+8),b+12,0,0,now) &&
      LjWarrior_Recipe(&old,&local,b+48,n-48,now) &&
      LjWarrior_Verify(&old,&local,SDL_GetTicks()) && ffa_stage_replacement(&old.package);
   LjWarrior_Clear(&old);
   if(ok){ffaLane=get32(b+44)>>FFA_LANE_SHIFT;ffaSwapFrame=ffa_when(get32(b+44));return;}
  }
  if(ok && viewing_ffa()){
   ffaRosterSeen=1;ffaX.state=FX_DONE;
   fprintf(stderr,"FFA spectator roster verified\n");return;
  }
  if(!ok || ((!ffaReplacement || ffaSwapFrame || memcmp(ffaReplacementHash,r->hash,32)) && !ffa_stage_replacement(r))){
   ffaX.state=FX_FAILED;fprintf(stderr,"FFA history rejected\n");return;
  }
  ffaRosterSeen=1;fprintf(stderr,"FFA history installed previous=%u selected=%u\n",ffaPriorId,ffaReplacement);
  return;
 }
 /* The incumbent receives a new offer on the same ordered host stream. */
 if(type==TN_FFA_RECIPE && !host && (!checkpointObserver || (TagNet_DualSeat() && (relayStart || viewing_ffa()))) && p==peers &&
    ffaX.state==FX_DONE && !ffaX.worker)ffa_discard();
 if(type==TN_FFA_RECIPE && ffaX.state==FX_WAIT &&
    (n>44 || (n==44 && ((!host && ffaCold && p==peers) ||
       (getenv("BT3_LOCAL_RELAY_DEMO") && getenv("BT3_DEMO_FULL_ONLY"))))) &&
    n-44<=sizeof(ffaX.recipe) &&
    ((host && p->bootstrap) || (!host && p==peers && (!checkpointObserver || (TagNet_DualSeat() && (relayStart || viewing_ffa())))))){
  if(host && ffaNext.order && b==p->queuedOffer && ffaNext.upload.package.data &&
     n==ffaNext.len && !memcmp(b,ffaNext.offer,n)){
   /* Move the receive including its budget charge. An unfinished upload
      continues from its existing offset, without another request. */
   ffaLocal=ffaNext.upload;
   memset(&ffaNext.upload,0,sizeof(ffaNext.upload));
   ffaX.peer=ffaNext.uploader;ffaX.historySending=1;ffaX.from=p;
   ffaX.len=n-44;memcpy(ffaX.recipe,b+44,ffaX.len);
   ffaX.state=FX_FULL;
   fprintf(stderr,"FFA prebuild consumed order=%llu verified=0 frame=%u queued_bytes=%u total=%u\n",
           (unsigned long long)ffaNext.order,frame,r->received,r->size);
   if(r->received==r->size)ffa_finish_upload(now);
   return;
  }
  if(!Lj_Begin(&ffaX.peer,roundId,1,LJ_PLAYER,b+12) ||
     !LjWarrior_Begin(&ffaLocal,&ffaX.peer,&ffaBudget,1,1,get32(b+4),get32(b+8),b+12,0,0,now))return;
  ffaX.historySending=host && ffaCold;
  ffaX.from=p;ffaX.len=n-44;memcpy(ffaX.recipe,b+44,ffaX.len);
  fprintf(stderr,"FFA recipe received bytes=%u frame=%u\n",ffaX.len,frame);
  if(!ffaX.len){ffaX.state=FX_NEED;return;}
  if(host && ffaNext.order && b==p->queuedOffer && ffaNext.len==n &&
     !memcmp(b,ffaNext.offer,n) && SDL_GetAtomicInt(&ffaNext.done)){
   if(SDL_GetAtomicInt(&ffaNext.done)==1 && ffaNext.data && ffaNext.size==r->size){
    memcpy(r->data,ffaNext.data,r->size);r->received=r->size;
    ffaX.state=LjWarrior_Verify(&ffaLocal,&ffaX.peer,now)?FX_READY:FX_FAILED;
   }else ffaX.state=FX_NEED;
   fprintf(stderr,"FFA prebuild consumed order=%llu verified=%d frame=%u\n",
       (unsigned long long)ffaNext.order,ffaX.state==FX_READY,frame);
   return;
  }
  ffaX.state=FX_WORK;ffaX.worker=SDL_CreateThread(ffa_build,"ffa-rebuild",NULL);
  if(!ffaX.worker)ffaX.state=FX_NEED;
 }else if(type==TN_FFA_NEED && n==4 && p==ffaX.to && ffaX.state==FX_SENT && !ffaX.tx){
  ffaX.tx=1;ffaX.deadline=now+WNT_TIMEOUT_MS;
  if(host && ffaCold && TagNet_DualSeat()){
   fprintf(stderr,"FFA forwarding requested frame=%u\n",frame);
   if(ffa_member(p)>=0)fprintf(stderr,"FFA member forwarding seat=%d frame=%u\n",relay_owner(p)+2,frame);
  }
 }else if(type==TN_FFA_FULL && p==ffaX.from && ffaX.state==FX_FULL && n>8){
  if(!Wnt_Chunk(r,1,1,get32(b+4),b+8,n-8,now)){ffaX.state=FX_FAILED;return;}
  if(host && r->received==n-8)fprintf(stderr,"FFA upload started bytes=%u frame=%u\n",r->size,frame);
  if(r->received==r->size)ffa_finish_upload(now);
 }else if(type==TN_FFA_DONE && host && p==ffaX.to && ffaX.state==FX_SENT &&
          n==36 && !memcmp(r->hash,b+4,32)){
  ffa_forward_next(NULL);
 }
}
/* Bound cold-join file work on both ends. Leave at least three quarters
   of the send queue for live traffic, even with a partially drained file. */
static unsigned ffa_file_batch(void){return ffaCold?20u:8u;}
static int ffa_file_room(const Peer *p){
 return p->tn-p->off < (ffaCold ? QUEUE/4-MAX_PACKET : 32768);
}
static int ffa_cache_selection(WntReceive *r){
 unsigned char b[44];put32(b,roundId);put32(b+4,r->size);put32(b+8,r->forms);memcpy(b+12,r->hash,32);
 if(!ffaHistory[ffaCount].len){
   struct FfaSelection *e=&ffaHistory[ffaCount];
   if(ffaX.receivedFull){
    if(r->size>WNT_ROOM_BYTES-ffaRetained || !(e->full=malloc(r->size))){return 0;}
    memcpy(e->full,r->data,r->size);ffaRetained+=r->size;
   }
   memcpy(e->wire,b,44);memcpy(e->wire+48,ffaX.recipe,ffaX.len);e->len=48+ffaX.len;
  }
 return 1;
}
static void ffa_xfer_tick(Peer *p){
 unsigned char b[MAX_PACKET];WntReceive *r=&ffaLocal.package;Uint64 now;unsigned k;
 if(!ffaX.enabled || !seat_test() || !p->hello || !roundId || p->tn-p->off>32768)return;
 now=SDL_GetTicks();put32(b,roundId);
 if(ffaX.state==FX_FAILED && ffaX.worker && SDL_GetAtomicInt(&ffaX.done)){
  SDL_WaitThread(ffaX.worker,NULL);ffa_discard();return;
 }
 /* Finish the old roster before staging the next entry. Use the same
    ordered channel and bounded queue as the current package. */
 if(ffaX.historySending && ffaX.state!=FX_FAILED){
  if(p!=ffaX.from)return;
  for(k=0;k<ffa_file_batch() && ffa_file_room(p);k++){
   unsigned i=ffaX.historyIndex;
   if(i>=ffaCount+(ffaReplacement!=0)){
    send_packet(p,TN_FFA_ROSTER,b,4);ffaX.historySending=0;break;
   }
   struct FfaSelection *e=&ffaHistory[i];
   unsigned at=i==ffaCount?ffaSwapFrame:e->at;
   if(!at || !e->len){ffaX.state=FX_FAILED;return;}
   if(!ffaX.historyOffset){
    put32(e->wire+44,at|((i==ffaCount?ffaLane:e->lane)<<FFA_LANE_SHIFT));
    if(e->full)ffaX.sentHistoryFile=1;
    send_packet(p,TN_FFA_ROSTER,e->wire,e->full?48:e->len);
    if(!e->full){ffaX.historyIndex++;continue;}
   }
   unsigned size=get32(e->wire+4),len=size-ffaX.historyOffset;
   if(len>WNT_CHUNK)len=WNT_CHUNK;
   put32(b+4,ffaX.historyOffset);memcpy(b+8,e->full+ffaX.historyOffset,len);
   send_packet(p,TN_FFA_FULL,b,len+8);ffaX.historyOffset+=len;
   if(ffaX.historyOffset==size){ffaX.historyOffset=0;ffaX.historyIndex++;}
  }
  return;
 }
 if(ffaX.state==FX_WORK && SDL_GetAtomicInt(&ffaX.done)){
  SDL_WaitThread(ffaX.worker,NULL);ffaX.worker=NULL;
  ffaX.state=SDL_GetAtomicInt(&ffaX.done)==1?FX_READY:FX_NEED;
  fprintf(stderr,"FFA rebuild verified=%d frame=%u\n",ffaX.state==FX_READY,frame);
 }
 if(ffaX.state==FX_READY && ((ffaCold && !TagNet_DualSeat() && !checkpointObserver) || ffaReserved) &&
    (ffaReplacement ? ffaSwapFrame || memcmp(ffaReplacementHash,r->hash,32) :
                      (ffaCold || memcmp(ffaReservedHash,r->hash,32))) && !ffa_stage_replacement(r)){
  fprintf(stderr,"FFA reserved selection mismatch\n");ffaX.state=FX_FAILED;return;
 }
 if(ffaX.state==FX_NEED && p==ffaX.from){
  ffaX.state=FX_FULL;send_packet(p,TN_FFA_NEED,b,4);
 }else if(ffaX.state==FX_READY){
  if(host && (ffaX.members ? p!=ffaX.member[ffaX.members-1] : (p->bootstrap || p->role!=1)))return;
  if(!host && (!checkpointObserver || (TagNet_DualSeat() && (relayStart || viewing_ffa())))){
   if(p!=ffaX.from)return;
   memcpy(b+4,r->hash,32);ffaX.state=FX_DONE;send_packet(p,TN_FFA_DONE,b,36);return;
  }
  put32(b+4,r->size);put32(b+8,r->forms);memcpy(b+12,r->hash,32);
  if(host && ffaCold && !TagNet_DualSeat() && !ffa_cache_selection(r)){ffaX.state=FX_FAILED;return;}
  /* A failed reconstruction already cost one build on the host. Offer
     only the manifest to incumbents after verifying the full upload.
     Each still requests, receives and validates its own exact copy. */
  unsigned bytes=host && ffaCold && ffaX.receivedFull ? 0 : ffaX.len;
  /* Only a verified package still awaiting staging with a completed
     prior bind can overlap capture. No activation during distribution. */
  if(host && !bytes && ffaX.receivedFull && !ffaX.sentHistoryFile && !ffaX.members &&
     TagNet_DualSeat() && ffaSwapFrame && ffaLastHostBind>=ffaSwapFrame && frame>ffaLastHostBind &&
     getenv("BT3_CHECKPOINT_OVERLAP_CAPTURE") && getenv("BT3_CHECKPOINT_SHORT_TAIL_TEST")){
   ffaX.prepareFrame=frame;
   fprintf(stderr,"FFA capture window start=%u prior=%u\n",frame,ffaLastHostBind);
  }
  if(host && !bytes)fprintf(stderr,"FFA verified full offer frame=%u\n",frame);
  memcpy(b+44,ffaX.recipe,bytes);ffaX.state=FX_SENT;ffaX.to=p;
  if(ffaX.prepareFrame && getenv("BT3_CHECKPOINT_PARALLEL_FILES")){
   ffaX.sends[0]=(FfaSend){.peer=p,.deadline=now+WNT_TIMEOUT_MS};
   ffaX.parallel=1;
   for(unsigned i=0;i<=relay_count();i++){
    Peer *other=i==relay_count()?preview_viewer(2):streams[i].owner;
    if(!other || other==p || ffa_member(other)>=0)continue;
    if(ffaX.parallel>=RELAY_CAP+1){ffaX.state=FX_FAILED;return;}
    ffaX.member[ffaX.members++]=other;
    ffaX.sends[ffaX.parallel++]=(FfaSend){.peer=other,.deadline=now+WNT_TIMEOUT_MS};
    fprintf(stderr,"FFA verified full offer frame=%u\n",frame);
    send_packet(other,TN_FFA_RECIPE,b,44);
   }
  }
  send_packet(p,TN_FFA_RECIPE,b,44+bytes);
 }else if(ffaX.state==FX_SENT && ffaX.parallel){
  FfaSend *tx=ffa_send_for(p);
  if(!tx || tx->acked)return;
  if(now>=tx->deadline){ffaX.state=FX_FAILED;return;}
  if(!tx->requested)return;
  /* Bound aggregate writes to three normal batches per pump. */
  unsigned limit=3*ffa_file_batch()/ffaX.parallel;
  if(limit>ffa_file_batch())limit=ffa_file_batch();
  for(k=0;k<limit && tx->offset<r->size && ffa_file_room(p);k++){
   unsigned len=r->size-tx->offset;if(len>WNT_CHUNK)len=WNT_CHUNK;
   put32(b+4,tx->offset);memcpy(b+8,r->data+tx->offset,len);
   tx->offset+=len;send_packet(p,TN_FFA_FULL,b,8+len);
   if(tx->offset==len)fprintf(stderr,"FFA parallel started index=%u frame=%u\n",(unsigned)(tx-ffaX.sends),frame);
  }
 }else if(ffaX.state==FX_SENT && ffaX.tx==1 && p==ffaX.to){
  if(now>=ffaX.deadline){ffaX.state=FX_FAILED;return;}
  for(k=0;k<ffa_file_batch() && ffaX.offset<r->size && ffa_file_room(p);k++){
   unsigned len=r->size-ffaX.offset;if(len>WNT_CHUNK)len=WNT_CHUNK;
   put32(b+4,ffaX.offset);memcpy(b+8,r->data+ffaX.offset,len);
   ffaX.offset+=len;send_packet(p,TN_FFA_FULL,b,8+len);
  }
  if(ffaX.offset==r->size)ffaX.tx=2;
 }
}
