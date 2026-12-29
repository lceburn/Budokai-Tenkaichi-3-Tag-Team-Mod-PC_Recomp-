/* Confirmed-input delivery: bounded test transfer or quarantined continuous replay. */
static TcFeedContext checkpoint_feed_context(const TcTransferInfo *i){return (TcFeedContext){i->build,i->data,i->epoch,i->serial,i->boundary,i->snapshotHash,i->mask};}
static int checkpoint_feed_audit(const char *path,const unsigned char *data,unsigned bytes){FILE *f;unsigned char size[4];int ok;if(!path || !(f=fopen(path,"ab")))return 0;size[0]=bytes;size[1]=bytes>>8;size[2]=bytes>>16;size[3]=bytes>>24;ok=fwrite(size,1,4,f)==4 && fwrite(data,1,bytes,f)==bytes;if(fclose(f))ok=0;return ok;}
static void checkpoint_feed_fail(Peer *p){p->feedDone=-1;p->feedPending=0;fprintf(stderr,"checkpoint feed: REJECT context/order/window/timeout/audit; battle unchanged\n");}
/* The regular wire cache holds ten seconds. While a verified preview
   roster is unchanged, backfill an older contiguous window from confirmed
   native inputs. Stamps reject wrapped or missing rows. No prediction,
   larger packets, or changes to the receiver's live proof threshold.
   Each backfill head is a full window ahead of the requested row, so
   verification cannot start until the normal feed takes over. */
static const LhHistory *ffa_backfill(const TcFeedContext *c,uint64_t first){
 static LhHistory window;
 if(!preview_ten() || !ffaCold || first>=checkpointHistory.first ||
    first<=c->boundary || checkpointHistory.next-first>FFA_BACKFILL ||
    checkpointHistory.next>confirmed() || first>UINT32_MAX-LH_CAPACITY ||
    c->epoch!=roundId || c->mask!=1023 || resim)return NULL;
 if(!Lh_Init(&window,c->epoch,first))return NULL;
 for(unsigned t=(unsigned)first;t<first+LH_CAPACITY;t++){
  unsigned char row[LH_FRAME_BYTES];
  for(unsigned i=0;i<LH_PLAYERS;i++){
   if(inputStamp[i][t%RING]!=t)return NULL;
   memcpy(row+i*PAD,inputs[i][t%RING],PAD);
  }
  if(!Lh_Append(&window,c->epoch,t,row,sizeof(row)))return NULL;
 }
 return &window;
}
static int checkpoint_feed_packet(Peer *p,int type,const unsigned char *data,unsigned bytes){unsigned char packet[TC_FEED_MAX],rows[LH_BATCH*LH_FRAME_BYTES];TcFeedContext c;TcFeedRange range;uint64_t first;unsigned count;size_t size;int status;const char *audit;
 if(type<TN_CHECKPOINT_FEED_REQUEST || type>TN_CHECKPOINT_FEED_STATUS)return 0;
 if(!checkpoint_wire_enabled() || !p->hello || phase!=4 || p->checkpointEpoch!=roundId || p->checkpointDone!=1)return 1;
 if(host){
  if(!getenv("BT3_CHECKPOINT_FEED_SEND") || !getenv("BT3_CHECKPOINT_WIRE_SEND") || p->feedDone)return 1;
  if(!p->checkpointTxBound)goto error;
  c=checkpoint_feed_context(&p->checkpointTxInfo);
  if(type!=TN_CHECKPOINT_FEED_REQUEST || !TcFeed_RequestRead(data,bytes,&c,&first,&count) || checkpointTailError || checkpointHistory.epoch!=roundId || c.epoch!=roundId || c.mask!=input_mask())goto error;
  if(!p->checkpointPinChecked && checkpointWireInfo.serial!=c.serial){p->checkpointPinChecked=1;fprintf(stderr,"checkpoint generation: FEED PIN PASS latest=%llu connection=%llu; existing stream context retained\n",(unsigned long long)checkpointWireInfo.serial,(unsigned long long)c.serial);}
  const LhHistory *history=&checkpointHistory;
  if(first<checkpointHistory.first && preview_ten() && ffaCold){
   history=ffa_backfill(&c,first);
   if(!history)history=&checkpointHistory;
   else if(first==c.boundary+1+(p->checkpointTxInfo.tailBytes-TC_TAIL_HEADER)/LH_FRAME_BYTES)
    fprintf(stderr,"FFA backfill first=%llu live=%llu\n",(unsigned long long)first,(unsigned long long)checkpointHistory.next);
  }
  if(first<history->first || first>=history->next || p->tn-p->off>32768 || SDL_GetTicks()-p->feedClock<16){if(!TcFeed_StatusEncode(&c,first,history->first,history->next,packet,sizeof(packet)))goto error;send_packet(p,TN_CHECKPOINT_FEED_STATUS,packet,TC_FEED_STATUS);if(first<history->first)fprintf(stderr,"checkpoint feed: STALE peer=%d first=%llu oldest=%llu head=%llu source_frame=%u; new checkpoint required, no join wait\n",p->role,(unsigned long long)first,(unsigned long long)history->first,(unsigned long long)history->next,frame);return 1;}
  if(count>history->next-first)count=(unsigned)(history->next-first);
  if(!TcFeed_Encode(history,&c,first,count,packet,sizeof(packet),&size))goto error;
  audit=getenv(c.boundary!=checkpointTail.boundary?"BT3_CHECKPOINT_FRESH_FEED_AUDIT":"BT3_CHECKPOINT_FEED_AUDIT");if(audit && !checkpoint_feed_audit(audit,packet,(unsigned)size))goto error;
  send_packet(p,TN_CHECKPOINT_FEED_DATA,packet,(unsigned)size);p->feedClock=SDL_GetTicks();return 1;
 }
 audit=getenv("BT3_CHECKPOINT_FEED_RECEIVE");if(!audit || !p->feedStarted || !p->feedPending || p->feedDone)return 1;
 c=checkpoint_feed_context(&p->checkpointRx.info);
 if(type==TN_CHECKPOINT_FEED_DATA){
  if(!TcFeed_Read(data,bytes,&c,p->feedNext,p->feedRequested,rows,sizeof(rows),&range) || range.head<p->feedHead || range.oldest<p->feedOldest || !checkpoint_feed_audit(audit,data,bytes))goto error;
  if(checkpoint_observer_apply() && (!replayFeed.ready || !TcReplay_Accept(&replayFeed,data,bytes)))goto error;
  if(checkpoint_observer_apply())checkpointObserverHeadAt=SDL_GetTicks();
  if(!p->feedFirstHead)p->feedFirstHead=range.head;
  if(p->feedSeen>UINT32_MAX-range.count)goto error;
  p->feedNext+=range.count;p->feedSeen+=range.count;p->feedHead=range.head;p->feedOldest=range.oldest;p->feedPending=0;
  if(p->feedNext==range.head && p->feedCatchLast!=range.head){p->feedCatchLast=range.head;p->feedCaught++;}
  if(checkpoint_observer_follow())p->feedDeadline=SDL_GetTicks()+10000;
  if(p->feedTarget && p->feedSeen==p->feedTarget){if(p->feedHead<=p->feedFirstHead+120 || p->feedCaught<2)goto error;p->feedDone=1;fprintf(stderr,"checkpoint feed: DELIVERY FOLLOW PASS rows=%u caught_heads=%u first=%llu next=%llu oldest=%llu head=%llu local_frame=%u; no simulation apply/admission\n",p->feedSeen,p->feedCaught,(unsigned long long)p->feedStart,(unsigned long long)p->feedNext,(unsigned long long)p->feedOldest,(unsigned long long)p->feedHead,frame);}
  return 1;
 }
 if(type!=TN_CHECKPOINT_FEED_STATUS || !(status=TcFeed_StatusRead(data,bytes,&c,p->feedNext,&range)) || range.head<p->feedHead || range.oldest<p->feedOldest)goto error;
 p->feedHead=range.head;p->feedOldest=range.oldest;p->feedPending=0;p->feedWaits++;if(checkpoint_observer_follow())p->feedDeadline=SDL_GetTicks()+10000;if(checkpoint_observer_apply())checkpointObserverHeadAt=SDL_GetTicks();
 if(status==TC_FEED_STALE){p->feedDone=-2;fprintf(stderr,"checkpoint feed: NEEDS NEW CHECKPOINT first=%llu oldest=%llu head=%llu local_frame=%u; stale stream never applied\n",(unsigned long long)p->feedNext,(unsigned long long)range.oldest,(unsigned long long)range.head,frame);}
 return 1;
 error:checkpoint_feed_fail(p);return 1;
}
static void checkpoint_feed_tick(Peer *p){const char *out,*setting;unsigned target,delay,initial;unsigned char request[TC_FEED_REQUEST];TcFeedContext c;Uint64 now;
 if(checkpointMidHolding)return;
 if(host || p->checkpointDone!=1 || p->checkpointRx.state!=2 || !(out=getenv("BT3_CHECKPOINT_FEED_RECEIVE")) || p->feedDone)return;
 if(checkpoint_observer_apply() && !replayFeed.ready)return;
 now=SDL_GetTicks();
 if(!p->feedStarted){
  setting=getenv("BT3_CHECKPOINT_FEED_COUNT");target=setting?(unsigned)strtoul(setting,NULL,10):1024;
  initial=(p->checkpointRx.info.tailBytes-TC_TAIL_HEADER)/LH_FRAME_BYTES;
  if(checkpoint_observer_follow())target=0;
  if((target && (target<256 || target>4096)) || p->checkpointRx.info.boundary>UINT64_MAX-1-initial-target) {checkpoint_feed_fail(p);return;}
  /* Feed starts exactly after the frozen initial tail's last input. */
  p->feedNext=p->checkpointRx.info.boundary+1+initial;p->feedStart=p->feedNext;p->feedTarget=target;p->feedStarted=1;p->feedDelayFrame=frame;p->feedDeadline=now+60000;
 }
 if(now>p->feedDeadline){checkpoint_feed_fail(p);return;}
 setting=getenv("BT3_CHECKPOINT_FEED_DELAY_FRAMES");delay=setting?(unsigned)strtoul(setting,NULL,10):32;if(delay>2000){checkpoint_feed_fail(p);return;}
 if(frame<p->feedDelayFrame || frame-p->feedDelayFrame<delay || p->feedPending || now-p->feedClock<16 || p->tn-p->off>32768)return;
 p->feedRequested=checkpoint_observer_follow()?LH_BATCH:p->feedTarget-p->feedSeen;if(p->feedRequested>LH_BATCH)p->feedRequested=LH_BATCH;
 if(checkpoint_observer_apply()){
  uint64_t keep=replayFeed.readMax>TC_REPLAY_KEEP-1?replayFeed.readMax-(TC_REPLAY_KEEP-1):replayFeed.context.boundary+1;
  if(keep<replayFeed.context.boundary+1)keep=replayFeed.context.boundary+1;
  /* Keep one request available near the end of neutral preparation.
     Otherwise a full cache hides expiry until after native commit. */
  unsigned reserve=ffaCold && !replayLoaded && frame<900 && p->feedSeen ? LH_BATCH : 0;
  if(replayFeed.history.next+p->feedRequested-keep>LH_CAPACITY-reserve)return;
 }
 c=checkpoint_feed_context(&p->checkpointRx.info);
 if(!TcFeed_RequestEncode(&c,p->feedNext,p->feedRequested,request,sizeof(request))){checkpoint_feed_fail(p);return;}
 send_packet(p,TN_CHECKPOINT_FEED_REQUEST,request,sizeof(request));p->feedPending=1;p->feedClock=now;
}
