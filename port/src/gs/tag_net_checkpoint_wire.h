/* Opt-in checkpoint DELIVERY test on a known room TCP connection. It never
   applies received state, changes a seat, or enables late joining. */
static int checkpoint_feed_packet(Peer *,int,const unsigned char *,unsigned);
static void checkpoint_feed_tick(Peer *);
static unsigned char *checkpointWireSnapshot,*checkpointWireInputs;
static TcTransferInfo checkpointWireInfo,checkpointLiveInfo;
static uint64_t checkpointWireSerial;
static int checkpointWireAttempt,checkpointRotationTest;
static CheckpointGeneration *checkpointLatest;
static void checkpoint_generation_release(CheckpointGeneration **slot){CheckpointGeneration *g=*slot;*slot=NULL;if(g && !--g->refs){free(g->snapshot);free(g->inputs);free(g);}}
static void checkpoint_generation_publish(CheckpointGeneration *g){CheckpointGeneration *old=checkpointLatest;g->refs=1;checkpointLatest=g;checkpointWireInfo=g->info;checkpointWireSerial=g->info.serial;checkpointWireSnapshot=g->snapshot;checkpointWireInputs=g->inputs;checkpoint_generation_release(&old);}
static uint32_t cw32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int checkpoint_wire_enabled(void){return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY");}
/* Private relay. The host publishes the reserved stream, either slot zero
   or an independent third controller. The mask stays fixed through replay. */
/* Host lanes are separate from the local observer's send cursor. */
typedef struct {
 LjSeats seats;
 LjPeer player;
 Peer *owner;
 unsigned start,ticket,leave,stamp[128],nextChange,lastSample,groupUntil;
 unsigned char pad[128][8]; /* buttons, sticks, validated taunt selection */
} RelayStream;
enum { RELAY_CAP=8, FFA_LANE_SHIFT=29, FFA_BACKFILL=2400 };
static RelayStream streams[RELAY_CAP];
static int relay_owner(Peer *p){
 if(p)for(unsigned i=0;i<relay_count();i++)if(streams[i].owner==p)return (int)i;
 return -1;
}
static unsigned free_relay(void){
 unsigned i=0;while(i<relay_count() && streams[i].owner)i++;
 return i;
}
static unsigned relayStart,relayNext,relayTicket,relaySlot;
static int relayWaiting;
#define TN_GROUP_WAIT 0x80000000u
/* Only the initial group can wait. Once input starts, no later join
   can pause it. On ten-fighter servers, keep a verified post-load starting point. */
static unsigned pending_starters(Peer *except){
 unsigned count=0;
 for(int i=0;i<PEERS;i++){
  Peer *q=&peers[i];
  if(q!=except && q->bootstrap && !q->gone && q->fd!=TN_BAD &&
     !q->watchOnly && relay_owner(q)<0 &&
     (preview_ten()?q->checkpointDone>=0:(!q->checkpointTxBound && !q->checkpointDone)))count++;
 }
 return count;
}
static int seat_test(void){
 return getenv("BT3_CHECKPOINT_SEAT_TEST") && getenv("BT3_CHECKPOINT_DIRECT_PRODUCER_TEST") &&
        getenv("BT3_CHECKPOINT_AUTO_VERIFY") && TagNet_TestCase()==103 && !config.party;
}
int TagNet_RelayController(void){return independent_seat()?2:0;}
static void ffa_send_score(Peer *p,unsigned killer,unsigned victim){
 unsigned char msg[56+TN_PLAYERS*8];
 unsigned count=config.size[0]+config.size[1];
 if(!host || !TagNet_PersistentFfa() || count>TN_PLAYERS)return;
 put32(msg,roundId);put32(msg+4,ffaSequence);put32(msg+8,count);
 put32(msg+12,killer);put32(msg+16,victim);
 for(unsigned i=0;i<count;i++){
  put32(msg+20+i*8,ffaKills[i]);put32(msg+24+i*8,ffaDeaths[i]);
 }
 unsigned char *extra=msg+20+8*count;
 extra[0]=rules.teams;extra[1]=rules.winner;
 extra[2]=rules.limit;extra[3]=rules.limit>>8;
 for(int i=0;i<10;i++)extra[4+i]=rules.team[i];
 extra[14]=rules.active;extra[15]=rules.active>>8;
 for(int i=0;i<5;i++)put32(extra+16+4*i,rules.points[i]);
 send_packet(p,TN_FFA_BOARD,msg,56+8*count);
}
static unsigned team_size(unsigned t,int except){
 unsigned size=0;
 for(int i=0;i<10;i++)if(i!=except && (rules.active&(1u<<i)) && rules.team[i]==t)size++;
 return size;
}
static void publish_rules(void){
 Peer *v=preview_viewer(2);
 if(v)ffa_send_score(v,0,0);
 for(unsigned i=0;i<relay_count();i++){
  Peer *p=streams[i].owner;
  if(p && !p->gone && p->fd!=TN_BAD)ffa_send_score(p,0,0);
 }
}
static void server_rules_update(void){
 if(rules.winner)return;
 unsigned count=config.size[0]+config.size[1];
 unsigned human=0,changed=0;
 for(unsigned i=0;i<relay_count();i++)if(streams[i].owner)human|=1u<<(2+i);
 unsigned old=rules.bots;
 if(frame>=rules.poll){
  rules.poll=frame+15;
  const char *file=getenv("BT3_FFA_BOTS");char name[1024];
  if(file && snprintf(name,sizeof name,"%s.rules",file)<(int)sizeof name){
   FILE *f=fopen(name,"rb");
   if(f){
    unsigned char b[16];
    if(fread(b,1,16,f)==16 && (b[0]==0 || (b[0]>=2 && b[0]<=5)) && (b[1]+256u*b[2])<=999){
     unsigned limit=b[1]+256u*b[2];
     changed=rules.limit!=limit || rules.teams!=b[0];
     rules.teams=b[0];rules.limit=limit;rules.balance=b[3];
     rules.bots=(b[4]+256u*b[5])&((1u<<count)-1);
     for(int i=0;i<10;i++)if(rules.pick[i]!=b[6+i]){
      rules.pick[i]=b[6+i];old&=~(1u<<i);
     }
    }
    fclose(f);
   }
  }
 }
 unsigned active=human|rules.bots;
 unsigned reset=(active^rules.active)|((old^rules.bots)&~human)|(human^rules.human);
 rules.human=human;
 if(reset || changed){
  rules.active=active;
  for(int i=0;i<10;i++)if(reset&(1u<<i))rules.team[i]=0;
  if(rules.teams)for(int pass=0;pass<2;pass++)for(unsigned i=0;i<count;i++){
   unsigned pick=(human&(1u<<i))?0:rules.pick[i];
   if(rules.team[i] || (pick==0)!=pass)continue;
   unsigned t=pick && pick<=rules.teams?pick:1+i%rules.teams;
   if((rules.balance && !pick) || team_size(t,i)>=5)
    for(unsigned j=1;j<=rules.teams;j++)if(team_size(j,i)<team_size(t,i))t=j;
   rules.team[i]=t;
  }
  fprintf(stderr,"FFA lineup %u %u %u %u %u %u %u %u %u %u\n",
          rules.team[0],rules.team[1],rules.team[2],rules.team[3],rules.team[4],
          rules.team[5],rules.team[6],rules.team[7],rules.team[8],rules.team[9]);
  fprintf(stderr,"FFA rules teams=%u limit=%u active=%u frame=%u\n",rules.teams,rules.limit,active,frame);
  publish_rules();
 }

}
static void ffa_broadcast_score(int k,int v){
 ++ffaSequence;
 Peer *viewer=preview_viewer(2);
 if(viewer)ffa_send_score(viewer,k+1,v+1);
 for(unsigned i=0;i<relay_count();i++){
  Peer *p=streams[i].owner;
  if(p && !p->gone && p->fd!=TN_BAD)ffa_send_score(p,k+1,v+1);
 }
}
static void ffa_receive_score(Peer *p,const unsigned char *msg,unsigned n){
 if(host || p!=peers || !TagNet_PersistentFfa() || phase!=4 || (!relayStart && !viewing_ffa()) ||
    !checkpointObserver || checkpointProofStatus!=1 || n<20 || get32(msg)!=roundId)return;
 unsigned seq=get32(msg+4),count=get32(msg+8),killer=get32(msg+12),victim=get32(msg+16);
 if(!count || count>TN_PLAYERS || count!=(unsigned)(config.size[0]+config.size[1]) ||
    n!=56+8*count || killer>count || victim>count || (!victim && killer))return;
 TagFfaBoard b={0};
 b.count=count;b.mine=viewing_ffa()?TN_PLAYERS:relaySlot;b.sequence=seq;
 unsigned deaths=0;
 for(unsigned i=0;i<count;i++){
  b.kills[i]=get32(msg+20+i*8);b.deaths[i]=get32(msg+24+i*8);
  deaths+=b.deaths[i];
 }
 if(deaths!=seq)return;
 const unsigned char *extra=msg+20+8*count;
 b.teams=extra[0];b.winner=extra[1];b.limit=extra[2]+256u*extra[3];
 b.active=extra[14]+256u*extra[15];
 if(b.teams>5 || b.teams==1 || b.winner>count || b.limit>999)return;
 for(unsigned i=0;i<count;i++){
  b.team[i]=extra[4+i];
  if(b.team[i]>b.teams)return;
 }
 for(int i=0;i<5;i++)b.points[i]=get32(extra+16+4*i);
 SDL_LockSpinlock(&uiLock);
 if(ffaBoard.count && (seq<ffaBoard.sequence || (victim && seq==ffaBoard.sequence))){SDL_UnlockSpinlock(&uiLock);return;}
 if(victim){
  b.killer=killer;b.victim=victim;b.when=SDL_GetTicks();
  if(killer)memcpy(b.killerName,ffaNames[killer-1],sizeof(b.killerName));
  memcpy(b.victimName,ffaNames[victim-1],sizeof(b.victimName));
 }
 int quiet=ffaBoard.count && !victim && seq==ffaBoard.sequence;
 if(quiet){
  b.when=ffaBoard.when;b.victim=ffaBoard.victim;b.killer=ffaBoard.killer;
  memcpy(b.killerName,ffaBoard.killerName,sizeof b.killerName);
  memcpy(b.victimName,ffaBoard.victimName,sizeof b.victimName);
 }
 ffaBoard=b;
 SDL_UnlockSpinlock(&uiLock);
 if(b.winner || (b.teams && !quiet))fprintf(stderr,"FFA client rules teams=%u limit=%u winner=%u mine=%u team=%u\n",b.teams,b.limit,b.winner,b.mine,b.mine<10?b.team[b.mine]:0);
 if(quiet)return;
 fprintf(stderr,"FFA board seq=%u killer=%u victim=%u seat=%u kills=%u deaths=%u\n",
         seq,killer,victim,relaySlot,killer?b.kills[killer-1]:0,victim?b.deaths[victim-1]:0);
}
static void seat_offer(Peer *p,uint64_t verified,unsigned swapAt){
 unsigned char offer[16];
 int dual=TagNet_DualSeat(),slot=TagNet_RelayController();
 if(relay_owner(p)>=0 || free_relay()==relay_count())return;
 if(dual)slot=2+(int)free_relay();
 RelayStream *lane=&streams[slot>=2?slot-2:0];
 if(!seat_test() || !host || !p->bootstrap || lane->owner || !checkpoint_direct_enabled() ||
    verified>frame || frame-verified>LJ_MAX_LEAD || frame>UINT32_MAX-1024 || !roundId)return;
 /* The caller has verified the pinned stock snapshot, confirmed state and
    effect digest. Never take verification state or a seat from the wire. */
 if(!Lj_SeatsInit(&lane->seats,roundId,1023u^(1u<<slot)))return;
 lane->player=(LjPeer){.epoch=roundId,.ticket=++relayTicket,.checkpoint=p->checkpointTxInfo.serial,
   .frame=verified,.state=LJ_VERIFIED,.role=LJ_PLAYER};
 unsigned lead=getenv("BT3_CHECKPOINT_COLD_TEST")?120:getenv("BT3_CHECKPOINT_SWAP_TEST")?96:60;
 /* Only shorten a confirmed cold swap. Keep the original minimum reload
    margin even when confirmation lands just before a safe swap window. */
 if(lead==120 && swapAt>frame &&
    swapAt-frame>=12 && swapAt-frame<=71){
  lead=(unsigned)(swapAt-frame)+49;
  fprintf(stderr,"FFA handoff ticket=%u confirmed=%u swap=%u lead=%u\n",relayTicket,frame,swapAt,lead);
 }
 if(!Lj_Reserve(&lane->seats,&lane->player,slot,frame,lead))return;
 lane->ticket=relayTicket;lane->owner=p;lane->start=lane->player.admission;lane->leave=0;
 lane->nextChange=lane->start;lane->lastSample=0;
 memset(lane->stamp,0,sizeof(lane->stamp));
 put32(offer,roundId);put32(offer+4,relayTicket);put32(offer+8,lane->start);
 lane->groupUntil=0;
 unsigned pending=pending_starters(p);
 int grouping=pending!=0;
 if(preview_ten())for(unsigned j=0;j<relay_count();j++)
  if(streams[j].owner && streams[j].groupUntil>frame)grouping=1;
 if(dual && TagNet_PersistentFfa() && relay_count()>=3 && grouping){
  /* Give initial groups time for serial model loads. All members
     inherit the first deadline. No extensions once play starts. */
  /* Seven or eight simultaneous starters can still have two model
     swaps pending at the one-minute mark. Count only the opening cohort.
     Release immediately once the queue and post-swap capture are ready. */
  unsigned budget=preview_ten()?(pending>=6?7200u:3600u):900u;
  unsigned until=frame>UINT32_MAX-budget?UINT32_MAX:frame+budget;
  for(unsigned j=0;j<relay_count();j++)if(streams[j].owner && &streams[j]!=lane){
   if(!streams[j].groupUntil){until=0;break;}
   until=streams[j].groupUntil;
  }
  if(until>frame)lane->groupUntil=until;
 }
 if(dual)put32(offer+12,slot|(lane->groupUntil?TN_GROUP_WAIT:0));
 send_packet(p,TN_SEAT_OFFER,offer,dual?16:12);
 ffa_send_score(p,0,0);
 if(dual)fprintf(stderr,"dual offer seat=%d start=%u ticket=%u\n",slot,lane->start,lane->ticket);
 fprintf(stderr,"seat relay: OFFER start=%u ticket=%u\n",lane->start,relayTicket);
}
/* Private pre-staged selection probe. Validate before opening the socket.
   Only the digest and offer identity travel during simulation. */
#include "../../include/tag_live_warrior.h"
static LjWarriorBarrier ffaBarrier;
static LjWarrior ffaLocal;
static WntBudget ffaBudget;
static Peer *ffaWatch,*ffaGuest;
static unsigned ffaSerial,ffaStart;
static int ffaRequired;
static void ffa_preload(const char *path){
 unsigned char *buf=NULL,hash[32];long len;int forms;FILE *fp;LjPeer local;
 ffaWatch=ffaGuest=NULL;LjWarrior_Clear(&ffaLocal);
 ffaRequired=path && getenv("BT3_CHECKPOINT_SEAT_TEST");
 if(!ffaRequired || !(fp=fopen(path,"rb")))return;
 if(fseek(fp,0,SEEK_END) || (len=ftell(fp))<12 || len>WNP_MAX_BYTES || fseek(fp,0,SEEK_SET))goto done;
 buf=malloc(len);if(!buf || fread(buf,1,len,fp)!=(size_t)len)goto done;
 forms=WarriorNetPack_Check(buf,len);if(forms<=0)goto done;
 Wnt_Digest(buf,len,hash);
 if(!Lj_Begin(&local,1,1,LJ_PLAYER,hash) ||
    !LjWarrior_Begin(&ffaLocal,&local,&ffaBudget,1,1,len,forms,hash,0,0,0))goto done;
 memcpy(ffaLocal.package.data,buf,len);ffaLocal.package.received=len;
 if(LjWarrior_Verify(&ffaLocal,&local,1))fprintf(stderr,"FFA package verified bytes=%ld\n",len);
done: free(buf);fclose(fp);
}
#include "tag_net_ffa_transfer.h"
static void ffa_offer(Peer *p,unsigned at){
 unsigned char msg[48];LjPeer local;int i;
 if(ffaX.enabled && (ffaX.state!=FX_DONE || p!=ffaX.from))return;
 if(!ffaRequired){seat_offer(p,at,0);return;}
 if(!seat_test() || !host || !p->bootstrap || free_relay()==relay_count() || ffaWatch ||
    ffaLocal.package.state!=WNT_VERIFIED || ffaSerial==UINT32_MAX)return;
 for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role==1 && !peers[i].bootstrap)break;
 if(i==PEERS)return;
 /* Keep roster registration out of interrupted file transfers. Only
    stage once the incoming observer has proved the running battle. */
 if(ffaCold && TagNet_DualSeat() &&
    (!ffa_stage_replacement(&ffaLocal.package) || !ffa_cache_selection(&ffaLocal.package))){
  ffaX.state=FX_FAILED;return;
 }
 ffaLocal.epoch=roundId;ffaLocal.ticket=++ffaSerial;
 if(!Lj_Begin(&local,roundId,ffaSerial,LJ_PLAYER,ffaLocal.package.hash) ||
    !LjWarrior_Open(&ffaBarrier,&ffaLocal,&local,ffa_required_mask()) ||
    !LjWarrior_Ack(&ffaBarrier,0,roundId,ffaSerial,1,1,0,0,ffaLocal.package.hash))return;
 ffaWatch=p;ffaGuest=&peers[i];ffaStart=at;
 put32(msg,roundId);put32(msg+4,ffaSerial);put32(msg+8,0);put32(msg+12,0);
 memcpy(msg+16,ffaLocal.package.hash,32);
 for(unsigned k=0;k<ffaX.members;k++)send_packet(ffaX.member[k],TN_FFA_CHECK,msg,sizeof(msg));
 send_packet(ffaGuest,TN_FFA_CHECK,msg,sizeof(msg));send_packet(p,TN_FFA_CHECK,msg,sizeof(msg));
 fprintf(stderr,"FFA challenge ticket=%u frame=%u\n",ffaSerial,frame);
}
static void ffa_finish_confirmation(void){
 if(!host || !ffaWatch || !ffaGuest || phase!=4 || ffaBarrier.epoch!=roundId ||
    ffaBarrier.ticket!=ffaSerial || ffaBarrier.required!=ffa_required_mask())return;
  if(ffaBarrier.ready==(ffa_required_mask())){
   Peer *watch=ffaWatch,*guest=ffaGuest;ffaWatch=ffaGuest=NULL;
   if(ffaReplacement && !ffaSwapFrame && frame>=ffaStart && frame-ffaStart<=LJ_MAX_LEAD){
    unsigned char swap[16];ffaSwapFrame=frame+24;
    /* Native reload temporarily removes actor task lists. Start just after
       the 30-tick observation boundary, allowing 48+ frames before input. */
    if(ffaCold){
     unsigned origin=(unsigned)checkpointWireInfo.boundary-2u*checkpointWireInfo.sourceTick;
     ffaSwapFrame=frame+12;
     unsigned wait=(60u+((origin+4u)%60u)-ffaSwapFrame%60u)%60u;
     /* A verified custom load takes 42 source frames in this fixture.
        Allow offsets 4,6,...14 within the observation period, leaving
        at least four frames before the next sample. Keep the full
        12-frame notice and 49-frame input guard on every lane. */
     if(ffaX.enabled && TagNet_DualSeat() && getenv("BT3_CHECKPOINT_SWAP_WINDOW") && wait>=50u){
      unsigned advance=wait-(wait%2u);
      fprintf(stderr,"FFA earlier swap ticket=%u saved=%u frame=%u\n",ffaSerial,advance,frame);
      wait-=advance;
     }
     ffaSwapFrame+=wait;
    }
    put32(swap,roundId);put32(swap+4,ffaSerial);put32(swap+8,ffaReplacement);ffaLane=free_relay();
    if(ffaLane>=relay_count() || ffa_when(ffaSwapFrame)!=ffaSwapFrame){ffaX.state=FX_FAILED;return;}
    put32(swap+12,ffaSwapFrame|(ffaLane<<FFA_LANE_SHIFT));
    for(unsigned k=0;k<ffaX.members;k++)send_packet(ffaX.member[k],TN_FFA_SWAP,swap,sizeof(swap));
    send_packet(guest,TN_FFA_SWAP,swap,sizeof(swap));send_packet(watch,TN_FFA_SWAP,swap,sizeof(swap));
    fprintf(stderr,"FFA scheduled replacement frame=%u\n",ffaSwapFrame);
   }
   fprintf(stderr,"FFA confirmed ticket=%u frame=%u\n",ffaSerial,frame);
   seat_offer(watch,ffaStart,ffaCold && ffaLane==free_relay()?ffaSwapFrame:0);
  }
}
static void ffa_confirm(Peer *p,int type,const unsigned char *msg,unsigned n){
 if(ffaX.enabled && ffaX.state!=FX_DONE && ffaX.state!=FX_SENT)return;
 if(!ffaRequired || !seat_test() || phase!=4 || n!=48 || get32(msg)!=roundId ||
    !get32(msg+4) || get32(msg+8) || get32(msg+12) || ffaLocal.package.state!=WNT_VERIFIED)return;
 if(!host && p==peers && type==TN_FFA_CHECK){
  if(ffaCold && checkpointObserver && !ffaRosterSeen)return;
  if(ffaCold && TagNet_DualSeat() && (!checkpointObserver || relayStart || viewing_ffa())){
   if(get32(msg+4)<=ffaSerial || memcmp(msg+16,ffaLocal.package.hash,32) ||
      !ffa_stage_replacement(&ffaLocal.package))return;
  }
  unsigned char reply[48];ffaSerial=get32(msg+4);memcpy(reply,msg,16);memcpy(reply+16,ffaLocal.package.hash,32);
  if(ffaCold && checkpointObserver && relaySlot==2 && ffaSerial==3 && getenv("BT3_CHECKPOINT_TEST_HOLD_ACK")){
   fprintf(stderr,"FFA test withholding confirmation ticket=3\n");return;
  }
  send_packet(p,TN_FFA_ACK,reply,sizeof(reply));
  fprintf(stderr,"FFA confirmation ticket=%u match=%d\n",get32(msg+4),!memcmp(msg+16,reply+16,32));
 }else if(host && type==TN_FFA_ACK && ffaWatch && (p==ffaGuest || p==ffaWatch || ffa_member(p)>=0)){
  if(!LjWarrior_Ack(&ffaBarrier,p==ffaGuest?1:p==ffaWatch?2:3+ffa_member(p),roundId,get32(msg+4),1,1,0,0,msg+16)){
   fprintf(stderr,"FFA confirmation rejected frame=%u\n",frame);return;
  }
  ffa_finish_confirmation();
 }
}
static void seat_packet(Peer *p,int type,const unsigned char *data,unsigned n){
 unsigned at;
 int dual=TagNet_DualSeat(),slot=dual && relay_owner(p)>=0?2+relay_owner(p):TagNet_RelayController();
 RelayStream *lane=&streams[slot>=2?slot-2:0];
 if(!seat_test() || phase!=4 || n!=(type==TN_SEAT_PAD?20:dual?16:12) || get32(data)!=roundId ||
    !get32(data+4) || p->checkpointEpoch!=roundId || p->checkpointDone!=1)return;
 at=get32(data+8);
 if(!host && dual && type==TN_SEAT_OFFER && p==peers && relayWaiting &&
    checkpoint_observer_apply() && checkpointProofStatus==1 && relayTicket==get32(data+4) &&
    get32(data+12)==relaySlot && at>=relayStart && at<UINT32_MAX-1024){
  relayStart=relayNext=at;relayWaiting=0;
  fprintf(stderr,"FFA group ready seat=%u start=%u\n",relaySlot,at);
  return;
 }
 if(!host && type==TN_SEAT_OFFER && p==peers && checkpoint_observer_apply() &&
    checkpointProofStatus==1 && !relayStart && at && at<UINT32_MAX-1024){
  relayWaiting=dual && TagNet_PersistentFfa() && (get32(data+12)&TN_GROUP_WAIT);
  relaySlot=dual?(get32(data+12)&~TN_GROUP_WAIT):TagNet_RelayController();
  if(relayWaiting)fprintf(stderr,"FFA group waiting for other players\n");
  if(dual && (relaySlot<2 || relaySlot>=2+relay_count()))return;
  if(dual)fprintf(stderr,"dual control seat=%u start=%u\n",relaySlot,at);
  relayStart=relayNext=at;relayTicket=get32(data+4);
 }else if(host && type==TN_SEAT_PAD && p==lane->owner && p->bootstrap && get32(data+4)==lane->ticket &&
          at>=lane->start && at>=have[slot] && at>=frame && at-frame<128 && lane->stamp[at%128]!=at){
  if(lane->leave || lane->groupUntil)return;
  /* Reserved vacancy codes must never come from a player. */
  unsigned selection=data[18]|((unsigned)data[19]<<8);
  if(selection && !BtlEmote_ValidSelection(selection))return;
  /* Preserve already queued controls until the first absent frame. */
  if(independent_seat() && (data[12]&1)==0){lane->leave=at;return;}
  if(getenv("BT3_CHECKPOINT_PAD_AUDIT"))
   fprintf(stderr,"relay input seat=%u ticket=%u at=%u margin=%u attack=%u move=%u melee=%u\n",
           (unsigned)slot,lane->ticket,at,at-have[slot],!(data[13]&16),data[16]!=idle[4],!(data[13]&128));
  /* The local demo sends a cushion of future pads. A new sample can
     replace predictions, never inputs already published to the battle.
     Keep successive edges separate even when TCP batches press/release. */
  if(independent_seat() && getenv("BT3_LOCAL_RELAY_DEMO") && getenv("BT3_RELAY_RESPONSIVE")){
   unsigned first=have[slot]>lane->start?have[slot]:lane->start;
   if(at<=lane->lastSample)return;
   if(first<frame)first=frame;
   if(first<lane->nextChange)first=lane->nextChange;
   if(first<at && lane->stamp[first%128]==first && memcmp(lane->pad[first%128],data+12,8)){
    for(unsigned t=first;t<at;t++)if(lane->stamp[t%128]==t)memcpy(lane->pad[t%128],data+12,8);
    lane->nextChange=first+2;
    fprintf(stderr,"relay edge sample=%u apply=%u margin=%u\n",at,first,first-have[slot]);
   }else if(!lane->lastSample || at!=lane->lastSample+1 ||
            memcmp(lane->pad[(at-1)%128],data+12,8))lane->nextChange=at+2;
   lane->lastSample=at;
  }
  lane->stamp[at%128]=at;memcpy(lane->pad[at%128],data+12,8);
 }
}
static int manual_relay_slot(void){
 return relayStart && checkpointObserver && phase==4 && independent_seat() &&
        !getenv("BT3_CHECKPOINT_SEAT_SCRIPT") ? (int)relaySlot : -1;
}
static void seat_send(void){
 unsigned char msg[20],pad[PAD];unsigned offset,lead=24;
 const char *requested;
 int scripted;
 if(relayWaiting || !seat_test() || !relayStart || checkpointProofStatus!=1 || replayError || peers[0].feedDone<0)return;
 /* Keep the original horizon unless explicitly tuning the private relay.
    Sample a real controller only once per outgoing batch. */
 requested=getenv("BT3_CHECKPOINT_PAD_LEAD");
 if(requested){
  int n=atoi(requested);
  if(n>=6 && n<=24)lead=(unsigned)n;
 }
 scripted=getenv("BT3_CHECKPOINT_SEAT_SCRIPT")!=NULL;
 if(relayNext<peers[0].feedHead)relayNext=peers[0].feedHead;
 if(relayNext>=(uint64_t)peers[0].feedHead+lead)return;
 if(!scripted){
  memcpy(pad,idle,PAD);
  if((practiceMenu && TagNet_PersistentFfa()) || !Port_PadRead(0,pad))memcpy(pad,idle,PAD);
  else {
   ffa_filter_confirm(pad);
   if(relayNext==relayStart)fprintf(stderr,"manual relay: device read seat=%u start=%u\n",relaySlot,relayStart);
  }
 }
 while(relayNext<UINT32_MAX && relayNext<(uint64_t)peers[0].feedHead+lead){
  offset=relayNext-relayStart;
  if(scripted){
   memcpy(pad,idle,PAD);
   unsigned duration=TagNet_DualSeat() && relaySlot==3?480:360;
   if(TagNet_DualSeat() && getenv("BT3_CHECKPOINT_KEEP_SEAT_TEST"))duration=getenv("BT3_CHECKPOINT_REPEAT_SEAT_TEST")?6000:3000;
   if(independent_seat() && offset>=duration){pad[0]&=~1;}
   if(relaySlot==3)offset+=60;
   if(relaySlot==4)offset+=30;
   if(offset%120>=10 && offset%120<22)pad[1]&=~16;
   if(offset%120>=50 && offset%120<80)pad[4]=32;
  }
  if(!scripted && independent_seat() && getenv("BT3_CHECKPOINT_MOTION_PROBE")){
   unsigned tick=offset%240;
   memcpy(pad,idle,PAD);
   if(tick>=10 && tick<60)pad[4]=(offset/240)%2?32:224;
   if(tick>=100 && tick<108)pad[1]&=~128;
  }
  /* Non-packaged test harness: one R3 edge after seat activation and
     blast-stock accumulation. Never repeat it on the late player. */
  if(!scripted && independent_seat() && getenv("BT3_CHECKPOINT_FORM_PROBE")){
   memcpy(pad,idle,PAD);
   if(relaySlot==2 && offset>=300 && offset<1000 && getenv("BT3_CHECKPOINT_FORM_CHARGE"))pad[1]&=~1;
   if(relaySlot==2 && offset>=1320 && offset<1328)pad[0]&=~4;
  }
  put32(msg,roundId);put32(msg+4,relayTicket);put32(msg+8,relayNext++);
  memcpy(msg+12,pad,6);
  memcpy(msg+18,pad+BTL_EMOTE_PAD_BYTE,2);
  /* Submit an obsolete ticket before the real first pad on the replacement
     socket. Accepting it would inject Triangle outside either script window. */
  if(TagNet_DualSeat() && relayTicket>2 && relayNext==relayStart+1 &&
     getenv("BT3_CHECKPOINT_STALE_PAD_TEST")){
   unsigned char stale[sizeof(msg)];memcpy(stale,msg,sizeof(stale));
   stale[13]&=~16;
   /* Exercise the first two tickets and, on the second replacement, the retired third ticket. */
   for(unsigned old=1;old<=2+(relayTicket==4);old++){
    put32(stale+4,old);
    send_packet(peers,TN_SEAT_PAD,stale,sizeof(stale));
   }
   fprintf(stderr,"dual stale probe seat=%u frame=%u\n",relaySlot,relayStart);
  }
  if(getenv("BT3_RELAY_TIMING"))
   fprintf(stderr,"relay send sample=%u ms=%llu\n",relayNext-1,(unsigned long long)SDL_GetTicks());
  send_packet(peers,TN_SEAT_PAD,msg,sizeof(msg));
  if(independent_seat() && !(pad[0]&1)){relayStart=0;return;}
 }
}
static void seat_apply(int slot,unsigned at,unsigned char *pad){
 RelayStream *lane=&streams[slot>=2?slot-2:0];
 memcpy(pad,idle,6);
 if(!lane->owner || at<lane->start)return;
 if(lane->leave && at>=lane->leave){
  if(!Lj_Depart(&lane->seats,&lane->player,slot,at))fprintf(stderr,"seat relay: FAIL release\n");
  fprintf(stderr,"seat relay: LEAVE at=%u\n",at);
  if(TagNet_DualSeat())fprintf(stderr,"dual leave seat=%d at=%u\n",slot,at);
  lane->owner=NULL;lane->start=lane->leave=0;memset(lane->stamp,0,sizeof(lane->stamp));
  return;
 }
 if(at==lane->start && Lj_Activate(&lane->seats,&lane->player,slot,at))
  fprintf(stderr,"seat relay: ACTIVE at=%u\n",at);
 if(lane->groupUntil){
  /* A pinned transfer predates the last fighter swap. Starting fire
     then can starve the next connection of any valid roster snapshot.
     Allow at most eight extra seconds after the final scheduled swap,
     always within the original group deadline. */
  int needRoster=preview_ten() && ffaSwapFrame && at<ffaSwapFrame+480u &&
    (ffaLastHostBind<ffaSwapFrame || !checkpointLatest ||
     checkpointLatest->info.boundary<=ffaLastHostBind);
  if(at<lane->groupUntil && (pending_starters(NULL) || needRoster))return;
  unsigned char ready[16];
  lane->groupUntil=0;lane->nextChange=at+16;
  put32(ready,roundId);put32(ready+4,lane->ticket);put32(ready+8,lane->nextChange);put32(ready+12,slot);
  send_packet(lane->owner,TN_SEAT_OFFER,ready,sizeof(ready));
  fprintf(stderr,"FFA group released seat=%d start=%u\n",slot,lane->nextChange);
  return;
 }
 if(lane->stamp[at%128]!=at && getenv("BT3_CHECKPOINT_PAD_AUDIT"))
  fprintf(stderr,"relay gap seat=%d ticket=%u at=%u\n",slot,lane->ticket,at);
 if(lane->stamp[at%128]!=at || !Lj_OwnsFrame(&lane->seats,slot,roundId,lane->ticket,at))return;
 memcpy(pad,lane->pad[at%128],6);
 memcpy(pad+BTL_EMOTE_PAD_BYTE,lane->pad[at%128]+6,2);
 if(pad[16] || pad[17]){
  static unsigned last[10];
  unsigned value=pad[16]+256u*pad[17];
  if(last[slot]!=value)fprintf(stderr,"FFA taunt seat=%d selection=%u\n",slot,value);
  last[slot]=value;
 }
 pad[0]|=9; /* no shared pause or select */
 if(!(pad[1]&16) && TagNet_DualSeat())fprintf(stderr,"dual shot seat=%d at=%u\n",slot,at);
 if(!(pad[1]&16))fprintf(stderr,"seat relay: TRIANGLE at=%u\n",at);
}
void TagNet_ThirdSeatAction(int action){
 if(action==0xae)fprintf(stderr,"seat relay: THIRD ACTION frame=%u\n",frame);
}
void TagNet_SecondSeatAction(int action){
 if(action==0xae)fprintf(stderr,"seat relay: SECOND ACTION frame=%u\n",frame);
}
void TagNet_SeatAction(int action,int original,int character,int x,int z){
 if(independent_seat() && getenv("BT3_CHECKPOINT_MOTION_PROBE"))
  fprintf(stderr,"relay pose frame=%u action=%d x=%d z=%d\n",frame,action,x,z);
 if((ffaReserved || ffaCold) && independent_seat() && action==0xae)
  fprintf(stderr,"FFA controlled attack character=%d frame=%u\n",character,frame);
 if(independent_seat() && original==0xae)
  fprintf(stderr,"seat relay: HOST ACTION frame=%u\n",frame);
 if(seat_test() && (relayStart || streams[0].owner || independent_seat()) && action==0xae)
  fprintf(stderr,"seat relay: KI ACTION frame=%u\n",frame);
}
static void checkpoint_wire_drop(Peer *p){
 if(p==ffaGuest || p==ffaWatch || ffa_member(p)>=0)ffaGuest=ffaWatch=NULL;
 for(int i=0;i<RELAY_CAP;i++)if(streams[i].owner==p){
  if(TagNet_DualSeat())fprintf(stderr,"dual drop seat=%d frame=%u\n",i+2,frame);
  Lj_Cancel(&streams[i].player);memset(&streams[i],0,sizeof(streams[i]));
 }
 if(!host && p==peers){relayStart=relayNext=relaySlot=0;relayWaiting=0;}
checkpoint_generation_release(&p->checkpointTx);memset(&p->checkpointTxInfo,0,sizeof(p->checkpointTxInfo));p->checkpointTxBound=p->checkpointPinChecked=0;free(p->checkpointSnapshot);free(p->checkpointInputs);p->checkpointSnapshot=p->checkpointInputs=NULL;memset(&p->checkpointRx,0,sizeof(p->checkpointRx));p->checkpointRequest=p->checkpointDone=0;p->checkpointStep=p->checkpointOffset=p->checkpointKind=p->checkpointEpoch=0;p->checkpointClock=p->checkpointStarted=0;p->feedNext=p->feedStart=p->feedHead=p->feedOldest=p->feedFirstHead=p->feedCatchLast=0;p->feedRequested=p->feedSeen=p->feedTarget=p->feedCaught=p->feedWaits=p->feedDelayFrame=0;p->feedStarted=p->feedPending=p->feedDone=0;p->feedClock=p->feedDeadline=0;}
static void checkpoint_wire_epoch(Peer *p){if(p->checkpointEpoch!=roundId){checkpoint_wire_drop(p);p->checkpointEpoch=roundId;}}
static void checkpoint_wire_reset(void){int i;for(i=0;i<PEERS;i++)checkpoint_wire_drop(&peers[i]);checkpoint_generation_release(&checkpointLatest);checkpointWireSnapshot=checkpointWireInputs=NULL;memset(&checkpointWireInfo,0,sizeof(checkpointWireInfo));checkpointWireAttempt=checkpointRotationTest=checkpointFreshWireAttempt=0;memset(&checkpointDirectContext,0,sizeof(checkpointDirectContext));checkpointDirectTick=checkpointDirectAttempt=0;memset(&checkpointLiveInfo,0,sizeof(checkpointLiveInfo));}
static unsigned char *checkpoint_wire_read(const char *path,unsigned max,unsigned *bytes){FILE *f;long n;unsigned char *p;if(!path || !(f=fopen(path,"rb")))return NULL;if(fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>max || fseek(f,0,SEEK_SET)){fclose(f);return NULL;}p=malloc(n);if(!p){fclose(f);return NULL;}if(fread(p,1,n,f)!=(size_t)n){free(p);fclose(f);return NULL;}fclose(f);*bytes=(unsigned)n;return p;}
static int checkpoint_wire_schemas(const TcTransferInfo *info,const unsigned char *snapshot,const unsigned char *tail){TcCombinedContext c;TcCombinedPart parts[9];TcTailContext t;unsigned count;
 if(info->snapshotBytes<280 || info->mask!=input_mask())return 0;
 if(!memcmp(snapshot,"TCBP0001",8)){
  TcBattleStamp expected={{info->build,config.stage,config.size[0]+config.size[1],(uint32_t)info->boundary},TC_BP_POST_UPDATE};TcBattlePlan plan;
  t=(TcTailContext){info->build,info->data,info->epoch,info->boundary,info->snapshotHash,info->mask};
  int valid=(!getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") || info->sourceTick>=31) && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && info->boundary<=UINT32_MAX-4096 && TcBattlePacket_Inspect(snapshot,info->snapshotBytes,&expected,&plan) && TcTail_Inspect(tail,info->tailBytes,&t,&count);
  if(valid && checkpointObserver && TagNet_PersistentFfa()){
   /* Inspect only validated TCROST08 records. TCFC0003 places the native
      gauge after 140 actor words. Validate forms against local resources before loading. */
   const unsigned char *r=plan.part[TC_BP_ROSTER].data;
   unsigned pending=0;
   const unsigned char *aura=plan.part[TC_BP_AURA].data;
   if(cw32(r+12)>10 || plan.part[TC_BP_AURA].bytes<64 || memcmp(aura,"TCAU0001",8) || cw32(aura+12)!=cw32(r+12))return 0;
   size_t offset=32;
   ffaBotPending=0;
   for(unsigned i=0;i<cw32(r+12);i++){
    const unsigned char *actor=r+offset;
    if(memcmp(actor+32,"TCFC0003",8))return 0;
    unsigned variant=cw32(actor+32+32+140*4+0x20);
    if(variant>1)return 0;
    ffaModel[i]=cw32(actor+4);ffaCostume[i]=cw32(actor+8);
    if(ffaModel[i]<250 && ffaModel[i]!=(unsigned)config.chara[i] &&
       (i<2 || i>=2+relay_count() || !ffa_at(info->boundary,NULL,i-2)))
     ffaBotPending|=1u<<i;
    pending|=variant<<i;
    offset+=cw32(actor+24);
   }
   ffaAuraMask=(int)cw32(aura+56);ffaDamagePending=pending;
  }
  return valid;
 }
 c=(TcCombinedContext){info->build,cw32(snapshot+24),cw32(snapshot+28),cw32(snapshot+32)};
 t=(TcTailContext){info->build,info->data,info->epoch,info->boundary,info->snapshotHash,info->mask};
 return TcSnapshot_Inspect(snapshot,info->snapshotBytes,&c,parts) && TcTail_Inspect(tail,info->tailBytes,&t,&count);
}
static void checkpoint_wire_prepare(void){unsigned char b[96];CheckpointGeneration *g;
 if(checkpoint_direct_enabled() || checkpointWireAttempt || !checkpointTailSaved || checkpointTail.epoch!=roundId)return;checkpointWireAttempt=1;
 if(checkpointWireSerial==UINT64_MAX || !(g=calloc(1,sizeof(*g))))goto error;
 g->refs=1;g->info=(TcTransferInfo){identity,dataIdentity,roundId,checkpointWireSerial+1,checkpointTail.boundary,checkpointTail.snapshot,0,input_mask(),0,0,0};
 g->snapshot=checkpoint_wire_read(checkpointPublished,TC_WIRE_SNAPSHOT_MAX,&g->info.snapshotBytes);
 g->inputs=checkpoint_wire_read(getenv("BT3_CHECKPOINT_TAIL_OUT"),TC_WIRE_TAIL_MAX,&g->info.tailBytes);
 if(!g->snapshot || !g->inputs)goto discard;
 g->info.tailHash=TcTransfer_Hash(g->inputs,g->info.tailBytes);
 if(TcTransfer_Hash(g->snapshot,g->info.snapshotBytes)!=g->info.snapshotHash || !TcTransfer_Begin(&g->info,b,sizeof(b)) || !checkpoint_wire_schemas(&g->info,g->snapshot,g->inputs))goto discard;
 checkpoint_generation_publish(g);checkpointLiveInfo=g->info;
 fprintf(stderr,"checkpoint wire: READY snapshot=%u tail=%u frame=%u; source continues\n",checkpointWireInfo.snapshotBytes,checkpointWireInfo.tailBytes,(unsigned)checkpointWireInfo.boundary);return;
 discard:checkpoint_generation_release(&g);
 error:fprintf(stderr,"checkpoint wire: REJECT source schema/file state; prior generation unchanged\n");
}
/* Prepare both confirmed blobs privately. A rejected candidate cannot replace
   the latest generation or reset history; active connections retain their own
   payload reference and feed metadata. This remains an opt-in prepared test. */
static void checkpoint_wire_fresh_prepare(void){CheckpointGeneration *g;unsigned char b[TC_WIRE_HEADER];char path[4096];
 if(!host || resim || !getenv("BT3_CHECKPOINT_WIRE_SEND") || !getenv("BT3_CHECKPOINT_FRESH_PUBLISH") || (!checkpointLatest && !checkpoint_direct_enabled()) || !freshSaved || freshTailState!=1 || checkpointFreshWireAttempt)return;
 checkpointFreshWireAttempt=1;
 if(resim || checkpointTailError || freshEpoch!=roundId || freshMask!=input_mask() || checkpointHistory.epoch!=freshEpoch || checkpointHistory.first>(uint64_t)freshFrame+1 || checkpointHistory.next<(uint64_t)freshFrame+1+checkpoint_fresh_rows() || (checkpointLatest && freshFrame<=checkpointLatest->info.boundary) || checkpointWireSerial==UINT64_MAX)goto error;
 if(!(g=calloc(1,sizeof(*g))))goto error;g->refs=1;
 g->info=(TcTransferInfo){identity,dataIdentity,freshEpoch,checkpointWireSerial+1,freshFrame,freshHash,0,freshMask,0,0,0};
 if(snprintf(path,sizeof(path),"%s.inputs",freshPublished)>=(int)sizeof(path))goto discard;
 g->snapshot=checkpoint_wire_read(freshPublished,TC_WIRE_SNAPSHOT_MAX,&g->info.snapshotBytes);
 g->inputs=checkpoint_wire_read(path,TC_WIRE_TAIL_MAX,&g->info.tailBytes);
 if(!g->snapshot || !g->inputs)goto discard;
 if(getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") && !memcmp(g->snapshot,"TCBP0001",8))g->info.sourceTick=freshTick;
 if(getenv("BT3_CHECKPOINT_FRESH_PUBLISH_BAD_HASH_TEST"))g->snapshot[g->info.snapshotBytes-1]^=1;
 g->info.tailHash=TcTransfer_Hash(g->inputs,g->info.tailBytes);
 if(TcTransfer_Hash(g->snapshot,g->info.snapshotBytes)!=g->info.snapshotHash || !TcTransfer_Begin(&g->info,b,sizeof(b)) || !checkpoint_wire_schemas(&g->info,g->snapshot,g->inputs))goto discard;
 if(!checkpointLatest && checkpoint_direct_enabled())checkpointLiveInfo=g->info;
 checkpoint_generation_publish(g);
 fprintf(stderr,"checkpoint fresh wire: PUBLISHED serial=%llu boundary=%llu tick=%u oldest=%llu head=%llu; atomic snapshot/tail, existing connections pinned, history unchanged\n",(unsigned long long)g->info.serial,(unsigned long long)g->info.boundary,freshTick,(unsigned long long)checkpointHistory.first,(unsigned long long)checkpointHistory.next);return;
 discard:checkpoint_generation_release(&g);
 error:fprintf(stderr,"checkpoint fresh wire: REJECT candidate/context/hash/schema; prior generation/history unchanged\n");
}
/* Diagnostic version rotation reuses the SAME capture. It does not refresh its age. */
static void checkpoint_generation_rotate_test(Peer *p){CheckpointGeneration *g,*old=checkpointLatest;TcTailContext c;size_t bytes;
 if(checkpointRotationTest || !getenv("BT3_CHECKPOINT_GENERATION_ROTATE_TEST") || !old || !p->checkpointTx || p->checkpointStep!=1 || !p->checkpointOffset || old->info.serial==UINT64_MAX)return;
 g=calloc(1,sizeof(*g));if(!g)return;g->refs=1;g->info=old->info;g->info.serial++;
 g->snapshot=malloc(g->info.snapshotBytes);g->inputs=malloc(g->info.tailBytes);
 if(!g->snapshot || !g->inputs){checkpoint_generation_release(&g);return;}
 memcpy(g->snapshot,old->snapshot,g->info.snapshotBytes);memset(g->inputs,0xab,g->info.tailBytes);
 /* A shorter subset of the REAL confirmed tail makes payload mixing detectable. */
 c=(TcTailContext){old->info.build,old->info.data,old->info.epoch,old->info.boundary,old->info.snapshotHash,old->info.mask};
 if(!TcTail_Encode(&checkpointHistory,&c,128,g->inputs,g->info.tailBytes,&bytes)){checkpoint_generation_release(&g);return;}
 g->info.tailBytes=(unsigned)bytes;g->info.tailHash=TcTransfer_Hash(g->inputs,bytes);
 if(!checkpoint_wire_schemas(&g->info,g->snapshot,g->inputs)){checkpoint_generation_release(&g);return;}
 checkpoint_generation_publish(g);checkpointRotationTest=1;
 fprintf(stderr,"checkpoint generation: ROTATED latest=%llu pinned=%llu offset=%u latest_tail=128 pinned_tail=256; SAME capture, no freshness refresh\n",(unsigned long long)g->info.serial,(unsigned long long)p->checkpointTxInfo.serial,p->checkpointOffset);
}
static int checkpoint_refresh_packet(Peer *p,int type,const unsigned char *data,unsigned n){
 TcFeedContext c;uint64_t at,hash;unsigned status;unsigned char reply[TC_VERIFY_BYTES];CheckpointGeneration *g;
 if(type!=TN_CHECKPOINT_REFRESH)return 0;
 if(!getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST") || !checkpoint_wire_enabled() || !p->hello || phase!=4 || p->checkpointEpoch!=roundId)return 1;
 if(host){
  if(!p->bootstrap || !p->loaded || p->role<TN_PLAYERS || p->checkpointDone!=1 || !p->checkpointTxBound)return 1;
  c=checkpoint_feed_context(&p->checkpointTxInfo);
  if(!TcVerify_Read(data,n,&c,&at,&hash,&status) || status!=TC_VERIFY_REQUEST || hash!=c.snapshot)return 1;
  status=getenv("BT3_CHECKPOINT_MID_REFRESH_TEST")?TC_VERIFY_WAIT:TC_VERIFY_REJECT;g=checkpointLatest;
  if(checkpointHistory.epoch==roundId && !checkpointTailError && at<checkpointHistory.first){
   status=TC_VERIFY_WAIT;
   /* Keep one admission window of input history available while the
      returning custom fighter finishes resource preparation. */
   if(g && (!ffaCold || g->info.boundary>=checkpointHistory.first+LJ_MAX_LEAD) &&
      g->refs<UINT32_MAX && (getenv("BT3_CHECKPOINT_MID_REFRESH_TEST")?(getenv("BT3_CHECKPOINT_REPEAT_RECOVERY_TEST")?TcRefresh_BridgedReady(&p->checkpointTxInfo,&g->info,at,checkpointHistory.first,checkpointHistory.next):TcRefresh_AdvancedReady(&p->checkpointTxInfo,&g->info,at,checkpointHistory.first,checkpointHistory.next)):TcRefresh_TransferReady(&p->checkpointTxInfo,&g->info,checkpointHistory.first,checkpointHistory.next)))status=TC_VERIFY_ACCEPT;
  }
  if(!TcVerify_Encode(&c,at,hash,status,reply,sizeof(reply)))return 1;
  send_packet(p,TN_CHECKPOINT_REFRESH,reply,sizeof(reply));
  if(status==TC_VERIFY_ACCEPT){
   fprintf(stderr,"checkpoint refresh: EXPIRED peer=%d missing=%llu oldest=%llu head=%llu\n",p->role,(unsigned long long)at,(unsigned long long)checkpointHistory.first,(unsigned long long)checkpointHistory.next);
   checkpoint_wire_drop(p);p->checkpointEpoch=roundId;p->checkpointTx=g;g->refs++;p->checkpointTxInfo=g->info;p->checkpointTxBound=1;p->checkpointRequest=1;p->checkpointStarted=SDL_GetTicks();
   fprintf(stderr,"checkpoint refresh: SEND serial=%llu boundary=%llu peer=%d; same socket, prior observers pinned, source history unchanged\n",(unsigned long long)g->info.serial,(unsigned long long)g->info.boundary,p->role);
  }
  return 1;
 }
 if(!checkpoint_observer_apply() || (replayLoaded && !(checkpointMidHolding && getenv("BT3_CHECKPOINT_MID_REFRESH_TEST"))) || !checkpointRefreshReply || !TcVerify_Read(data,n,&checkpointRefreshContext,&at,&hash,&status) || memcmp(data,checkpointRefreshRequest,56))return 1;
 if(status==TC_VERIFY_REJECT){checkpointRefreshReply=-1;return 1;}
 if(status==TC_VERIFY_ACCEPT){
  checkpointRefreshSerial=checkpointRefreshContext.serial;checkpointRefreshBoundary=checkpointRefreshContext.boundary;
  checkpoint_wire_drop(p);p->checkpointEpoch=roundId;p->checkpointRequest=1;p->checkpointStarted=p->checkpointClock=SDL_GetTicks();
  if(!(checkpointMidHolding && getenv("BT3_CHECKPOINT_MID_REFRESH_TEST"))){memset(&replayFeed,0,sizeof(replayFeed));replayLoaded=replayError=0;}checkpointProofStatus=0;checkpointRefreshReply=TC_VERIFY_ACCEPT;
  fprintf(stderr,"checkpoint refresh: RECEIVER RESET old_serial=%llu; %s\n",(unsigned long long)checkpointRefreshSerial,checkpointMidHolding?"old native world/replay held; replacement staged only":"no old input cache or native state applied");
 }
 return 1;
}
static int checkpoint_verify_packet(Peer *p,int type,const unsigned char *data,unsigned n){
 TcFeedContext c;uint64_t at,hash;unsigned status,result;unsigned char reply[TC_VERIFY_BYTES];
 if(type!=TN_CHECKPOINT_VERIFY)return 0;
 if(!getenv("BT3_CHECKPOINT_AUTO_VERIFY") || !checkpoint_wire_enabled() || phase!=4 || !p->hello || (host && !p->loaded) || (host && p->role<TN_PLAYERS) || p->checkpointEpoch!=roundId || p->checkpointDone!=1)return 1;
 c=checkpoint_feed_context(host?&p->checkpointTxInfo:&p->checkpointRx.info);
 if(!TcVerify_Read(data,n,&c,&at,&hash,&status))return 1;
 if(host){
  if(!p->checkpointTxBound || status!=TC_VERIFY_REQUEST)return 1;
  result=TC_VERIFY_REJECT;
  if(!resim && !checkpointTailError && checkpointHistory.epoch==roundId && at>=checkpointHistory.first && at<checkpointHistory.next){
   if(at>=checked || at>=confirmed())result=TC_VERIFY_WAIT;
   else if(at<=UINT32_MAX && checkpointProof[at%RING].epoch==roundId && checkpointProof[at%RING].frame==at && checkpointProof[at%RING].hash==hash)result=TC_VERIFY_ACCEPT;
  }
  if(result==TC_VERIFY_REJECT)fprintf(stderr,"verification failed source=%llu host=%u first=%llu next=%llu stored=%u comparable=%d resim=%d\n",(unsigned long long)at,frame,(unsigned long long)checkpointHistory.first,(unsigned long long)checkpointHistory.next,checkpointProof[at%RING].frame,checkpointProof[at%RING].hash==hash,resim);
  if(TcVerify_Encode(&c,at,hash,result,reply,sizeof(reply)))send_packet(p,TN_CHECKPOINT_VERIFY,reply,sizeof(reply));
  if(result==TC_VERIFY_ACCEPT && p->watchOnly){
   if(p->watchOnly==1 && p==ffaX.from && !ffaX.historySending){
    p->watchOnly=2;ffa_discard();ffa_send_score(p,0,0);
    fprintf(stderr,"FFA spectator active frame=%u\n",frame);
   }
  }else if(result==TC_VERIFY_ACCEPT)ffa_offer(p,at);
  if(result!=TC_VERIFY_WAIT)fprintf(stderr,"checkpoint verify: %s peer=%d source_frame=%llu serial=%llu; confirmed state comparison, spectator only\n",result==TC_VERIFY_ACCEPT?"ACCEPT":"REJECT",p->role,(unsigned long long)at,(unsigned long long)c.serial);
 }else if(checkpoint_observer_apply() && !memcmp(data,checkpointProofRequest,56) && status!=TC_VERIFY_REQUEST){
  if(status==TC_VERIFY_ACCEPT)checkpointProofStatus=1;
  else if(status==TC_VERIFY_REJECT){checkpointProofStatus=-1;fprintf(stderr,"checkpoint observer: AUTO VERIFY REJECT host state mismatch/stale boundary; spectator not activated\n");}
 }
 return 1;
}
static int checkpoint_wire_packet(Peer *p,int type,const unsigned char *data,unsigned n){unsigned char b[16];const char *out;char path[4096];int kind;
 if(checkpoint_refresh_packet(p,type,data,n))return 1;
 if(checkpoint_verify_packet(p,type,data,n))return 1;
 if(checkpoint_feed_packet(p,type,data,n))return 1;
 if(type<TN_CHECKPOINT_REQUEST || type>TN_CHECKPOINT_ACK)return 0;
 if(!checkpoint_wire_enabled() || !p->hello || phase!=4 || (host && !p->loaded))return 1;
 checkpoint_wire_epoch(p);
 if(host){
  if(!getenv("BT3_CHECKPOINT_WIRE_SEND"))return 1;
  if(type==TN_CHECKPOINT_REQUEST && n==4 && get32(data)==roundId && !p->checkpointRequest){p->checkpointRequest=1;p->checkpointStarted=SDL_GetTicks();}
  else if(type==TN_CHECKPOINT_ACK && p->checkpointTxBound && p->checkpointStep==3 && n==16 && TcTransfer_End(&p->checkpointTxInfo,b,sizeof(b)) && !memcmp(data,b,16)){p->checkpointDone=1;checkpoint_generation_release(&p->checkpointTx);fprintf(stderr,"checkpoint wire: ACK PASS peer=%d elapsed_ms=%llu source_frame=%u; no admission\n",p->role,(unsigned long long)(SDL_GetTicks()-p->checkpointStarted),frame);}
  return 1;
 }
 out=getenv("BT3_CHECKPOINT_WIRE_RECEIVE");if(!out || !p->checkpointRequest || p->checkpointDone)return 1;
 kind=type==TN_CHECKPOINT_BEGIN?TC_WIRE_BEGIN:type==TN_CHECKPOINT_CHUNK?TC_WIRE_CHUNK:type==TN_CHECKPOINT_END?TC_WIRE_END:0;
 if(!kind)goto error;
 if(!p->checkpointSnapshot){p->checkpointSnapshot=malloc(TC_WIRE_SNAPSHOT_MAX);p->checkpointInputs=malloc(TC_WIRE_TAIL_MAX);if(!p->checkpointSnapshot || !p->checkpointInputs || !TcTransfer_Init(&p->checkpointRx,identity,dataIdentity,roundId,p->checkpointSnapshot,TC_WIRE_SNAPSHOT_MAX,p->checkpointInputs,TC_WIRE_TAIL_MAX))goto error;}
 if(!TcTransfer_Receive(&p->checkpointRx,kind,data,n))goto error;
 if(kind==TC_WIRE_BEGIN)p->checkpointStarted=SDL_GetTicks();
 if(p->checkpointRx.state==2){TcTransferInfo *info=&p->checkpointRx.info;
  if(!checkpoint_wire_schemas(info,p->checkpointSnapshot,p->checkpointInputs))goto error;
  if(checkpointRefreshSerial && (info->serial<=checkpointRefreshSerial || info->boundary<=checkpointRefreshBoundary))goto error;
  if(getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") && !memcmp(p->checkpointSnapshot,"TCBP0001",8)){
   if(!info->sourceTick || (checkpointWholeOriginFrame && !TcTransfer_ClockMatches(checkpointWholeOriginTick,checkpointWholeOriginFrame,info->sourceTick,info->boundary)))goto error;
   if(!checkpointWholeOriginFrame){checkpointWholeOriginFrame=(unsigned)info->boundary;checkpointWholeOriginTick=info->sourceTick;}
   fprintf(stderr,"checkpoint wire clock: PASS serial=%llu source_tick=%u boundary=%llu; verified transfer metadata, no environment tick\n",(unsigned long long)info->serial,info->sourceTick,(unsigned long long)info->boundary);
  }else if(getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST") && !memcmp(p->checkpointSnapshot,"TCBP0001",8) && !checkpointWholeOriginFrame)checkpointWholeOriginFrame=(unsigned)info->boundary;
  /* Test artifacts only: no game state is applied or input ownership granted. */
  if(snprintf(path,sizeof(path),"%s.inputs",out)>=(int)sizeof(path) || !checkpoint_atomic_write(path,p->checkpointInputs,info->tailBytes) || snprintf(path,sizeof(path),"%s.boundary",out)>=(int)sizeof(path) || !checkpoint_atomic_write(path,p->checkpointSnapshot,info->snapshotBytes))goto error;
  if(!TcTransfer_End(info,b,sizeof(b)))goto error;send_packet(p,TN_CHECKPOINT_ACK,b,sizeof(b));p->checkpointDone=1;
  fprintf(stderr,"checkpoint wire: RECEIVE PASS snapshot=%u tail=%u source_frame=%u local_frame=%u; schemas verified, no apply\n",info->snapshotBytes,info->tailBytes,(unsigned)info->boundary,frame);
 }
 return 1;
 error:p->checkpointDone=-1;TcTransfer_Abort(&p->checkpointRx);fprintf(stderr,"checkpoint wire: REJECT incomplete/context/order/hash/schema/file state; battle unchanged\n");return 1;
}
static void checkpoint_wire_tick(Peer *p){unsigned char b[TC_WIRE_PACKET];size_t bytes;unsigned budget,remaining,n;Uint64 now;
 if(!checkpoint_wire_enabled() || !p->hello || (host && !p->loaded) || phase!=4)return;
 checkpoint_wire_epoch(p);checkpoint_wire_fresh_prepare();if(checkpointWarmDelay!=1)checkpoint_feed_tick(p);if(p->checkpointDone)return;now=SDL_GetTicks();
 if(!host){
  if(!getenv("BT3_CHECKPOINT_WIRE_RECEIVE"))return;
  if(p->checkpointRequest && now-p->checkpointStarted>(p->checkpointRx.state?15000:checkpoint_queue_ms())){p->checkpointDone=-1;TcTransfer_Abort(&p->checkpointRx);fprintf(stderr,"checkpoint wire: TIMEOUT receiver; battle unchanged\n");return;}
  if(!p->checkpointRequest || (!p->checkpointRx.state && now-p->checkpointClock>=1000)){put32(b,roundId);send_packet(p,TN_CHECKPOINT_REQUEST,b,4);if(!p->checkpointRequest)p->checkpointStarted=now;p->checkpointRequest=1;p->checkpointClock=now;}return;
 }
 if(ffaX.enabled && (ffaX.state!=FX_DONE || ffaX.from!=p || (p->watchOnly && ffaX.historySending)))return;
 if(!getenv("BT3_CHECKPOINT_WIRE_SEND") || !p->checkpointRequest)return;
 if(now-p->checkpointStarted>(p->checkpointStep?15000:90000)){p->checkpointDone=-1;fprintf(stderr,"checkpoint wire: TIMEOUT; battle unchanged\n");return;}
 checkpoint_wire_prepare();if(!checkpointWireSnapshot || checkpointWireInfo.epoch!=roundId || now-p->checkpointClock<16 || p->tn-p->off>32768)return;
 p->checkpointClock=now;
 /* New files are not mounted until after the newcomer verifies the
    previous roster. A post-bind snapshot can therefore span file
    distribution if it has a generous confirmed input history margin.
    Never cross a previous model change or switch a pinned transfer. */
 int recent=preview_ten() && ffaCold &&
            checkpointLatest && checkpointHistory.epoch==roundId && !checkpointTailError &&
            checkpointLatest->info.epoch==roundId &&
            checkpointLatest->info.boundary>ffaLastHostBind &&
            checkpointHistory.next>=checkpointLatest->info.boundary &&
            checkpointLatest->info.boundary<=frame &&
            frame-checkpointLatest->info.boundary<=FFA_BACKFILL-LH_CAPACITY;
 /* A recent replacement must not replay an earlier model load, which
    consumes client-local cosmetic RNG. Wait for the completed bind. */
 unsigned prior=ffaCold && TagNet_DualSeat()?ffaSwapFrame:ffaPriorAt;
 if(!p->checkpointTxBound && ffaCold && prior && getenv("BT3_CHECKPOINT_RECENT_TEST") &&
    (ffaLastHostBind<prior || !checkpointLatest || checkpointLatest->info.boundary<=ffaLastHostBind))return;
 if(!p->checkpointTxBound && ffaCold && ffaCount==2 && getenv("BT3_CHECKPOINT_POST_SWAP_TEST") &&
    checkpointLatest && checkpointLatest->info.boundary<ffaPriorAt)return;
 if(!p->checkpointTxBound && !recent && ffaCold && prior && !ffaX.prepareFrame && (ffaX.receivedFull || ffaX.tx==2 || ffaX.sentHistoryFile) &&
    checkpointLatest && checkpointLatest->info.boundary<ffaX.distributionFrame)return;
 /* An overlapping capture must also follow the last model bind. */
 if(!p->checkpointTxBound && ffaX.prepareFrame){
  if(!checkpointLatest || (!recent && checkpointLatest->info.boundary<ffaX.prepareFrame) ||
     checkpointLatest->info.boundary<=ffaLastHostBind)return;
  fprintf(stderr,"FFA capture selected boundary=%llu complete=%u frame=%u\n",
          (unsigned long long)checkpointLatest->info.boundary,ffaX.distributionFrame,frame);
 }
 if(!p->checkpointTxBound && recent && ffaX.distributionFrame>checkpointLatest->info.boundary)
  fprintf(stderr,"FFA pre-distribution capture reused boundary=%llu bind=%u frame=%u\n",
    (unsigned long long)checkpointLatest->info.boundary,ffaLastHostBind,frame);
 if(!p->checkpointTxBound){if(!checkpointLatest || checkpointLatest->refs==UINT32_MAX)return;p->checkpointTx=checkpointLatest;p->checkpointTx->refs++;p->checkpointTxInfo=p->checkpointTx->info;p->checkpointTxBound=1;}
 if(!p->checkpointTx)return;
 if(!p->checkpointStep){p->checkpointStarted=now;if(!TcTransfer_Begin(&p->checkpointTxInfo,b,sizeof(b)))return;send_packet(p,TN_CHECKPOINT_BEGIN,b,96);p->checkpointStep=1;}
 /* Limit catch-up traffic even on a clear link. Never start a new
    burst with backed-up input traffic on this connection. */
 unsigned chunks=TagNet_DualSeat() && getenv("BT3_CHECKPOINT_SHORT_TAIL_TEST")?12u:4u;
 for(budget=0;budget<chunks && p->checkpointStep==1 && p->tn-p->off<QUEUE/4-MAX_PACKET;budget++){
  remaining=(p->checkpointKind?p->checkpointTxInfo.tailBytes:p->checkpointTxInfo.snapshotBytes)-p->checkpointOffset;n=remaining>TC_WIRE_PAYLOAD?TC_WIRE_PAYLOAD:remaining;
  if(!TcTransfer_Chunk(p->checkpointTxInfo.serial,p->checkpointKind,p->checkpointOffset,(p->checkpointKind?p->checkpointTx->inputs:p->checkpointTx->snapshot)+p->checkpointOffset,n,b,sizeof(b),&bytes))return;
  send_packet(p,TN_CHECKPOINT_CHUNK,b,(unsigned)bytes);p->checkpointOffset+=n;
  if(n==remaining){p->checkpointOffset=0;if(p->checkpointKind)p->checkpointStep=2;else p->checkpointKind=1;}
 }
 if(p->checkpointStep==2 && TcTransfer_End(&p->checkpointTxInfo,b,sizeof(b))){send_packet(p,TN_CHECKPOINT_END,b,16);p->checkpointStep=3;}
 checkpoint_generation_rotate_test(p);
}

#include "tag_net_checkpoint_feed.h"

/* Same-host concurrent experiment watermark; never a remote clock protocol. */
static void checkpoint_live_source_mark(void){static uint64_t sequence;static Uint64 previous;unsigned char p[TC_LIVE_BYTES];char part[4096];FILE *f;TcLiveProbe mark;TcFeedContext c;const char *path=getenv("BT3_CHECKPOINT_LIVE_OUT"),*nonce=getenv("BT3_CHECKPOINT_RUN_NONCE");int ok;
 if(!path || !nonce || !host || !checkpointWireSnapshot || checkpointWireInfo.epoch!=roundId || checkpointHistory.epoch!=roundId || SDL_GetTicks()-previous<32)return;
 /* This private watermark belongs to the original diagnostic observer. New
    arrivals use their own wire/feed metadata, never this local file. */
 if(checkpoint_direct_enabled() && checkpointHistory.first<=checkpointLiveInfo.boundary)return;
 previous=SDL_GetTicks();c=checkpoint_feed_context(&checkpointLiveInfo);mark=(TcLiveProbe){strtoull(nonce,NULL,16),++sequence,checkpointHistory.first,checkpointHistory.next,frame,SDL_GetPerformanceCounter(),SDL_GetPerformanceFrequency()};
 if(!TcLiveProbe_Encode(&c,&mark,p,sizeof(p)) || snprintf(part,sizeof(part),"%s.part",path)>=(int)sizeof(part) || !(f=fopen(part,"wb")))goto error;
 ok=fwrite(p,1,sizeof(p),f)==sizeof(p);if(fclose(f))ok=0;if(!ok)goto error;
 /* Keep the old complete marker if a Windows reader briefly denies delete
    sharing. Retry on a later tick without ever pausing the source. */
#ifdef _WIN32
 if(!MoveFileExA(part,path,MOVEFILE_REPLACE_EXISTING)){DWORD error=GetLastError();if(error==ERROR_SHARING_VIOLATION || error==ERROR_ACCESS_DENIED)return;goto error;}
#else
 if(rename(part,path))goto error;
#endif
 return;
 error:fprintf(stderr,"checkpoint concurrent: REJECT source watermark write\n");
}
