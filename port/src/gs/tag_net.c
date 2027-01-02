/* Native Tag Team rooms. Up to ten input producers, up to ten read-only observers.
 * Reliable framed messages carry inputs, never another machine's raw memory.
 * Players predict up to eight blanks; observers consume confirmed inputs only.
 * Socket queues and camera choices are never restored by game rollback. */
#include "tag_net.h"
#include "../../../include/battle/emotes.h"
#include "../net_diag.h"
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET tn_socket;
#define TN_BAD INVALID_SOCKET
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
typedef int tn_socket;
#define TN_BAD (-1)
#define closesocket close
#endif
#include "../../include/plat_game.h"
#include "../../include/tag_text.h"
#include "../../include/warrior_net_catalog.h"
#include "../../include/warrior_net_pack.h"
#include "../../include/tag_checkpoint_transfer.h"
#include "../../include/tag_checkpoint_snapshot.h"
#include "../../include/tag_checkpoint_battle_plan.h"
#include "../../include/tag_checkpoint_feed.h"
#include "../../include/tag_checkpoint_replay.h"
#include "../../include/tag_checkpoint_live_probe.h"
#include "../../include/tag_checkpoint_verify.h"
#include "../../include/tag_checkpoint_refresh.h"
#include "../../include/tag_checkpoint_capture_schedule.h"

extern void Gs_HoldFrame(void);
extern int Port_RollCan(void),Port_RollSave(void),Port_PadRead(int,unsigned char *);
extern void Port_RollBack(int),Port_UiNotice(const char *),Port_UiBanner(const char *,int);
extern int Port_TagOption(int);
extern unsigned long long Port_NetDigest(void);
extern int gPortResim;
/* The renderer reads the replay flag asynchronously. Fence only the
   transition list, never a normal picture or a whole catch-up burst. */
void TagNet_ReplayPicture(int begin) {
    extern void Gs_RenderIdle(void);
    Gs_RenderIdle();
    if(begin && getenv("BT3_TRACE_REPLAY_PICTURE"))
        fprintf(stderr,"presentation: suppressed replay-to-live list\n");
    gPortResim=begin;
}

enum { PROTOCOL=13, MAGIC=0x544e4554, PAD=18, RING=8192, MAX_PACKET=4096, QUEUE=262144,
       TN_HELLO=1, TN_CONFIG, TN_READY, TN_START, TN_LOADED, TN_GO, TN_INPUT, TN_DIGEST, TN_LEAVE, TN_REJECT, TN_EDIT, TN_FINISHED, TN_ROOM, TN_PING, TN_PEERS, TN_ROLE, TN_NOTICE, TN_PRACTICE_END,
       TN_HISTORY,TN_REPLAY_PROGRESS,TN_MEMBER,TN_PRACTICE_EDIT,TN_PRACTICE_LOADOUT,TN_BRACKET,TN_PONG,TN_ROSTER,TN_SCORES,TN_GONE,TN_WAIT,TN_AHEAD,TN_CLOCKS,TN_REPORT,
       TN_CUSTOM_SEAT,TN_CUSTOM_CATALOG,TN_CUSTOM_ACK,
       TN_CUSTOM_GET,TN_CUSTOM_BEGIN,TN_CUSTOM_CHUNK,TN_CUSTOM_END,
       TN_CUSTOM_OFFER,TN_CUSTOM_ACCEPT,TN_CUSTOM_RESULT,TN_CUSTOM_PICK,TN_CUSTOM_SYNC,
       TN_CUSTOM_RECIPE_BEGIN,TN_CUSTOM_RECIPE_CHUNK,TN_CUSTOM_RECIPE_END,TN_CUSTOM_RECIPE_RESULT,
       TN_CHECKPOINT_REQUEST,TN_CHECKPOINT_BEGIN,TN_CHECKPOINT_CHUNK,TN_CHECKPOINT_END,TN_CHECKPOINT_ACK,
       TN_CHECKPOINT_FEED_REQUEST,TN_CHECKPOINT_FEED_DATA,TN_CHECKPOINT_FEED_STATUS,TN_CHECKPOINT_BOOT,TN_CHECKPOINT_VERIFY,TN_CHECKPOINT_REFRESH,TN_SEAT_OFFER,TN_SEAT_PAD,TN_FFA_CHECK,TN_FFA_ACK,TN_FFA_RECIPE,TN_FFA_NEED,TN_FFA_FULL,TN_FFA_DONE,TN_FFA_SWAP,TN_FFA_ROSTER,TN_FFA_BOARD,TN_FFA_RESTART,TN_FFA_TEAM,
       PEERS=TN_PLAYERS+TN_SPECTATORS-1, DELAY=2, DELAY_MAX=5, ROLLBACK=8, WINDOW_MAX=12,
       /* Pings go out every second. The host hands a loaded lobby member that is silent for SILENT_MS to the
          CPU; a guest gives the host itself HOST_SILENT_MS. LOAD_MS and RESULT_MS bound the other two waits. */
       SILENT_MS=5000, HOST_SILENT_MS=10000, LOAD_MS=45000, RESULT_MS=15000,
       GONE_LEFT=0, GONE_KICKED, GONE_SILENT, GONE_LOADING, GONE_SLOW, GONE_ERROR, GONE_CAUSES, GONE_DESYNC=64 };
typedef struct CheckpointGeneration {TcTransferInfo info;unsigned refs;unsigned char *snapshot,*inputs;} CheckpointGeneration;
typedef struct Peer {
    tn_socket fd;
    int role,hello,loaded,connecting,finished,bootstrap;
    Uint64 admissionOrder;
    int watchOnly; /* 1 waiting for verification, 2 following without a controller */
    unsigned preloading,queuedBytes,queuedRequest;
    unsigned char queuedOffer[MAX_PACKET];
    unsigned char rx[MAX_PACKET+8],tx[QUEUE];
    unsigned rn,tn,off;
    Uint64 last;
    uint64_t hash[RING];
    unsigned hashStamp[RING];
    unsigned replayCursor,replayAck;
    int catching,ping,gone;
    unsigned pingToken;Uint64 pingSent,joined;
    unsigned customGeneration,customCatalogSent;
    WntReceive customRx;
    WntSend customTx;
    WntReceive recipeRx;
    unsigned recipeWait;int recipeSending;Uint64 recipeDeadline;
    unsigned customRequest,customFighter,customBase,customRevision;
    Uint64 customRequestDeadline;
    TlLoadout customSelection;
    int customCpu;
    TcTransferRx checkpointRx;CheckpointGeneration *checkpointTx;TcTransferInfo checkpointTxInfo;int checkpointTxBound,checkpointPinChecked;
    unsigned char *checkpointSnapshot,*checkpointInputs;
    unsigned checkpointStep,checkpointOffset,checkpointKind,checkpointEpoch;
    int checkpointRequest,checkpointDone;Uint64 checkpointClock,checkpointStarted;
    uint64_t feedNext,feedStart,feedHead,feedOldest,feedFirstHead,feedCatchLast;
    unsigned feedRequested,feedSeen,feedTarget,feedCaught,feedWaits,feedDelayFrame;
    int feedStarted,feedPending,feedDone;Uint64 feedClock,feedDeadline;
} Peer;
static Peer peers[PEERS];
static Peer *preview_viewer(int minimum){
    for(int i=0;i<PEERS;i++)if(peers[i].hello && !peers[i].gone && peers[i].watchOnly>=minimum)return &peers[i];
    return NULL;
}
static int viewing_ffa(void){return getenv("BT3_FFA_WATCH_ONLY") && getenv("BT3_PERSISTENT_FFA");}
static WncCatalog customCatalog;
static int customLocalRoom[PORT_WARRIOR_PLAYABLE_MAX];
static unsigned customSerial=1,customSelfGeneration=1,customAckSent;
static int customCatalogReceived;
static void custom_reset(void),custom_tick(void),custom_drop(Peer *p);
static void checkpoint_wire_drop(Peer *),checkpoint_wire_reset(void),checkpoint_wire_tick(Peer *);
static int custom_local_ready(void),custom_peer_ready(const Peer *p);
static int custom_packet(Peer *p,int type,const unsigned char *data,unsigned n);
static void custom_cleanup(void);
static int customWorldLive,customCleanupPending;
static tn_socket listener=TN_BAD;
static SDL_SpinLock uiLock;
static TagNetStatus status;
static TagNetConfig config,pendingConfig;
static int role=-1,host,phase,ready[TN_PLAYERS],pendingStart,pendingRole,pendingPort,pendingEdit,pendingReady=-1,pendingLeave,pendingSwitch=-1,pendingFighter=-1;
static int pendingCustom=-1,pendingCustomFighter,pendingCustomCpu;
static unsigned pendingCustomRevision;
static TlLoadout pendingCustomSelection;
typedef struct CustomPick {int set,owner,local,cpu;TlLoadout selection;char name[192];} CustomPick;
static CustomPick customPicks[TN_FIGHTERS];
static int customSync,customGrant=-1;
static void custom_pick_config(const TagNetConfig *next);
static void custom_pick_snapshot(Peer *p);

static char pendingAddress[128];
static int watchActor,freeCam,resim,loaded,go,roomInitialized,returned;
static unsigned baseBlank,frame,live,checked,have[TN_PLAYERS],usedStamp[RING],inputStamp[TN_PLAYERS][RING],sentDigest;
static int begun;
static unsigned nextSend;
static unsigned char inputs[TN_PLAYERS][RING][PAD],used[TN_PLAYERS][RING][PAD];
static uint64_t digest[RING];
static unsigned digestStamp[RING];
#if defined(_WIN64) || (defined(__linux__) && defined(__x86_64__))
#define TN_PLATFORM 1 /* Tested x86-64 soft-float simulation family, PE or ELF. */
#else
#define TN_PLATFORM 3
#endif
static uint64_t identity,dataIdentity;
static unsigned roundId;
static int roomSpectators,roomMask,lastPeerState=-1;
static Uint64 lastPing;
static char message[192];
static int partyEnabled=-1,pendingMode=-1,chosenMode=-1,pendingPractice;
static int hostMenu,chosenPreset,pendingPreset;
static int pendingTeams=2,chosenTeams=2,battleTeams,battleTeam=-1;
static Uint64 coordinatorClock,coordinatorLoadStart,lastRoster;
#include "tag_practice_clock.h"
static unsigned coordinatorLogged;
static int rosterMask,rosterPing[TN_PLAYERS];
static void finish_room(void);
static void coordinator(void);
static void send_packet(Peer *,int,const void *,unsigned);
static unsigned practiceEnd;
static TlRoom partyRoom;
static int practiceMenu,practiceChoice;
/* Local only. Confirm and dash share Cross/A. Ignore just that held
   button until a fresh sample shows release, even on a long press. */
static int ffaConfirmHeld;
static void ffa_filter_confirm(unsigned char *pad){
    if(!ffaConfirmHeld)return;
    if(pad[1]&0x40)ffaConfirmHeld=0;
    else pad[1]|=0x40;
}
static int menuTeam,menuBotTeam,menuLimit;
static int menuFighter=-1,menuMap,menuBot,menuMaps,menuBots;
static unsigned char menuStages[99],menuRoster[20],menuLevels[10];
static void read_admin(const char *path){
    char file[1024];
    menuMap=menuBot=menuMaps=menuBots=0;menuFighter=-1;
    if(!path || snprintf(file,sizeof file,"%s.list",path)>=(int)sizeof file)return;
    FILE *f=fopen(file,"rb");if(!f)return;
    int n=fgetc(f);
    if(n>0 && n<=99 && fread(menuStages,1,n,f)==(size_t)n){
        menuMaps=n;n=fgetc(f);
        if(n>0 && n<=10 && fread(menuRoster,2,n,f)==(size_t)n &&
           fread(menuLevels,1,n,f)==(size_t)n){
            menuBots=n;menuBot=n-1;
            for(int i=0;i<n;i++)if(menuLevels[i]>=6 || menuRoster[2*i]>=10)menuBots=0;
        }
    }
    fclose(f);
}
int TagNet_AdminPick(int row){
    if(row==11)return menuTeam;
    if(row==12)return menuBotTeam;
    if(row==10)return menuBots?menuRoster[2*menuBot]:-1;
    if(row==2)return menuFighter;
    if(row==6 && menuMaps)return menuStages[menuMap];
    if((row==3 || row==7) && menuBots)return menuRoster[2*menuBot];
    if(row==8 && menuBots)return menuRoster[2*menuBot+1];
    if(row==9 && menuBots)return menuLevels[menuBot];
    return -1;
}
static unsigned practiceButtons;
typedef struct PracticeInput {unsigned char pads[TN_PLAYERS][PAD];} PracticeInput;
typedef TagPracticeEvent PracticeEvent;
static PracticeInput *practiceHistory;
static unsigned historyCount,historyCapacity,inputStart[TN_PLAYERS],inputEnd[TN_PLAYERS];
static unsigned disconnectedMask;
static PracticeEvent *practiceEvents;
static unsigned eventCount,eventCapacity;
static int lateJoining,checkpointObserver;
static unsigned replayTarget,replayReported,localJoinAt,localGeneration;
static int pendingPracticeEdit,pendingLoadout;
static int pendingKick=-1;
static TlTournament tournament;
static int pendingSkip,battleWinner=-1;
static TlLoadout editedLoadout;
static void failed(const char *s);
static void pump(void),checkpoint_live_source_mark(void),checkpoint_observer_probes(void),checkpoint_observer_abort(void);
static unsigned player_mask(void);
static int practice_state(TlRoom *out,unsigned at);
static const unsigned char idle[PAD]={255,255,128,128,128,128};
/* Opt-in checkpoint experiments: legacy file replay and quarantined TCP replay. */
#include "../../include/tag_checkpoint_input_tail.h"
static unsigned input_mask(void),confirmed(void);
static int checkpoint_observer_apply(void);
int TagNet_DualSeat(void);
static int adaptive_seat_test(void){
 return getenv("BT3_CHECKPOINT_ADAPTIVE_TEST") && TagNet_DualSeat();
}
static TcFeedContext checkpoint_feed_context(const TcTransferInfo *);
static LhHistory checkpointHistory;
static TcTailContext checkpointTail,replayTail;
/* A clock/history origin, not a snapshot: snapshot hash remains zero until
   a real whole packet has been captured, confirmed and published. */
static TcTailContext checkpointDirectContext;static unsigned checkpointDirectTick,checkpointDirectAttempt;
static int checkpoint_direct_enabled(void){return getenv("BT3_CHECKPOINT_DIRECT_PRODUCER_TEST") && getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") && !getenv("BT3_CHECKPOINT_OBSERVER");}
static const TcTailContext *checkpoint_origin(void){return checkpoint_direct_enabled()?&checkpointDirectContext:&checkpointTail;}
static unsigned checkpoint_origin_tick(void){return checkpoint_direct_enabled()?checkpointDirectTick:30;}

static char checkpointCandidate[4096],checkpointPublished[4096];
static unsigned checkpointTailCount,replayCount,replayBase,replayFinishFrame=~0u,replayMax,replayDifferent;
static int checkpointPending,checkpointPublishedOk,checkpointTailSaved,checkpointTailError,checkpointAdvanced,replayLoaded,replayError;
static unsigned char replayPacket[TC_TAIL_MAX];static size_t replayBytes;
static TcReplay replayFeed;static FILE *replayFeedFile;static unsigned replayFeedReads;
static char replayFeedPath[4096];static long replayFeedOffset;static unsigned replayFeedWaits;
#include "../../include/tag_checkpoint_undo.h"
static FILE *bindingPriorFile;
static int checkpointMidHolding,checkpointMidDone,checkpointRecoveryRearmed;static unsigned checkpointMidUsed;static Uint64 checkpointCatchupStarted;
static int checkpoint_mid_receive(void);
static Uint64 checkpointObserverHeadAt;
static uint64_t checkpointBindingWitness;static int checkpointBindingWitnessReady;
static uint64_t checkpoint_mid_history_hash(void){uint64_t h=UINT64_C(14695981039346656037);const unsigned char *p;size_t i,n;
#define HASH_OLD(v) p=(const unsigned char *)&(v);n=sizeof(v);for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}
 HASH_OLD(replayTail);HASH_OLD(replayFeed);HASH_OLD(replayBase);HASH_OLD(replayLoaded);HASH_OLD(replayPacket);
#undef HASH_OLD
 return h;
}
static uint64_t checkpoint_binding_hash(void){uint64_t h=UINT64_C(14695981039346656037);const unsigned char *p;size_t i,n;
#define HASH_BIND(v) p=(const unsigned char *)&(v);n=sizeof(v);for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}
 HASH_BIND(replayTail);HASH_BIND(replayCount);HASH_BIND(replayBase);HASH_BIND(replayFinishFrame);HASH_BIND(replayMax);HASH_BIND(replayDifferent);HASH_BIND(replayLoaded);HASH_BIND(replayError);HASH_BIND(replayPacket);HASH_BIND(replayBytes);HASH_BIND(replayFeed);HASH_BIND(replayFeedFile);HASH_BIND(replayFeedReads);HASH_BIND(replayFeedPath);HASH_BIND(replayFeedOffset);HASH_BIND(replayFeedWaits);HASH_BIND(checkpointObserverHeadAt);
#undef HASH_BIND
 p=(const unsigned char *)&peers[0].feedNext;n=(size_t)((const unsigned char *)(&peers[0]+1)-p);for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;
}
int TagNet_CheckpointBindingUndoCheck(void){int ok;if(!checkpointMidHolding || !checkpointBindingWitnessReady)return 1;ok=checkpoint_binding_hash()==checkpointBindingWitness;checkpointBindingWitnessReady=0;fprintf(stderr,"checkpoint mid binding undo: %s; previous input/cache/feed metadata restored byte for byte\n",ok?"PASS":"FAIL");return ok;}

int TagNet_CheckpointBindingRemember(void){
 if(!TcUndo_Active())return 1;
 if(checkpointMidHolding){checkpointBindingWitness=checkpoint_binding_hash();checkpointBindingWitnessReady=1;}
 bindingPriorFile=replayFeedFile;
#define KEEP_BIND(v) if(!TcUndo_Remember(&(v),sizeof(v)))return 0
 KEEP_BIND(checkpointObserverHeadAt);
 KEEP_BIND(replayTail);KEEP_BIND(replayCount);KEEP_BIND(replayBase);KEEP_BIND(replayFinishFrame);
 KEEP_BIND(replayMax);KEEP_BIND(replayDifferent);KEEP_BIND(replayLoaded);KEEP_BIND(replayError);
 KEEP_BIND(replayPacket);KEEP_BIND(replayBytes);KEEP_BIND(replayFeed);KEEP_BIND(replayFeedFile);
 KEEP_BIND(peers[0].feedStarted);KEEP_BIND(peers[0].feedPending);KEEP_BIND(peers[0].feedDone);KEEP_BIND(peers[0].feedSeen);
 KEEP_BIND(peers[0].feedNext);KEEP_BIND(peers[0].feedStart);KEEP_BIND(peers[0].feedTarget);KEEP_BIND(peers[0].feedFirstHead);KEEP_BIND(peers[0].feedCaught);KEEP_BIND(peers[0].feedCatchLast);
 KEEP_BIND(peers[0].feedDelayFrame);KEEP_BIND(peers[0].feedClock);KEEP_BIND(peers[0].feedDeadline);
 KEEP_BIND(replayFeedReads);KEEP_BIND(replayFeedPath);KEEP_BIND(replayFeedOffset);KEEP_BIND(replayFeedWaits);
#undef KEEP_BIND
 return 1;
}
void TagNet_CheckpointBindingAbort(void){
 if(TcUndo_Active() && replayFeedFile && replayFeedFile!=bindingPriorFile)fclose(replayFeedFile);
}
static char freshCandidate[4096],freshPublished[4096];static unsigned freshFrame,freshTick,freshEpoch,freshMask;static uint64_t freshHash,freshBuild,freshData;static int freshPending,freshSaved,freshTailState;static int checkpointFreshWireAttempt;
void TagNet_CheckpointFreshInvalidate(void){if(freshPending && freshEpoch==roundId && freshFrame==frame){freshPending=0;remove(freshCandidate);}}
static unsigned wholeRecaptureFrame;extern void Port_CheckpointWholeRetry(void);
static void checkpoint_fresh_rollback(unsigned from){if(freshPending && freshEpoch==roundId && from<=freshFrame){if(getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST")){wholeRecaptureFrame=freshFrame;Port_CheckpointWholeRetry();}freshPending=0;remove(freshCandidate);fprintf(stderr,"checkpoint fresh: INVALIDATED rollback_from=%u candidate_frame=%u\n",from,freshFrame);}}
int TagNet_CheckpointFreshCandidate(const char *candidate,const char *published,unsigned long long hash,unsigned tick){
 if(phase!=4 || freshPending || !candidate || !published || !roundId || !identity || !dataIdentity || !input_mask() || !hash || tick<31 || strlen(candidate)>=sizeof(freshCandidate) || strlen(published)>=sizeof(freshPublished))return 0;
 if(freshSaved){
  if(freshEpoch==roundId && freshFrame==frame && freshHash==hash){remove(candidate);return 1;}
  if((!getenv("BT3_CHECKPOINT_FRESH_INTERVAL") && !getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST")) || freshPending || !freshTailState || freshEpoch!=roundId || frame<=freshFrame)return 0;
  freshSaved=0;freshTailState=0;checkpointFreshWireAttempt=0;
 }
 strcpy(freshCandidate,candidate);strcpy(freshPublished,published);freshFrame=frame;freshTick=tick;freshEpoch=roundId;freshMask=input_mask();freshHash=hash;freshBuild=identity;freshData=dataIdentity;freshPending=1;return 1;
}
/* Opt-in whole-packet candidate shares the existing confirmation and epoch
   invalidation rules. Its input history remains the original continuing ring. */
int TagNet_CheckpointProducerBegin(unsigned tick){
 if(!checkpoint_direct_enabled() || phase!=4 || !roundId || !identity || !dataIdentity || !input_mask() || tick!=1 || frame>UINT32_MAX-4096)return 0;
 if(checkpointDirectContext.epoch==roundId)return checkpointDirectContext.boundary==frame && checkpointDirectTick==tick;
 checkpointDirectContext=(TcTailContext){identity,dataIdentity,roundId,frame,0,input_mask()};checkpointDirectTick=tick;checkpointDirectAttempt=0;checkpointTailError=0;
 if(!Lh_Init(&checkpointHistory,roundId,(uint64_t)frame+1))return 0;
 fprintf(stderr,"checkpoint direct producer: START epoch=%u boundary=%u tick=%u archive=0 history_wait=0; confirmed inputs from live battle\n",roundId,frame,tick);return 1;
}
int TagNet_CheckpointWholeCaptureReady(void){const TcTailContext *c=checkpoint_origin();unsigned tick=checkpoint_origin_tick();return getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && phase==4 && (checkpoint_direct_enabled()?c->epoch!=0:checkpointPending) && c->epoch==roundId && frame>c->boundary && !((frame-c->boundary)%2) && tick+(frame-c->boundary)/2>=31 && (getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?frame<=UINT32_MAX-4096:tick+(frame-c->boundary)/2<=(getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")?1200:900));}
int TagNet_CheckpointWholeCandidate(const char *candidate,const char *published,unsigned long long hash){
 unsigned tick;const TcTailContext *c=checkpoint_origin();
 if(!TagNet_CheckpointWholeCaptureReady())return 0;
 tick=checkpoint_origin_tick()+(unsigned)(frame-c->boundary)/2;if(tick>(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?UINT32_MAX-4096:getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")?1200:900))return 0;
 return TagNet_CheckpointFreshCandidate(candidate,published,hash,tick);
}
static unsigned checkpointWholeOriginFrame,checkpointWholeOriginTick;static uint64_t checkpointRefreshSerial,checkpointRefreshBoundary;
static int checkpointWarmDelay;
static unsigned checkpointRefreshAttempts;static int checkpointRefreshReply;
static unsigned char checkpointRefreshRequest[TC_VERIFY_BYTES];static TcFeedContext checkpointRefreshContext;
unsigned TagNet_CheckpointWholeBoundary(void);
unsigned TagNet_CheckpointWholeSourceTick(void){
 if(getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST"))return peers[0].checkpointDone==1?peers[0].checkpointRx.info.sourceTick:0;
 unsigned boundary=TagNet_CheckpointWholeBoundary();const char *value=getenv("BT3_CHECKPOINT_WHOLE_SOURCE_TICK");unsigned tick=value?(unsigned)strtoul(value,NULL,10):0;
 if(!getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST"))return tick;
 unsigned max=getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?UINT32_MAX-4096:getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")?1200:900;
 if(!tick || tick>max || !checkpointWholeOriginFrame || boundary<checkpointWholeOriginFrame || (boundary-checkpointWholeOriginFrame)%2 || (boundary-checkpointWholeOriginFrame)/2>max-tick)return 0;
 return tick+(boundary-checkpointWholeOriginFrame)/2;
}
unsigned TagNet_CheckpointWholeBoundary(void){
 Peer *p=&peers[0];
 if(!getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") || !checkpoint_observer_apply() || p->checkpointDone!=1 || p->checkpointRx.info.epoch!=roundId || p->checkpointRx.info.boundary>UINT32_MAX-4096 || !p->checkpointSnapshot || memcmp(p->checkpointSnapshot,"TCBP0001",8))return 0;
 return (unsigned)p->checkpointRx.info.boundary;
}
static int checkpoint_replace(const char *from,const char *to){
#ifdef _WIN32
 return MoveFileExA(from,to,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)?0:-1;
#else
 return rename(from,to);
#endif
}
static void checkpoint_fresh_confirmed(void){char meta[4096];FILE *f;
 if(freshPending && (phase!=4 || freshEpoch!=roundId || freshMask!=input_mask() || freshBuild!=identity || freshData!=dataIdentity)){freshPending=0;remove(freshCandidate);fprintf(stderr,"checkpoint fresh: REJECT changed capture context\n");}
 if(!freshPending || resim || checked<=freshFrame || confirmed()<=freshFrame)return;
 if(checkpoint_replace(freshCandidate,freshPublished) || snprintf(meta,sizeof(meta),"%s.meta",freshPublished)>=(int)sizeof(meta) || !(f=fopen(meta,"wb"))){freshPending=0;fprintf(stderr,"checkpoint fresh: REJECT confirmation/file state\n");return;}
 fprintf(f,"frame=%u tick=%u epoch=%u hash=%016llx build=%016llx data=%016llx mask=%u\n",freshFrame,freshTick,freshEpoch,(unsigned long long)freshHash,(unsigned long long)freshBuild,(unsigned long long)freshData,freshMask);
 if(fclose(f)){freshPending=0;return;}freshPending=0;freshSaved=1;
 fprintf(stderr,"checkpoint fresh: FILE CONFIRMED tick=%u frame=%u checked=%u confirmed=%u; NOT activated on wire, history unchanged\n",freshTick,freshFrame,checked,confirmed());
}
static TcFeedContext bootstrapContext;
static int checkpointFollowReported;
/* Host-only sampling state; not native game snapshot data or authoritative capture. */
static int checkpoint_periodic_ready(unsigned);
static int checkpoint_file_pending(void);
static int checkpoint_reserve_bind(void);
static TcCaptureSchedule captureSchedule;static unsigned periodicAttemptFrame;static void checkpoint_periodic_refused(unsigned);
static int checkpointProofStatus;
int TagNet_PreparingReplacement(void);
static int fast_receiver_test(void);
static unsigned frameAuditLast=~0u,frameAuditSamples,frameAuditEpoch,frameAuditActive;
/* While a receiver is waiting, inspect each eligible native update
   for a short gap between shots. Don't construct a packet just to reject
   a known unsupported task. Retain the normal cadence for idle servers. */
int Port_CheckpointJoinWindow(void){
 if(!host || phase!=4 || resim || !freshSaved || freshPending || wholeRecaptureFrame ||
    frame<=freshFrame || frame-freshFrame<256 || !getenv("BT3_PERSISTENT_FFA") ||
    !getenv("BT3_LOCAL_RELAY_DEMO") || !checkpoint_direct_enabled())return 0;
 for(int i=0;i<PEERS;i++){
  Peer *p=&peers[i];
  if(p->bootstrap && p->fd!=TN_BAD && !p->gone && !p->checkpointTxBound &&
     !p->checkpointDone && !p->admissionOrder)return 1;
 }
 return 0;
}
int Port_CheckpointFrameAuditBegin(unsigned active){
 unsigned appeared;int retry=getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && wholeRecaptureFrame && frame==wholeRecaptureFrame;
 if(!getenv("BT3_CHECKPOINT_FRAME_AUDIT") || phase!=4 || (resim && !retry))return 0;
 if(frameAuditEpoch!=roundId){frameAuditEpoch=roundId;frameAuditSamples=0;frameAuditLast=~0u;frameAuditActive=0;}
 if(checkpoint_direct_enabled() && host && !freshSaved){
  if(!freshPending && TagNet_CheckpointWholeCaptureReady() && (!checkpointDirectAttempt || frame-checkpointDirectAttempt>=30)){
   Port_CheckpointWholeRetry();checkpointDirectAttempt=frame;frameAuditLast=frame;frameAuditSamples++;frameAuditActive=!!active;
   fprintf(stderr,"checkpoint direct producer: ATTEMPT frame=%u tick=%u; no initial archive\n",frame,checkpoint_origin_tick()+(unsigned)(frame-checkpointDirectContext.boundary)/2);return 1;
  }return 0;
 }
 if(getenv("BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST") && host && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && freshSaved && !retry){
  unsigned interval=512,limit=2;const char *v=getenv("BT3_CHECKPOINT_PERIODIC_INTERVAL");if(v)interval=(unsigned)strtoul(v,NULL,10);
  v=getenv("BT3_CHECKPOINT_PERIODIC_LIMIT");if(v)limit=(unsigned)strtoul(v,NULL,10);
  /* Repeat-seat regression: align with the attack release even after a
     rejected capture shifts the schedule. Never bypass capture eligibility. */
  unsigned probeTick=getenv("BT3_CHECKPOINT_RELEASE_BOUNDARY_TEST")?1846:
                     getenv("BT3_CHECKPOINT_TRACE_FRAME")?1741:0;
  if(probeTick && getenv("BT3_CHECKPOINT_REPEAT_SEAT_TEST") &&
     checkpoint_origin() && checkpoint_origin_tick()<probeTick){
   uint64_t target=checkpoint_origin()->boundary+2ull*(probeTick-checkpoint_origin_tick());
   /* A retry inside the minimum spacing would consume the target slot.
      Keep serving the prior confirmed checkpoint until the requested tick. */
   if(frame<target && target-frame<256)return 0;
   if(target>=freshFrame+256 && target<freshFrame+interval)interval=(unsigned)(target-freshFrame);
  }
  if(frame>=freshFrame && frame-freshFrame<536 && checkpoint_reserve_bind())return 0;
  /* A full resend requires a post-distribution snapshot. Avoid spending
     the next capture on an unusable boundary. Cap the delay relative to
     the last capture, even for a stalled or repeatedly replaced sender. */
  /* With a 16-row tail, reserve 64 of the 600 history frames for
     confirmation and a retry. Let full transfers finish before spending
     the next eligible capture, including at the minimum interval. */
  if(frame>=freshFrame && frame-freshFrame>=interval &&
     getenv("BT3_CHECKPOINT_RECENT_TEST") && checkpoint_file_pending()){
   int compact=TagNet_DualSeat() && getenv("BT3_CHECKPOINT_SHORT_TAIL_TEST");
   if(compact && (interval==256 || interval==300)){
    if(frame-freshFrame<536)return 0;
   }else if(interval==300 && frame-freshFrame<interval+160)return 0;
  }
  if(interval>=256 && interval<=1200 && limit>=1 && limit<=8 && TagNet_CheckpointWholeCaptureReady() &&
   TcCaptureSchedule_Due(&captureSchedule,roundId,frame,freshFrame,interval,Port_CheckpointJoinWindow()?2:30,checkpoint_periodic_ready(limit),resim)){
   Port_CheckpointWholeRetry();periodicAttemptFrame=frame;frameAuditLast=frame;frameAuditSamples++;frameAuditActive=!!active;
   fprintf(stderr,"checkpoint periodic: ATTEMPT frame=%u tick=%u previous=%u interval=%u; checked eligibility required, prior wire generation retained\n",frame,checkpoint_origin_tick()+(frame-(unsigned)checkpoint_origin()->boundary)/2,freshFrame,interval);return 1;
  }
  return 0;
 }else if(!getenv("BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST") && getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST") && host && freshSaved && (freshTick<300 || (getenv("BT3_CHECKPOINT_MID_REFRESH_TEST") && freshTick<600)) && checkpointFreshWireAttempt && checkpointTail.epoch==roundId && frame==checkpointTail.boundary+(freshTick<300?540:1140)){
  Port_CheckpointWholeRetry();frameAuditLast=frame;frameAuditSamples++;frameAuditActive=!!active;fprintf(stderr,"checkpoint whole refresh: CAPTURE frame=%u tick=%u; source continues\n",frame,freshTick<300?300:600);return 1;
 }
 if(retry){wholeRecaptureFrame=0;frameAuditLast=frame;frameAuditSamples++;frameAuditActive=!!active;fprintf(stderr,"checkpoint whole capture: RETRY frame=%u resim=%d; corrected inputs, confirmation still required\n",frame,resim);return 1;}
 /* Once bound, a lean replacement consumes confirmed history. It never
    publishes a checkpoint. Skip only speculative outbound preflights while
    behind. Incoming restore, canonical samples and admission proof are separate. */
 if(!host && replayLoaded && !replayError && !checkpointProofStatus &&
    getenv("BT3_CHECKPOINT_LEAN_RECEIVER_TEST") && fast_receiver_test() &&
    checkpoint_observer_apply() && peers[0].feedHead>replayFeed.readMax+60)return 0;
 /* FreshEnd has already run. Neutral warmup is never published. */
 if(!host && getenv("BT3_CHECKPOINT_LEAN_RECEIVER_TEST") && TagNet_PreparingReplacement())return 0;
 appeared=active && !frameAuditActive;frameAuditActive=!!active;
 if(frameAuditSamples>=64 || (frameAuditSamples && (frame<=frameAuditLast || (!appeared && frame-frameAuditLast<60))))return 0;
 frameAuditLast=frame;frameAuditSamples++;return 1;
}
unsigned Port_CheckpointEffectFrame(void){return frame;}
void Port_CheckpointFrameAuditEnd(unsigned mask,unsigned actors,unsigned shots,unsigned rng){
 if(getenv("BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST") && periodicAttemptFrame==frame && mask!=127)checkpoint_periodic_refused(rng && (!freshPending || mask==63));
 fprintf(stderr,"checkpoint update-end audit: %s frame=%u readable_mask=%u actors=%u shots=%u rng_unchanged=%u coverage_complete=0; local inspection only, no snapshot/publication\n",!rng?"FAIL":mask==127?"PASS":"UNSUPPORTED",frame,mask,actors,shots,rng);
}
typedef struct InventoryRow {unsigned layer,depth,cls,parent,child,bits,count;} InventoryRow;
static InventoryRow inventoryRows[512];static unsigned inventoryCount,inventoryFrame,inventoryLast=~0u,inventorySamples,inventoryEpoch;static int inventoryOverflow;
int Port_CheckpointInventoryBegin(void){
 if(!getenv("BT3_CHECKPOINT_TASK_INVENTORY") || phase!=4 || resim)return 0;
 if(inventoryEpoch!=roundId){inventoryEpoch=roundId;inventorySamples=0;inventoryLast=~0u;}
 if(inventorySamples>=64 || (inventorySamples && (frame<=inventoryLast || frame-inventoryLast<60)))return 0;
 inventoryLast=inventoryFrame=frame;inventorySamples++;inventoryCount=0;inventoryOverflow=0;return 1;
}
void Port_CheckpointInventoryRow(unsigned layer,unsigned depth,unsigned cls,unsigned parent,unsigned child,unsigned bits){
 unsigned i;for(i=0;i<inventoryCount;i++){InventoryRow *r=inventoryRows+i;if(r->layer==layer && r->depth==depth && r->cls==cls && r->parent==parent && r->child==child && r->bits==bits){r->count++;return;}}
 if(inventoryCount>=512){inventoryOverflow=1;return;}
 inventoryRows[inventoryCount++]=(InventoryRow){layer,depth,cls,parent,child,bits,1};
}
void Port_CheckpointInventoryEnd(unsigned ok,unsigned lists,unsigned tasks,unsigned rng,unsigned blocked){
 unsigned i;fprintf(stderr,"checkpoint task inventory: %s frame=%u lists=%u tasks=%u groups=%u rng_unchanged=%u unsupported_live=%u coverage_complete=0; local read-only diagnostics\n",ok && rng && !inventoryOverflow?"PASS":"REJECT",inventoryFrame,lists,tasks,inventoryCount,rng,blocked);
 for(i=0;i<inventoryCount;i++){InventoryRow *r=inventoryRows+i;fprintf(stderr,"checkpoint task class: frame=%u layer=%u depth=%u class=%08x parent=%08x child=%u bits=%u count=%u\n",inventoryFrame,r->layer,r->depth,r->cls,r->parent,r->child,r->bits,r->count);}
}
void Port_CheckpointGlobalTaskBlocked(unsigned cls,unsigned count){fprintf(stderr,"checkpoint global eligibility: REJECT class=%08x known_unsupported_tasks=%u; previous generation retained, global coverage incomplete\n",cls,count);}
/* Diagnostic continuation fingerprints are bounded and labelled by the native
   post-update frame. Confirmation is checked only when servicing a request. */
static struct {unsigned epoch,frame;uint64_t hash;} checkpointProof[RING];
static unsigned checkpointProofLocalFrame,checkpointProofLocalEpoch;static uint64_t checkpointProofLocalHash;
static unsigned char checkpointProofRequest[64];
void TagNet_CheckpointProofRecord(unsigned long long hash){
 if(!getenv("BT3_CHECKPOINT_AUTO_VERIFY") || phase!=4)return;
 checkpointProof[frame%RING].epoch=roundId;checkpointProof[frame%RING].frame=frame;checkpointProof[frame%RING].hash=hash;
 checkpointProofLocalFrame=frame;checkpointProofLocalEpoch=roundId;checkpointProofLocalHash=hash;
}
static int checkpoint_proof_wait(uint64_t source,unsigned sample){
 unsigned char *q=checkpointProofRequest;TcFeedContext c=checkpoint_feed_context(&peers[0].checkpointRx.info);Uint64 start,at=0;
 if(!getenv("BT3_CHECKPOINT_AUTO_VERIFY") || checkpointProofLocalEpoch!=roundId || checkpointProofLocalFrame!=sample || !checkpointProofLocalHash || !TcVerify_Encode(&c,source,checkpointProofLocalHash,TC_VERIFY_REQUEST,q,64))return 0;
 if(getenv("BT3_CHECKPOINT_VERIFY_BAD_HASH_TEST"))q[48]^=1;
 checkpointProofStatus=0;start=SDL_GetTicks();
 while(phase==4 && SDL_GetTicks()-start<5000){
  Uint64 now=SDL_GetTicks();if(!at || now-at>=100){send_packet(&peers[0],TN_CHECKPOINT_VERIFY,q,64);at=now;}
  pump();if(checkpointProofStatus==1){fprintf(stderr,"checkpoint observer: AUTO VERIFIED source_frame=%llu serial=%llu; confirmed canonical and effect fingerprint, no file release or player seat\n",(unsigned long long)source,(unsigned long long)c.serial);return 1;}if(checkpointProofStatus<0)return 0;
  Gs_HoldFrame();SDL_Delay(2);
 }
 fprintf(stderr,"checkpoint observer: AUTO VERIFY REJECT timeout/context/mismatch; spectator not activated\n");return 0;
}
static int checkpoint_observer_apply(void){return checkpointObserver && getenv("BT3_CHECKPOINT_OBSERVER_APPLY") && getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY");}
static int checkpoint_observer_follow(void){return checkpoint_observer_apply() && getenv("BT3_CHECKPOINT_OBSERVER_FOLLOW");}
int TagNet_CheckpointReceived(const unsigned char **data,size_t *bytes){Peer *p=&peers[0];
 if(!checkpoint_observer_apply() || p->checkpointDone!=1 || !p->checkpointSnapshot || !data || !bytes || p->checkpointRx.info.epoch!=roundId)return 0;
 *data=p->checkpointSnapshot;*bytes=p->checkpointRx.info.snapshotBytes;return 1;
}
static int checkpoint_observer_prime(Peer *p){const TcTransferInfo *i=&p->checkpointRx.info;
 TcFeedContext c={i->build,i->data,i->epoch,i->serial,i->boundary,i->snapshotHash,i->mask};
 if(i->epoch!=roundId || i->mask!=input_mask() || i->tailBytes>sizeof(replayPacket) || !TcReplay_Init(&replayFeed,&c,p->checkpointInputs,i->tailBytes))return 0;
 memcpy(replayPacket,p->checkpointInputs,i->tailBytes);replayBytes=i->tailBytes;bootstrapContext=c;checkpointObserverHeadAt=0;return 1;
}
extern unsigned Port_CheckpointSourceTick(void);
int TagNet_CheckpointMidWanted(unsigned tick){
 Peer *p=&peers[0];int repeated=getenv("BT3_CHECKPOINT_REPEAT_RECOVERY_TEST")!=NULL,stream=getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")!=NULL;unsigned paceUntil=stream?3:2;
 if(!getenv("BT3_CHECKPOINT_MID_REAPPLY_TEST") || !checkpoint_observer_apply() || !replayLoaded || (checkpointMidUsed==UINT32_MAX || (!stream && checkpointMidUsed>=(repeated?2u:1u))))return 0;
 /* Wire-clock composition fixture: observe the fresh entry before deliberate
    consumer-only pacing. Never pause the producer or fabricate pressure. */
 if(stream && getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") && !checkpointMidUsed && !resim && phase==4){
  if(tick<Port_CheckpointSourceTick()+64)return 0;
  if(tick==Port_CheckpointSourceTick()+64)fprintf(stderr,"checkpoint recovery entry: OBSERVED source_tick=%u tick=%u read=%llu boundary=%llu; initial world advanced before consumer-only pacing\n",Port_CheckpointSourceTick(),tick,(unsigned long long)replayFeed.readMax,(unsigned long long)replayTail.boundary);
  SDL_Delay(80);
 }
 if(stream && checkpointMidUsed && !checkpointRecoveryRearmed){
  TcRefreshPressure caught={replayTail.boundary,replayFeed.readMax,replayFeed.history.first,replayFeed.history.next,p->feedOldest,p->feedHead,SDL_GetTicks()-checkpointObserverHeadAt};
  if(phase==4 && !resim && !replayError && p->checkpointDone==1 && p->feedDone>=0 && p->feedSeen && checkpointObserverHeadAt && TcRefresh_CaughtUp(&caught)){
   checkpointRecoveryRearmed=1;checkpointCatchupStarted=0;
   fprintf(stderr,"checkpoint recovery: REARMED ordinal=%u serial=%llu read=%llu head=%llu age_ms=%llu; native consumer caught up before another pressure cycle\n",checkpointMidUsed,(unsigned long long)p->checkpointRx.info.serial,(unsigned long long)caught.read,(unsigned long long)caught.head,(unsigned long long)caught.ageMs);
  }else{if(checkpointCatchupStarted && SDL_GetTicks()-checkpointCatchupStarted>30000)failed("Spectator failed to catch up after checkpoint restore.");return 0;}
 }
 /* Diagnostic consumer pacing, never a source pause or a forced refresh.
    Existing pressure/readiness checks must choose the second hold themselves. */
 if(repeated && checkpointMidUsed>0 && checkpointMidDone && !resim && phase==4){
  if(checkpointMidUsed<paceUntil)SDL_Delay(80);
  /* Require an observed continuation interval before the second pressure hold.
     This fixture must test the world between replacements as well as after. */
  if(replayFeed.readMax<=replayTail.boundary || replayFeed.readMax-replayTail.boundary<128)return 0;
 }

 if(getenv("BT3_CHECKPOINT_PRESSURE_REFRESH_TEST")){
  TcRefreshPressure state={replayTail.boundary,replayFeed.readMax,replayFeed.history.first,replayFeed.history.next,p->feedOldest,p->feedHead,SDL_GetTicks()-checkpointObserverHeadAt};
  if(!getenv("BT3_CHECKPOINT_MID_REFRESH_TEST") || phase!=4 || resim || replayError || p->checkpointDone!=1 || p->feedDone<0 || !checkpointObserverHeadAt || !TcRefresh_Pressure(&state))return 0;
  fprintf(stderr,"checkpoint pressure: HOLD tick=%u read=%llu cached_next=%llu oldest=%llu head=%llu age_ms=%llu; measured history pressure, not fixed tick\n",tick,(unsigned long long)state.read,(unsigned long long)state.next,(unsigned long long)state.oldest,(unsigned long long)state.head,(unsigned long long)state.ageMs);
 }else if(tick!=150)return 0;
 checkpointMidUsed++;return 1;
}
int TagNet_CheckpointMidPrepare(void){Uint64 start=SDL_GetTicks();Peer *p=&peers[0];
 if(!getenv("BT3_CHECKPOINT_MID_REAPPLY_TEST") || !checkpoint_observer_apply() || !replayLoaded || replayError || resim || role!=TN_OBSERVER || p->checkpointDone!=1 || p->feedDone<0 || checkpointMidHolding)return 0;
 checkpointMidHolding=1;
 while(phase==4 && p->feedPending && SDL_GetTicks()-start<5000){pump();Gs_HoldFrame();SDL_Delay(2);}
 if(phase!=4 || p->feedPending || p->feedDone<0){checkpointMidHolding=0;return 0;}
 if(getenv("BT3_CHECKPOINT_MID_REFRESH_TEST") && !checkpoint_mid_receive()){checkpointMidHolding=0;return 0;}
 fprintf(stderr,"checkpoint mid reapply: PREPARED local=%u source_next=%llu serial=%llu; advanced receiver held, outstanding input response drained\n",frame,(unsigned long long)(replayTail.boundary+frame-replayBase+1),(unsigned long long)p->checkpointRx.info.serial);return 1;
}
void TagNet_CheckpointMidFinish(unsigned ok){
 checkpointMidHolding=0;checkpointMidDone=!!ok;checkpointBindingWitnessReady=0;
 if(ok && getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")){
  fprintf(stderr,"checkpoint recovery budget: RESET ordinal=%u attempts=%u; native transaction committed, next recovery has independent budget\n",checkpointMidUsed,checkpointRefreshAttempts);
  checkpointRefreshAttempts=0;checkpointRefreshReply=0;checkpointRecoveryRearmed=0;checkpointCatchupStarted=SDL_GetTicks();
 }
 if(getenv("BT3_CHECKPOINT_REPEAT_RECOVERY_TEST"))fprintf(stderr,"checkpoint repeated recovery: %s ordinal=%u serial=%llu local=%u boundary=%llu; pacing=%s, source never paused\n",ok?"PASS":"FAIL",checkpointMidUsed,(unsigned long long)peers[0].checkpointRx.info.serial,frame,(unsigned long long)replayTail.boundary,checkpointMidUsed<(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?3u:2u)?"80ms consumer only":"off");
 fprintf(stderr,"checkpoint mid reapply: %s local=%u source=%llu; %s\n",ok?"PASS":"FAIL",frame,(unsigned long long)replayTail.boundary,getenv("BT3_CHECKPOINT_MID_REFRESH_TEST")?"newer staged packet committed at advanced anchor":"same immutable TCP packet, new input/clock anchor, not newer-generation recovery");
 if(!ok)failed("Spectator checkpoint reapply failed.");
}
static int checkpoint_concurrent(void){return getenv("BT3_CHECKPOINT_CONCURRENT_REPLAY") && getenv("BT3_CHECKPOINT_APPLY_FEED") && getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY");}
static uint64_t cp64(const unsigned char *p){uint64_t n=0;unsigned i;for(i=0;i<8;i++)n|=(uint64_t)p[i]<<(i*8);return n;}
static int checkpoint_live_read(const TcFeedContext *c,TcLiveProbe *out){unsigned char p[TC_LIVE_BYTES];FILE *f;int ok;const char *path=getenv("BT3_CHECKPOINT_LIVE_IN"),*nonce=getenv("BT3_CHECKPOINT_RUN_NONCE");if(!path || !nonce || !(f=fopen(path,"rb")))return 0;ok=fread(p,1,sizeof(p),f)==sizeof(p) && fgetc(f)==EOF;fclose(f);return ok && TcLiveProbe_Read(p,sizeof(p),c,strtoull(nonce,NULL,16),SDL_GetPerformanceCounter(),SDL_GetPerformanceFrequency(),out);}
static int checkpoint_file_exists(const char *path){FILE *f;if(!path || !(f=fopen(path,"rb")))return 0;fclose(f);return 1;}
int TagNet_CheckpointAwaitSnapshot(const char *snapshot){Uint64 start;TcLiveProbe mark;unsigned char p[TC_LIVE_BYTES];FILE *f;int ready;const char *path=getenv("BT3_CHECKPOINT_LIVE_IN"),*serial=getenv("BT3_CHECKPOINT_REPLAY_SERIAL");
 if(checkpoint_observer_apply()){const unsigned char *data;size_t bytes;return TagNet_CheckpointReceived(&data,&bytes);}
 if(!checkpoint_concurrent())return 1;if(!path || !serial || !getenv("BT3_CHECKPOINT_RUN_NONCE"))return 0;
 start=SDL_GetTicks();fprintf(stderr,"checkpoint concurrent: PREWARM WAIT local_frame=%u; only receiver held\n",frame);
 do{ready=0;if((f=fopen(path,"rb"))){if(fread(p,1,sizeof(p),f)==sizeof(p)){bootstrapContext=(TcFeedContext){identity,dataIdentity,roundId,strtoull(serial,NULL,10),cp64(p+56),cp64(p+48),input_mask()};ready=1;}fclose(f);}
  if(ready && checkpoint_live_read(&bootstrapContext,&mark) && checkpoint_file_exists(snapshot) && checkpoint_file_exists(getenv("BT3_CHECKPOINT_TAIL_IN"))){if(mark.head-bootstrapContext.boundary-1>LH_CAPACITY)return 0;fprintf(stderr,"checkpoint concurrent: PREWARM READY source_head=%llu boundary=%llu local_frame=%u wait_ms=%llu\n",(unsigned long long)mark.head,(unsigned long long)bootstrapContext.boundary,frame,(unsigned long long)(SDL_GetTicks()-start));return 1;}
  pump();Gs_HoldFrame();SDL_Delay(2);
 }while(phase==4 && SDL_GetTicks()-start<60000);
 fprintf(stderr,"checkpoint concurrent: REJECT bootstrap deadline/context\n");return 0;
}
static int checkpoint_replay_feed_next(void){unsigned char size[4],packet[TC_FEED_MAX];unsigned n;
 if(checkpoint_concurrent()){FILE *f;int full;
  f=fopen(replayFeedPath,"rb");if(!f)return 0;
  if(fseek(f,replayFeedOffset,SEEK_SET) || fread(size,1,4,f)!=4){fclose(f);return 0;}
  n=(unsigned)size[0]|((unsigned)size[1]<<8)|((unsigned)size[2]<<16)|((unsigned)size[3]<<24);
  if(n<TC_FEED_HEADER || n>sizeof(packet) || replayFeedOffset>16*1024*1024-(long)n-4){fclose(f);return -1;}
  full=fread(packet,1,n,f)==n;fclose(f);if(!full)return 0;
  if(!TcReplay_Accept(&replayFeed,packet,n))return -1;replayFeedOffset+=4+n;return 1;
 }
 if(!replayFeedFile || fread(size,1,4,replayFeedFile)!=4)return 0;
 n=(unsigned)size[0]|((unsigned)size[1]<<8)|((unsigned)size[2]<<16)|((unsigned)size[3]<<24);
 if(n<TC_FEED_HEADER || n>sizeof(packet) || fread(packet,1,n,replayFeedFile)!=n || !TcReplay_Accept(&replayFeed,packet,n))return 0;
 return 1;
}
unsigned long long TagNet_CheckpointClock(void){return SDL_GetTicksNS();}
static int checkpoint_atomic_write(const char *path,const unsigned char *p,size_t bytes){char part[4096];FILE *f;int ok;if(!path || snprintf(part,sizeof(part),"%s.part",path)>=(int)sizeof(part) || !(f=fopen(part,"wb")))return 0;ok=fwrite(p,1,bytes,f)==bytes;if(fclose(f))ok=0;return ok && !checkpoint_replace(part,path);}
/* A newer candidate borrows confirmed rows from the continuing ring. Never
   reinitialize history or change the generation used by existing observers. */
static int cold_ffa_seat(void);
static unsigned checkpoint_fresh_rows(void){
 /* Only the initial confirmed tail is shorter. Following still starts
    at its exact end and admission still requires a matching live proof. */
 if(TagNet_DualSeat() && getenv("BT3_CHECKPOINT_SHORT_TAIL_TEST"))return 16u;
 return getenv("BT3_CHECKPOINT_RECENT_TEST") && (TagNet_DualSeat() || cold_ffa_seat())?64u:256u;
}
static void checkpoint_fresh_tail(void){
 unsigned char packet[TC_TAIL_MAX];char path[4096];size_t bytes;TcTailContext c;
 if(!getenv("BT3_CHECKPOINT_FRESH_TAIL") || !freshSaved || freshTailState)return;
 c=(TcTailContext){freshBuild,freshData,freshEpoch,freshFrame,freshHash,freshMask};
 if(phase!=4 || freshBuild!=identity || freshData!=dataIdentity || freshEpoch!=roundId || freshMask!=input_mask() || checkpointHistory.epoch!=freshEpoch || checkpointHistory.first>(uint64_t)freshFrame+1)goto reject;
 /* Publish sooner in the stock replacement timing fixture. The feed
    continues from the encoded row count, with the same history checks. */
 unsigned rows=checkpoint_fresh_rows();
 if(checkpointHistory.next<(uint64_t)freshFrame+1+rows)return;
 if(snprintf(path,sizeof(path),"%s.inputs",freshPublished)>=(int)sizeof(path) || !TcTail_Encode(&checkpointHistory,&c,rows,packet,sizeof(packet),&bytes) || !checkpoint_atomic_write(path,packet,bytes))goto reject;
 freshTailState=1;fprintf(stderr,"checkpoint fresh tail: FILE CONFIRMED boundary=%u count=%u oldest=%llu head=%llu; continuing ring, NOT activated on wire\n",freshFrame,rows,(unsigned long long)checkpointHistory.first,(unsigned long long)checkpointHistory.next);return;
 reject:freshTailState=-1;fprintf(stderr,"checkpoint fresh tail: REJECT missing/expired/context/file state; original generation/history unchanged\n");
}
int TagNet_CheckpointTailCandidate(const char *candidate,const char *published,unsigned long long hash){
 const char *out=getenv("BT3_CHECKPOINT_TAIL_OUT"),*n=getenv("BT3_CHECKPOINT_TAIL_COUNT");unsigned count=n?(unsigned)strtoul(n,NULL,10):256;
 if(!out || !candidate || !published || !getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") || !getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") || !roundId || !count || count>LH_CAPACITY || frame>~0u-count-1 || strlen(candidate)>=sizeof(checkpointCandidate) || strlen(published)>=sizeof(checkpointPublished))return 0;
 if(checkpointPublishedOk){if(checkpointTail.epoch!=roundId || checkpointTail.boundary!=frame || checkpointTail.snapshot!=hash)return 0;remove(candidate);return 1;}
 checkpointTail=(TcTailContext){identity,dataIdentity,roundId,frame,hash,input_mask()};checkpointTailCount=count;
 strcpy(checkpointCandidate,candidate);strcpy(checkpointPublished,published);checkpointPending=1;checkpointTailSaved=checkpointTailError=checkpointAdvanced=0;
 return Lh_Init(&checkpointHistory,roundId,(uint64_t)frame+1);
}
static void checkpoint_confirmed_tail(void){
 unsigned t,p,limit;unsigned char rows[LH_FRAME_BYTES];
 checkpoint_fresh_confirmed();
 if(checkpoint_direct_enabled()){
  const TcTailContext *c=&checkpointDirectContext;if(!c->epoch || checkpointTailError)return;
  if(phase!=4 || roundId!=c->epoch || identity!=c->build || dataIdentity!=c->data || input_mask()!=c->mask){checkpointTailError=1;goto error;}
  limit=confirmed();if(limit>frame)limit=frame;
  for(t=(unsigned)checkpointHistory.next;t<limit;t++){
   for(p=0;p<LH_PLAYERS;p++){const unsigned char *pad=idle;if(c->mask&(1u<<p)){if(inputStamp[p][t%RING]!=t){checkpointTailError=1;goto error;}pad=inputs[p][t%RING];}memcpy(rows+p*PAD,pad,PAD);}
   if(!Lh_Append(&checkpointHistory,c->epoch,t,rows,sizeof(rows))){checkpointTailError=1;goto error;}
  }
  checkpoint_fresh_tail();checkpoint_live_source_mark();return;
 }
 if(!checkpointPending || checkpointTailError)return;
 if(roundId!=checkpointTail.epoch || identity!=checkpointTail.build || dataIdentity!=checkpointTail.data || input_mask()!=checkpointTail.mask){checkpointTailError=1;goto error;}
 if(!checkpointPublishedOk){
  if(checked<=checkpointTail.boundary || confirmed()<=checkpointTail.boundary || resim)return;
  if(rename(checkpointCandidate,checkpointPublished)){checkpointTailError=1;goto error;}
  checkpointPublishedOk=1;fprintf(stderr,"checkpoint live snapshot: PUBLISHED frame=%u checked=%u confirmed=%u; source continues\n",(unsigned)checkpointTail.boundary,checked,confirmed());
 }
 if(checkpointTailSaved){if(!checkpointAdvanced && frame>checkpointTail.boundary+checkpointTailCount+30){checkpointAdvanced=1;fprintf(stderr,"checkpoint input tail: SOURCE ADVANCED AFTER PUBLICATION delta=%u; no join wait\n",(unsigned)(frame-checkpointTail.boundary));}if(!getenv("BT3_CHECKPOINT_FEED_SEND") && !getenv("BT3_CHECKPOINT_FRESH_TAIL"))return;}
 limit=confirmed();if(limit>frame)limit=frame;if(!checkpointTailSaved && limit>checkpointTail.boundary+1+checkpointTailCount)limit=checkpointTail.boundary+1+checkpointTailCount;
 for(t=(unsigned)checkpointHistory.next;t<limit;t++){
  for(p=0;p<LH_PLAYERS;p++){const unsigned char *pad=idle;if(checkpointTail.mask&(1u<<p)){if(inputStamp[p][t%RING]!=t){checkpointTailError=1;goto error;}pad=inputs[p][t%RING];}memcpy(rows+p*PAD,pad,PAD);}
  if(!Lh_Append(&checkpointHistory,checkpointTail.epoch,t,rows,sizeof(rows))){checkpointTailError=1;goto error;}
 }
 checkpoint_fresh_tail();
 if(!checkpointTailSaved && checkpointHistory.next==checkpointTail.boundary+1+checkpointTailCount){
  unsigned char packet[TC_TAIL_MAX];size_t bytes;
  if(!TcTail_Encode(&checkpointHistory,&checkpointTail,checkpointTailCount,packet,sizeof(packet),&bytes) || !checkpoint_atomic_write(getenv("BT3_CHECKPOINT_TAIL_OUT"),packet,bytes)){checkpointTailError=1;goto error;}
  checkpointTailSaved=1;fprintf(stderr,"checkpoint input tail: PUBLISHED count=%u bytes=%u boundary=%u source=%u; confirmed rows only\n",checkpointTailCount,(unsigned)bytes,(unsigned)checkpointTail.boundary,frame);
 }
 checkpoint_live_source_mark();
 return;
 error:fprintf(stderr,"checkpoint input tail: REJECT missing/expired/context/file state; normal room inputs unchanged\n");
}
int TagNet_CheckpointTailReplay(unsigned long long hash){
 const char *path=getenv("BT3_CHECKPOINT_TAIL_IN"),*epoch=getenv("BT3_CHECKPOINT_TAIL_EPOCH"),*boundary=getenv("BT3_CHECKPOINT_TAIL_BOUNDARY");FILE *f;long n;
 if(checkpoint_observer_apply()){
  TcTransferInfo *i=&peers[0].checkpointRx.info;
  if(checkpointMidHolding){
   if(!getenv("BT3_CHECKPOINT_MID_REAPPLY_TEST") || !TcUndo_Active() || resim || role!=TN_OBSERVER || peers[0].feedPending || hash!=i->snapshotHash || !checkpoint_observer_prime(&peers[0]))return 0;
   replayLoaded=0;peers[0].feedStarted=peers[0].feedPending=peers[0].feedDone=peers[0].feedSeen=0;peers[0].feedFirstHead=peers[0].feedCaught=0;peers[0].feedCatchLast=0;peers[0].feedClock=0;
  }
  if(!replayFeed.ready || hash!=i->snapshotHash || replayFeed.context.snapshot!=hash || i->epoch!=roundId || i->mask!=input_mask() || frame>UINT32_MAX-4096 || i->boundary>UINT32_MAX-4096)return 0;
  if(replayLoaded)return !replayError && replayBase==frame && replayTail.snapshot==hash;
  replayTail=(TcTailContext){identity,dataIdentity,roundId,i->boundary,hash,input_mask()};
  if(!TcTail_Inspect(replayPacket,replayBytes,&replayTail,&replayCount))return 0;
  replayBase=frame;replayMax=replayDifferent=replayFeedReads=replayError=0;replayLoaded=1;replayFinishFrame=~0u;
  fprintf(stderr,"checkpoint observer: REPLAY BOUND source=%llu local=%u count=%u; TCP memory only\n",(unsigned long long)i->boundary,frame,replayCount);return 1;
 }
 if(!path)return 1;
 if(!getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") || !getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") || !epoch || (!boundary && !checkpoint_concurrent()))return 0;
 if(replayLoaded)return !replayError && replayBase==frame && replayTail.snapshot==hash;
 f=fopen(path,"rb");if(!f)return 0;if(fseek(f,0,SEEK_END) || (n=ftell(f))<TC_TAIL_HEADER || n>TC_TAIL_MAX || fseek(f,0,SEEK_SET)){fclose(f);return 0;}
 replayBytes=n;if(fread(replayPacket,1,replayBytes,f)!=replayBytes || fgetc(f)!=EOF){fclose(f);return 0;}if(fclose(f))return 0;
 replayTail=(TcTailContext){identity,dataIdentity,strtoull(epoch,NULL,10),(boundary?strtoull(boundary,NULL,10):bootstrapContext.boundary),hash,input_mask()};
 if(!TcTail_Inspect(replayPacket,replayBytes,&replayTail,&replayCount) || frame>~0u-replayCount-WINDOW_MAX-1 || replayTail.boundary>UINT32_MAX-replayCount-1)return 0;
 if(getenv("BT3_CHECKPOINT_APPLY_FEED")){
  const char *feed=getenv("BT3_CHECKPOINT_REPLAY_FEED"),*serial=getenv("BT3_CHECKPOINT_REPLAY_SERIAL");TcFeedContext c;
  /* Reserve the longest supported observation, follow-up replay and rollback/prediction before either 32-bit clock can wrap. */
  if(!feed || !serial || frame>UINT32_MAX-4096 || replayTail.boundary>UINT32_MAX-4096)return 0;
  c=(TcFeedContext){identity,dataIdentity,replayTail.epoch,strtoull(serial,NULL,10),replayTail.boundary,hash,input_mask()};
  if(!TcReplay_Init(&replayFeed,&c,replayPacket,replayBytes))return 0;
  if(checkpoint_concurrent()){TcLiveProbe mark;if(strlen(feed)>=sizeof(replayFeedPath) || !checkpoint_live_read(&c,&mark) || mark.head-c.boundary-1>LH_CAPACITY)return 0;strcpy(replayFeedPath,feed);replayFeedOffset=0;replayFeedWaits=0;}
  else if(!(replayFeedFile=fopen(feed,"rb")))return 0;
  replayFeedReads=0;fprintf(stderr,"checkpoint native feed: BOUND serial=%llu initial=%u; bounded demand-driven cache, artifact replay only\n",(unsigned long long)c.serial,replayCount);
 }
 replayBase=frame;replayMax=replayDifferent=0;replayLoaded=1;replayFinishFrame=~0u;replayError=0;
 fprintf(stderr,"checkpoint input tail: REPLAY BOUND source=%u local=%u count=%u; immutable confirmed input file\n",(unsigned)replayTail.boundary,replayBase,replayCount);return 1;
}
static int checkpoint_tail_input(int player,unsigned char *out){
 unsigned delta;
 /* Keep the file until no allowed rollback can reenter the replay grace window. */
 if(replayFeedFile && replayFinishFrame!=~0u && frame>replayFinishFrame+2*WINDOW_MAX+1){fclose(replayFeedFile);replayFeedFile=NULL;}
 if(!replayLoaded || player<0 || player>=LH_PLAYERS || !(replayTail.mask&(1u<<player)) || frame<=replayBase)return 0;
 if(replayFinishFrame!=~0u && frame>replayFinishFrame+WINDOW_MAX)return 0;
 delta=frame-replayBase;
 if(replayFeed.ready){unsigned char rows[LH_FRAME_BYTES];uint64_t source=replayTail.boundary+delta;
  {Uint64 start=SDL_GetTicks();while(source>=replayFeed.history.next){int next=checkpoint_observer_apply()?0:checkpoint_replay_feed_next();if(next==1)continue;if((checkpoint_concurrent() || checkpoint_observer_apply()) && next==0 && SDL_GetTicks()-start<5000 && phase==4){replayFeedWaits++;pump();if(checkpoint_observer_follow() && peers[0].feedDone<0){checkpoint_observer_abort();return -1;}Gs_HoldFrame();SDL_Delay(1);continue;}replayError=1;fprintf(stderr,"checkpoint native feed: REJECT missing/corrupt/out-of-order/unconsumed data at delta=%u\n",delta);return -1;}}
  if(!TcReplay_Read(&replayFeed,source,rows,sizeof(rows))){replayError=1;return -1;}
  if(player==2 && getenv("BT3_RELAY_TIMING"))
   fprintf(stderr,"relay read source=%llu ms=%llu\n",(unsigned long long)source,(unsigned long long)SDL_GetTicks());
  memcpy(out,rows+(unsigned)player*PAD,PAD);if(delta>replayCount)replayFeedReads++;
 }else{if(delta>replayCount){replayError=1;return -1;}memcpy(out,replayPacket+TC_TAIL_HEADER+(size_t)(delta-1)*LH_FRAME_BYTES+(unsigned)player*PAD,PAD);}
 if(inputStamp[player][frame%RING]==frame && memcmp(out,inputs[player][frame%RING],6))replayDifferent++;if(delta>replayMax)replayMax=delta;return 1;
}
int TagNet_PersistentFfa(void);
int TagNet_CheckpointTailFinish(void){
 if(checkpointTailError)return 0;
 /* Tick 4800 is an offline recording boundary, not a deadline for a
    persistent receiver. A new checkpoint can land just before this tick.
    Keep consuming confirmed input. The adaptive proof at the live head
    is still mandatory for seat_offer and seat_send. */
 if(TagNet_PersistentFfa() && checkpoint_observer_apply() && checkpoint_observer_follow() &&
    (adaptive_seat_test() || fast_receiver_test()) && getenv("BT3_CHECKPOINT_AUTO_VERIFY") &&
    replayLoaded && replayFeed.ready && !replayError && !checkpointProofStatus &&
    peers[0].feedDone>=0 && peers[0].checkpointDone==1){
  fprintf(stderr,"FFA audit endpoint deferred pending live proof at frame=%u\n",frame);
  return 1;
 }
 if(getenv("BT3_CHECKPOINT_TAIL_IN") || checkpoint_observer_apply()){
  if(!replayLoaded || replayError || !replayMax || (!replayFeed.ready && replayMax>replayCount) || frame<=replayBase || (!replayFeed.ready && frame-replayBase>replayCount) || (getenv("BT3_CHECKPOINT_TAIL_REQUIRE_GAMEPLAY_DIFF") && !replayDifferent) || (replayFinishFrame!=~0u && replayFinishFrame!=frame))return 0;
  if(replayFeed.ready){
   if(!replayFeedReads || replayMax<=replayCount || replayTail.boundary+(frame-replayBase)>=replayFeed.history.next || (!getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST") && replayFeed.history.first<=replayTail.boundary+1))return 0;
   fprintf(stderr,"checkpoint native feed: APPLY PASS through_delta=%u max_queried=%u streamed_reads=%u accepted_rows=%llu cache_first=%llu cache_next=%llu; real native inputs, independent state comparison required\n",frame-replayBase,replayMax,replayFeedReads,(unsigned long long)replayFeed.accepted,(unsigned long long)replayFeed.history.first,(unsigned long long)replayFeed.history.next);
  }
  if(checkpoint_observer_apply()){
   Peer *p=&peers[0];uint64_t next=replayTail.boundary+(frame-replayBase)+1;Uint64 start=SDL_GetTicks();const char *release=getenv("BT3_CHECKPOINT_OBSERVER_RELEASE");
   if(!release && !getenv("BT3_CHECKPOINT_AUTO_VERIFY"))return 0;
   while(phase==4 && (p->feedHead<next || !checkpointObserverHeadAt || SDL_GetTicks()-checkpointObserverHeadAt>1000) && SDL_GetTicks()-start<5000){pump();Gs_HoldFrame();SDL_Delay(2);}
   if(p->feedHead<next || p->feedHead-next>LJ_MAX_LEAD || SDL_GetTicks()-checkpointObserverHeadAt>1000){if(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST"))fprintf(stderr,"checkpoint endpoint: NOT LIVE next=%llu head=%llu age_ms=%llu; freshness limit retained\n",(unsigned long long)next,(unsigned long long)p->feedHead,(unsigned long long)(SDL_GetTicks()-checkpointObserverHeadAt));return 0;}
   fprintf(stderr,"checkpoint observer: RESTORE HOLD next=%llu source_head=%llu lag=%llu waits=%u; native world held for independent comparison\n",(unsigned long long)next,(unsigned long long)p->feedHead,(unsigned long long)(p->feedHead-next),replayFeedWaits);
   if(getenv("BT3_CHECKPOINT_AUTO_VERIFY")){
    /* A second admission request could reclaim a seat after voluntary exit.
       Keep the fixed endpoint for independent history and freshness checks. */
    if(!((adaptive_seat_test() || fast_receiver_test()) && checkpointProofStatus==1) && !checkpoint_proof_wait(next-1,frame))return 0;
    if(p->feedHead<next || p->feedHead-next>LJ_MAX_LEAD || SDL_GetTicks()-checkpointObserverHeadAt>1000)return 0;
   }else{
   start=SDL_GetTicks();while(!checkpoint_file_exists(release) && phase==4 && SDL_GetTicks()-start<30000){pump();Gs_HoldFrame();SDL_Delay(2);}
   if(!checkpoint_file_exists(release))return 0;}
   fprintf(stderr,"checkpoint observer: APPLY VERIFIED through_delta=%u; %s, no admission\n",frame-replayBase,getenv("BT3_CHECKPOINT_AUTO_VERIFY")?"host confirmed fingerprint":"diagnostic coordinator released hold");checkpoint_observer_probes();
  }
  if(checkpoint_concurrent()){
   TcLiveProbe mark;Uint64 start=SDL_GetTicks();uint64_t next=replayTail.boundary+(frame-replayBase)+1;const char *release=getenv("BT3_CHECKPOINT_CONCURRENT_RELEASE");int caughtUp=0;
   if(!release)return 0;
   do{if(checkpoint_live_read(&replayFeed.context,&mark) && mark.head>=next){caughtUp=mark.head-next<=LJ_MAX_LEAD;break;}pump();Gs_HoldFrame();SDL_Delay(2);}while(phase==4 && SDL_GetTicks()-start<5000);
   if(!caughtUp){fprintf(stderr,"checkpoint concurrent: REJECT stale/not-caught-up endpoint\n");return 0;}
   fprintf(stderr,"checkpoint concurrent: ENDPOINT HOLD next=%llu source_head=%llu lag=%llu sequence=%llu waits=%u; local world held for independent comparison\n",(unsigned long long)next,(unsigned long long)mark.head,(unsigned long long)(mark.head-next),(unsigned long long)mark.sequence,replayFeedWaits);
   start=SDL_GetTicks();while(!checkpoint_file_exists(release) && phase==4 && SDL_GetTicks()-start<30000){pump();Gs_HoldFrame();SDL_Delay(2);}if(!checkpoint_file_exists(release))return 0;
  }
  if(checkpoint_observer_follow()){fprintf(stderr,"checkpoint observer: FOLLOW RESUMED delta=%u; confirmed TCP replay continues\n",frame-replayBase);return 1;}
  replayFinishFrame=frame;fprintf(stderr,"checkpoint input tail: REPLAY PASS through_delta=%u max_queried=%u different_gameplay_reads=%u; recorded rows fed to native input path, no admission claim\n",frame-replayBase,replayMax,replayDifferent);
 }
 return 1;
}

/* Who a copy waits for, said on screen, and sockets that are being closed politely. None of it is game state. */
static unsigned hostWait,toldWait=~0u,shownWait=~0u;
static Uint64 waitSince,holdSince;
static struct {tn_socket fd;Uint64 until;} leaving[PEERS];
static int leavingCount;
static void member_lost(Peer *p,int cause);
static void room_stopped(void);
static unsigned confirmed(void);
static int produces(int member,unsigned at);
static void broadcast(int type,const void *data,unsigned size,Peer *except);
static void flush(Peer *p);
/* Smoothness. None of this is game state: it lives outside the rollback snapshot and outside the digest, and
   only moves real time (plat_stub.c's pacing grid) or counts.
   inputDelay: blanks between reading a pad and the blank it is entered for; the host chooses it per session and
   every copy uses the same. reach: how far a player runs beyond the slowest confirmed input before it waits. */
static int inputDelay=DELAY,reach=ROLLBACK;
/* Clock balance. Each predicting copy measures, per producer, how many blanks it is beyond the inputs it has
   from that producer (its row); the host gathers the rows and hands the table to everybody. For two copies the
   difference of the two numbers is twice the difference of their clocks whatever the line's delay is, so the
   copy that is ahead of the slowest one lets its blanks come a little later until they agree. */
enum { AHEAD_NONE=127, AHEAD_EVERY=4, AHEAD_FRESH_MS=250, BALANCE_DEAD=24, BALANCE_NS=32000, BALANCE_MAX_NS=5000000 };
static signed char aheadRow[TN_PLAYERS],aheadTable[TN_PLAYERS][TN_PLAYERS];
static Uint64 aheadAt[TN_PLAYERS],lastClocks;
static int balance; /* (mine - theirs) against the slowest copy, smoothed, in 1/16 blank */
static unsigned balancedAt=~0u;
extern unsigned gPortPaceShiftNs;
/* What the periodic line says about the blanks since the last one. */
static struct {unsigned rolls,depth,deepest,waits,blanks,resimUs,resimWorst,slowedUs;int ahead;Uint64 waitNs,since,rollAt;} lap;
/* N4: a difference between two copies still ends the match, and leaves a report beside the settings file.
   TagOnline_Digest hands every part of a digest to TagNet_Audit while it hashes it; the parts are kept for the
   blanks whose digests are compared, and the two copies exchange theirs for the last blank they agreed on and
   the first on which they differ. */
/* (a record holds what TagOnline_Digest hashes: its header of six values, and per fighter 21 values, position and rotation) */
enum { REC_EVERY=30, REC_KEEP=8, REC_ACTORS=16, REC_VALUES=21, REC_ACTOR=REC_VALUES*4+32, REC_HEAD=24, REC_FIXED=12+REC_HEAD+8, REPORT_MS=2000 };
typedef struct Record {unsigned at,set,count;unsigned char head[REC_HEAD],rnd[8],actor[REC_ACTORS][REC_ACTOR];} Record;
typedef struct Report {int have;unsigned at,agreed,seat;uint64_t hash,hashAgreed;Record differing,same;} Report;
static Record records[REC_KEEP],recording;
static Report reportMine,reportTheirs;
static int recordOn,reportFrom=-1,reportRelayed;
static Uint64 reportUntil;
static char reportPath[512];
static void report_write(void);

static int enabled=-1,nativeMenu;
int TagNet_Enabled(void) { if(enabled<0)enabled=getenv("BT3_TAG_ONLINE")!=NULL;return enabled; }
void TagNet_Enable(int on) { enabled=on!=0; }
void TagNet_Party(int on) {partyEnabled=on!=0;}
/* Open only the packaged sibling. No user-supplied executable or shell. */
unsigned TagNet_DedicatedFavorite(unsigned ip) {
    const char *root=getenv("BT3_SAVES");
    char file[1024]; unsigned saved=0;
    if(snprintf(file,sizeof(file),"%s/dedicated-favorite.txt",root?root:"saves")>=sizeof(file))return 0;
    FILE *f=fopen(file,ip?"w":"r");
    if(!f)return 0;
    if(ip){if(fprintf(f,"%u\n",ip)>0)saved=ip;}
    else if(fscanf(f,"%u",&saved)!=1)saved=0;
    return fclose(f)==0?saved:0;
}
/* SDL sees the top-level window as belonging to a different process.
   Background gamepad polling is enabled only for this embedded view.
   Discard its input while the user is in another application. */
int TagNet_PreviewFocus(void){
#ifdef _WIN32
    if(getenv("BT3_FFA_PARENT")){
        extern SDL_Window *GsDraw_Window(void);
        SDL_Window *window=GsDraw_Window();
        if(!window)return 0;
        HWND view=SDL_GetPointerProperty(SDL_GetWindowProperties(window),SDL_PROP_WINDOW_WIN32_HWND_POINTER,NULL);
        return view && GetAncestor(view,GA_ROOT)==GetForegroundWindow();
    }
#endif
    return 1;
}
/* A map handoff spans two game processes. The original lobby window
   owns the artwork while neither client is presenting the destination. */
#ifdef _WIN32
static HWND embeddedParent,embeddedView;
#endif
static void pending_map(int stage){
#ifdef _WIN32
    if(embeddedParent && (unsigned)stage<99){
        SetPropW(embeddedParent,L"TagTeam.PendingMap",(HANDLE)(uintptr_t)(stage+1));
        SetPropW(embeddedView,L"TagTeam.Outgoing",(HANDLE)1);
    }
#endif
}
void TagNet_ArenaPresented(int stage){
#ifdef _WIN32
    static int frames;
    if(embeddedParent && !GetPropW(embeddedView,L"TagTeam.Outgoing") &&
       GetPropW(embeddedParent,L"TagTeam.PendingMap") && stage>=0 && ++frames==2){
        SetWindowPos(embeddedView,HWND_TOP,0,0,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS);
        RemovePropW(embeddedParent,L"TagTeam.PendingMap");
    }
#endif
}
int TagNet_AttachWindow(SDL_Window *window){
#ifdef _WIN32
    const char *arg=getenv("BT3_FFA_PARENT");
    unsigned long long handle;unsigned long pid;DWORD owner=0;
    if(!arg || sscanf(arg,"%llu,%lu",&handle,&pid)!=2)return 0;
    HWND parent=(HWND)(uintptr_t)handle;
    HWND view=SDL_GetPointerProperty(SDL_GetWindowProperties(window),SDL_PROP_WINDOW_WIN32_HWND_POINTER,NULL);
    RECT rect;
    if(!view || !GetWindowThreadProcessId(parent,&owner) || owner!=pid || !GetClientRect(parent,&rect))return 0;
    LONG_PTR style=GetWindowLongPtrW(view,GWL_STYLE);
    SetWindowLongPtrW(view,GWL_STYLE,(style&~(WS_POPUP|WS_OVERLAPPEDWINDOW))|WS_CHILD);
    SetParent(view,parent);
    if(GetParent(view)!=parent)return 0;
    embeddedParent=parent;embeddedView=view;
    int waiting=GetPropW(parent,L"TagTeam.PendingMap")!=NULL;
    SetWindowPos(view,HWND_TOP,waiting?-32000:0,0,rect.right,rect.bottom,SWP_FRAMECHANGED);
    SDL_ShowWindow(window);
    SetFocus(view);
    fprintf(stderr,"FFA embedded client %ld x %ld\n",rect.right,rect.bottom);
    return 1;
#else
    return 0;
#endif
}
int TagNet_OpenDedicated(unsigned ip,unsigned setup,int fighter,unsigned address,unsigned mapAddress) {
#ifdef _WIN32
    static HANDLE windows[2];
    HANDLE *running=&windows[(setup&3)!=0];
    WCHAR path[MAX_PATH],command[MAX_PATH+768];
    STARTUPINFOW si={0};
    PROCESS_INFORMATION pi={0};
    if(phase!=1 || getenv("BT3_PERSISTENT_FFA"))return 0;
    if(*running){
        if(WaitForSingleObject(*running,0)!=WAIT_OBJECT_0)return 2;
        CloseHandle(*running);*running=NULL;
    }
    DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!len || len>=MAX_PATH)return 0;
    WCHAR *leaf=wcsrchr(path,L'\\');
    if(!leaf || leaf-path+1+sizeof(L"ServerPreview.exe")/sizeof(WCHAR)>MAX_PATH)return 0;
    wcscpy(leaf+1,L"ServerPreview.exe");
    const TlLoadout *pick=(const TlLoadout *)(uintptr_t)address;
    if(!pick || (unsigned)pick->costume>=4)return 0;
    const int *items=pick->items;
    for(int i=0;i<8;i++)if((unsigned)items[i]>350)return 0;
    if(swprintf(command,MAX_PATH+192,L"\"%ls\" --lobby %u %u %d %d %d %d %d %d %d %d %d %d",
       path,ip,setup,fighter,pick->costume,items[0],items[1],items[2],items[3],items[4],items[5],items[6],items[7])<0)return 0;
    if(!(setup&3)){
        const int *maps=(const int *)(uintptr_t)mapAddress;
        if(!maps || maps[1]<1 || maps[1]>128)return 0;
        size_t offset=wcslen(command);
        if(swprintf(command+offset,MAX_PATH+768-offset,L" --maps %d",maps[0])<0)return 0;
        for(int i=0;i<maps[1];i++){
            offset=wcslen(command);
            if(swprintf(command+offset,MAX_PATH+768-offset,L",%d",maps[i+2])<0)return 0;
        }
        offset=wcslen(command);
        if(swprintf(command+offset,MAX_PATH+768-offset,L":%lu",GetCurrentProcessId())<0)return 0;
        for(int i=0;i<10;i++){
            offset=wcslen(command);
            if(swprintf(command+offset,MAX_PATH+768-offset,L",%d",maps[130+i])<0)return 0;
        }
    }
    si.cb=sizeof(si);
    if(!CreateProcessW(path,command,NULL,NULL,FALSE,CREATE_NEW_CONSOLE,NULL,NULL,&si,&pi))return 0;
    CloseHandle(pi.hThread);*running=pi.hProcess;
    fprintf(stderr,"Dedicated preview started pid=%lu\n",(unsigned long)pi.dwProcessId);
    return 1;
#else
    return 0;
#endif
}
int TagNet_IsParty(void) {if(partyEnabled<0)partyEnabled=getenv("BT3_TAG_PARTY")!=NULL;return partyEnabled;}
int TagNet_IsPractice(void) {return TagNet_IsParty() && config.practice && phase>=3 && phase<=4;}
int TagNet_Observer(void) {
    TagNetStatus s;int i;
    TagNet_Status(&s);
    if(s.role==TN_OBSERVER)return 1;
    if(!s.config.party || s.config.practice)return 0;
    for(i=0;i<s.config.size[0]+s.config.size[1];i++)if(s.config.owner[i]==s.role)return 0;
    return 1;
}
void TagNet_ChooseMode(int mode) {TagNet_ChoosePreset(mode,0);}
void TagNet_ChoosePreset(int mode,int preset) {
    if(mode<0 || mode>TL_TOURNAMENT || preset<0 || preset>127)return;
    SDL_LockSpinlock(&uiLock);pendingMode=mode;pendingPreset=preset;pendingTeams=2;SDL_UnlockSpinlock(&uiLock);
}
/* Team Battle with two to five teams: the count travels with the mode choice, so no other mode ever sees it. */
void TagNet_ChooseTeams(int teams) {
    if(teams<2 || teams>TAG_SQUAD_TEAMS)return;
    SDL_LockSpinlock(&uiLock);pendingMode=TL_TEAM;pendingPreset=0;pendingTeams=teams;SDL_UnlockSpinlock(&uiLock);
}
int TagNet_HostMenu(void) {return hostMenu;}
int TagNet_HostChoosing(void) {return hostMenu && practiceEnd!=0;}
void TagNet_Roster(unsigned address) {
    TagLobbyRoster r;int i;memset(&r,0,sizeof(r));r.role=role;r.host=host;r.waiting=practiceEnd!=0;
    for(i=0;i<TN_PLAYERS;i++)if((host?partyRoom.members[i].present:rosterMask&(1<<i))) {
        r.member[r.count]=i;r.ping[r.count]=rosterPing[i];r.count++;
    }
    memcpy((void *)(uintptr_t)address,&r,sizeof(r));
}
void TagNet_ReturnPractice(void) {SDL_LockSpinlock(&uiLock);pendingPractice=1;SDL_UnlockSpinlock(&uiLock);}
int TagNet_PracticeEnding(void) {return TagNet_IsPractice() && practiceEnd && frame>=practiceEnd;}
void TagNet_PracticeUi(unsigned address) {
    TagPracticeUi ui;memset(&ui,0,sizeof(ui));
    ui.visible=(TagNet_IsPractice() || TagNet_PersistentFfa()) && !host && practiceMenu;ui.host=host || (TagNet_PersistentFfa() && getenv("BT3_FFA_ADMIN_FILE"));ui.choice=practiceChoice;ui.role=role;
    practice_state(&ui.lobby,frame);
    {int i;for(i=0;i<TL_MEMBERS;i++){ui.lobby.members[i].wins=partyRoom.members[i].wins;ui.lobby.members[i].losses=partyRoom.members[i].losses;ui.lobby.members[i].draws=partyRoom.members[i].draws;}}
    memcpy((void *)(uintptr_t)address,&ui,sizeof(ui));
}
static int practice_state(TlRoom *out,unsigned at) {
    unsigned i;*out=config.lobby;
    for(i=0;i<eventCount && practiceEvents[i].at<=at;i++) {
        PracticeEvent *e=&practiceEvents[i];TlMember *m=&out->members[e->member];
        if(e->kind==0){if(e->generation!=m->generation)m->wins=m->losses=m->draws=0;m->present=e->present;m->generation=e->generation;m->loadout=e->fighter;}
        else if(e->kind==2)m->loadout=e->fighter;
    }
    return 1;
}
void TagNet_PracticeState(unsigned address) {
    TlRoom value;practice_state(&value,frame);memcpy((void *)(uintptr_t)address,&value,sizeof(value));
}
void TagNet_PracticeScores(unsigned address) {
    const TlPractice *w=(const TlPractice *)(uintptr_t)address;int i;
    if(!TagNet_IsPractice())return;
    for(i=0;i<TL_MEMBERS;i++){partyRoom.members[i].wins=w->wins[i];partyRoom.members[i].losses=w->losses[i];partyRoom.members[i].draws=w->draws[i];}
    /* The host has no practice world. Its scoreboard is supplied by the
       earliest present guest, while all guests still simulate and compare it. */
    if(!host && !resim && frame%60==0) {
        int authority=1;unsigned b[2+3*TL_MEMBERS];
        for(i=1;i<role;i++)if(TagNet_MemberPresent(i))authority=0;
        if(authority){b[0]=htonl(roundId);b[1]=htonl(frame);
            for(i=0;i<TL_MEMBERS;i++){b[2+i*3]=htonl(w->wins[i]);b[3+i*3]=htonl(w->losses[i]);b[4+i*3]=htonl(w->draws[i]);}
            send_packet(&peers[0],TN_SCORES,b,sizeof(b));}
    }
}
int TagNet_PracticeEvent(unsigned index,unsigned address) {
    if(index>=eventCount || practiceEvents[index].at>frame)return 0;
    memcpy((void *)(uintptr_t)address,&practiceEvents[index],sizeof(PracticeEvent));return 1;
}
int TagNet_MemberPresent(int member) {
    TlRoom r;if(!config.party || member<0 || member>=TL_MEMBERS)return 1;
    practice_state(&r,frame);return r.members[member].present;
}
void TagNet_Kick(int member) {if(member>0 && member<TL_MEMBERS){SDL_LockSpinlock(&uiLock);pendingKick=member;SDL_UnlockSpinlock(&uiLock);}}
void TagNet_Tournament(unsigned address) {memcpy((void *)(uintptr_t)address,&tournament,sizeof(tournament));}
void TagNet_SkipTournament(void) {pendingSkip=1;}
void TagNet_BattleResult(int side) {battleWinner=side;}
void TagNet_BattleTeams(int teams,int team) {battleTeams=teams;battleTeam=team;}
int TagNet_TestTeamDiffer(void) {const char *s=getenv("BT3_TAG_TEST_TEAM_DIFFER");return s?atoi(s):-1;}
void TagNet_PracticeLoadout(int member,unsigned address) {
    if(member!=role || !TagNet_IsPractice())return;
    memcpy(&editedLoadout,(void *)(uintptr_t)address,sizeof(editedLoadout));pendingLoadout=1;
}
/* Practice keeps its ten input streams. A lobby match is bounded by the owners of its fighters only, plus
   the host as the clock of a match nobody claimed: a member who watches must never hold the fighters. The
   match configuration is immutable, so every copy derives the same set for every blank. */
static int seat_test(void);
static int independent_seat(void){
 return getenv("BT3_CHECKPOINT_INDEPENDENT_SEAT") && seat_test() && player_mask()==3 &&
        config.size[0]+config.size[1]>=3;
}
int TagNet_DualSeat(void){
 return independent_seat() && config.size[0]+config.size[1]>=4 &&
        getenv("BT3_CHECKPOINT_DUAL_SEAT") &&
        ((getenv("BT3_CHECKPOINT_DUAL_CUSTOM") && getenv("BT3_CHECKPOINT_COLD_TEST") &&
          getenv("BT3_CHECKPOINT_SWAP_TEST") && getenv("BT3_CHECKPOINT_LIVE_RECIPE")) ||
         (!getenv("BT3_CHECKPOINT_SWAP_TEST") &&
        !getenv("BT3_CHECKPOINT_LIVE_RECIPE") && !getenv("BT3_CHECKPOINT_WARRIOR_FILE")));
}

static unsigned relay_count(void){
    if(config.size[0]==5 && config.size[1]==5 && TagNet_DualSeat() &&
       TagNet_PersistentFfa() && getenv("BT3_CHECKPOINT_THIRD_SEAT"))return 8;
    if(!TagNet_DualSeat())return 1;
    return config.size[0]+config.size[1]>=5 && getenv("BT3_CHECKPOINT_DUAL_CUSTOM") &&
           getenv("BT3_CHECKPOINT_THIRD_SEAT")?3:2;
}
/* The two original simulation peers keep their pads. The other eight
   may be driven by players or by host-generated inputs. */
static int preview_ten(void){
    return config.size[0]==5 && config.size[1]==5 && TagNet_PersistentFfa();
}
/* Preloaded clients in a ten-fighter preview wait behind up to seven
   verified roster changes. Keep this separate from transfer deadlines. */
static unsigned checkpoint_queue_ms(void){
    return preview_ten()?210000u:90000u;
}
static unsigned input_mask(void) {
    if(preview_ten())return (1u<<10)-1;
    if(independent_seat())return (1u<<(2+relay_count()))-1;
    if(!config.party)return player_mask();
    return config.practice?(1u<<TN_PLAYERS)-1:player_mask()|1u;
}
static int produces(int member,unsigned at) {
    if(member<0 || member>=TN_PLAYERS || !(input_mask()&(1u<<member)))return 0;
    return !config.party || (at>=inputStart[member] && at<inputEnd[member]);
}
/* Only a producer predicts. Everybody else, a lobby member without a fighter included, runs confirmed
   inputs like an observer and keeps no rollback saves. */
static int predicts(void) {return role>=0 && role<TN_PLAYERS && (input_mask()&(1u<<role))!=0;}
static int local_produces(unsigned at) {
    return produces(role,at) && (!lateJoining || at>=localJoinAt);
}
static int event_add(const PracticeEvent *e) {
    unsigned n=eventCount;PracticeEvent *next;
    if(e->member<1 || e->member>=TL_MEMBERS || e->kind<0 || e->kind>2 || e->present<0 || e->present>1 ||
       !PortGame_IsOnlineCharacter(e->fighter.chara) || e->fighter.costume<0 || e->fighter.costume>=PortGame_Costumes(e->fighter.chara) ||
       (n && e->at<practiceEvents[n-1].at))return 0;
    {int k;for(k=0;k<8;k++)if(e->fighter.items[k]<0 || e->fighter.items[k]>350)return 0;}
    if(n==eventCapacity) {
        unsigned size=eventCapacity?eventCapacity*2:64;
        if(size>65536 || !(next=realloc(practiceEvents,size*sizeof(*next)))){failed("The lobby event history is full. Reopen the lobby.");return 0;}
        practiceEvents=next;eventCapacity=size;
    }
    practiceEvents[eventCount++]=*e;
    if(e->kind==0){if(e->present){inputStart[e->member]=e->at;inputEnd[e->member]=~0u;}else inputEnd[e->member]=e->at;}
    if(e->kind==0 && e->present && e->member==role && (unsigned)e->generation==localGeneration)localJoinAt=e->at;
    return 1;
}
static void practice_ui_input(void) {
    unsigned char pad[PAD];unsigned buttons,pressed;int rows=host?6:3;
    if(!TagNet_IsPractice())return;
    memcpy(pad,idle,PAD);Port_PadRead(0,pad);buttons=(~(pad[0]|pad[1]<<8))&65535;
    if(pad[4]<64)buttons|=0x80;if(pad[4]>192)buttons|=0x20;
    if(pad[5]<64)buttons|=0x10;if(pad[5]>192)buttons|=0x40;
    pressed=buttons&~practiceButtons;practiceButtons=buttons;
    {extern int TagLobby_IsSelecting(int);if(TagLobby_IsSelecting(role)){practiceMenu=0;return;}}
    if(!host && (pressed&8)){practiceMenu=!practiceMenu;practiceChoice=0;}
    if(!host && (pressed&0x1000))practiceMenu=0;
    if(host || practiceMenu) {
        if(host && (pressed&0xA0)) {
            int i;if(practiceChoice>=100)practiceChoice=0;
            else for(i=1;i<TL_MEMBERS;i++)if(partyRoom.members[i].present){practiceChoice=100+i;break;}
        }
        if(host && practiceChoice>=100) {
            int id=practiceChoice-100,k;
            if(pressed&0x50)for(k=0;k<TL_MEMBERS;k++) {id=(id+(pressed&0x10?TL_MEMBERS-1:1))%TL_MEMBERS;if(id && partyRoom.members[id].present){practiceChoice=100+id;break;}}
            if(pressed&0x4000){TagNet_Kick(practiceChoice-100);practiceChoice=0;}
            return;
        }
        if(pressed&0x10)practiceChoice=(practiceChoice+rows-1)%rows;
        if(pressed&0x40)practiceChoice=(practiceChoice+1)%rows;
        if(pressed&0x4000) {
            if(host && practiceChoice<5)TagNet_ChooseMode(practiceChoice);
            else if(practiceChoice==rows-1)TagNet_Leave();
            else if(!host && practiceChoice==0)practiceMenu=0;
            else if(!host && practiceChoice==1){pendingPracticeEdit=1;practiceMenu=0;}
        }
    }
}
/* Both the room and the host's mode picker use native game input. */
int TagNet_NativeMenu(void) { return nativeMenu || hostMenu; }
int TagNet_Active(void) {
    int active;SDL_LockSpinlock(&uiLock);active=status.phase>=3 && status.phase<=4;SDL_UnlockSpinlock(&uiLock);
    return TagNet_Enabled() && !nativeMenu && !hostMenu && active;
}
int TagNet_Role(void) {
    int value;SDL_LockSpinlock(&uiLock);value=status.role;SDL_UnlockSpinlock(&uiLock);return value;
}
int TagNet_MenuInput(void) {
    int value;SDL_LockSpinlock(&uiLock);value=status.phase!=4 || hostMenu;SDL_UnlockSpinlock(&uiLock);
    return TagNet_Enabled() && value;
}
/* Private preview process only. Queue KOs by simulation frame so replays
   replace predictions and only confirmed events reach the console. */
int TagNet_FfaListener(void){
 return checkpointObserver && replayLoaded && TagNet_PersistentFfa();
}
int TagNet_PersistentFfa(void){
 return getenv("BT3_PERSISTENT_FFA") && getenv("BT3_LOCAL_RELAY_DEMO") && independent_seat();
}
/* Only the producer changes assignments. Pad byte 7 is unused by the
   relay, native CPU, taunts and model swaps. Repeat the full lineup every
   frame so a checkpoint receiver does not need earlier team events. */
typedef struct {
 unsigned teams,limit,balance,active,bots,human,winner,team[10],points[5],pick[10],poll;
} ServerRules;
static ServerRules rules;
static void publish_rules(void);
static struct {unsigned mask;int credit[TN_PLAYERS],owner[TN_PLAYERS],slot[TN_PLAYERS],linger[TN_PLAYERS];} ffaKo[RING];
static unsigned respawnAt[TN_PLAYERS];
static int ffa_bot_owned(int slot);
static unsigned ffaKills[TN_PLAYERS],ffaDeaths[TN_PLAYERS];
void TagNet_FfaKo(int victim,int source,int slot,int linger,int credit){
 if((!host && role!=1) || !TagNet_PersistentFfa() || (unsigned)victim>=TN_PLAYERS)return;
 ffaKo[frame%RING].credit[victim]=credit;
 ffaKo[frame%RING].slot[victim]=slot;
 ffaKo[frame%RING].linger[victim]=linger;
 ffaKo[frame%RING].mask|=1u<<victim;
 ffaKo[frame%RING].owner[victim]=source==victim || (unsigned)source>=TN_PLAYERS?-1:source;
}
int TagNet_FfaPostKo(void){
 if(!host || !TagNet_PersistentFfa())return 0;
 for(int i=0;i<TN_PLAYERS;i++)if(ffaDeaths[i])return 1;
 return 0;
}
static TagFfaBoard ffaBoard;
static char ffaNames[TN_PLAYERS][128];
static int ffaNamed[TN_PLAYERS];
static unsigned ffaSequence;
int TagNet_RoundMenu(int field){
    return field==0?ffaBoard.teams:field==1?menuLimit:field==2?viewing_ffa():ffaBoard.winner;
}
static void ffa_broadcast_score(int,int);
int TagNet_FfaBoard(TagFfaBoard *out){
 SDL_LockSpinlock(&uiLock);
 *out=ffaBoard;
 memcpy(out->names,ffaNames,sizeof(ffaNames));
 SDL_UnlockSpinlock(&uiLock);
 return out->count!=0;
}
static void ffa_score(unsigned at){
 for(int v=0;v<TN_PLAYERS;v++)if(ffaKo[at%RING].mask&(1u<<v)){
  if(host && rules.winner)return;
  int k=ffaKo[at%RING].owner[v];
  int credit=ffaKo[at%RING].credit[v];
  if(rules.teams && (credit<=0 || credit>(int)rules.teams))k=-1;
  int slot=ffaKo[at%RING].slot[v];
  /* Only the pad producer schedules a confirmed KO. Vacancies travel in
     recorded inputs, so late joiners never need a local countdown. */
  if((unsigned)slot<TN_PLAYERS && (ffa_bot_owned(slot) || (host && slot>=2))){
   unsigned hold=ffaKo[at%RING].linger[v]?600u:0u;
   respawnAt[slot]=frame+inputDelay+hold+600;
   fprintf(stderr,"FFA KO slot=%d body=%u hide=%u\n",slot,hold,respawnAt[slot]-600);
   fprintf(stderr,"FFA fighter return slot=%d confirmed=%u due=%u\n",slot,at,respawnAt[slot]);
  }
  if(!host)continue;
  if(k>=0){
   unsigned score=++ffaKills[k];
   if(rules.teams)score=++rules.points[credit-1];
   if(rules.limit && score>=rules.limit){
    rules.winner=k+1;
    fprintf(stderr,"FFA round won actor=%d team=%d score=%u frame=%u\n",k,credit,score,at);
   }
  }
  ffaDeaths[v]++;
  ffa_broadcast_score(k,v);
  fprintf(stderr,"FFA score frame=%u killer=%d victim=%d kills=%u deaths=%u\n",
          at,k,v,k>=0?ffaKills[k]:0,ffaDeaths[v]);
 }
}
int TagNet_FfaBeamProbe(void){
 const char *arg=getenv("BT3_FFA_KO_PROBE");
 if(!arg || *arg!='2')return 0;
 return frame==2401?1:frame==2421?2:0;
}
int TagNet_FfaProbe(void){
 if(!getenv("BT3_FFA_KO_PROBE"))return 0;
 unsigned at=frame;
 if(checkpointObserver){
  if(!replayLoaded || frame<=replayBase)return 0;
  at=replayTail.boundary+(frame-replayBase);
 }
 return at==3601 || at==5101;
}
void TagNet_FfaProbeReport(int k,int v,int enemy,int hp,int x,int z){
 fprintf(stderr,"FFA respawn test: source=%u killer=%d victim=%d enemy=%d hp=%d x=%d z=%d\n",
         checkpointObserver?(unsigned)replayTail.boundary+(frame-replayBase):frame,k,v,enemy,hp,x,z);
}
int TagNet_TestCase(void) {const char *s=getenv("BT3_TAG_NET_CASE");return s?atoi(s):0;}
static int test_practice_round(void) {
    const char *s=getenv("BT3_TAG_TEST_ROUNDS");int rounds=s?atoi(s):1;
    return rounds>0 && rounds<=20 && (roundId&1) && roundId/2<(unsigned)rounds;
}
/* Opt-in room regression: the mode the host chooses by itself (BT3_TAG_PARTY_FLOW) and, for Team Battle, the
   number of teams (BT3_TAG_TEST_TEAMS). */
static int test_flow(void) {
    const char *s=getenv("BT3_TAG_TEST_TEAMS");int n=s?atoi(s):2;
    chosenTeams=n>=2 && n<=TAG_SQUAD_TEAMS?n:2;return atoi(getenv("BT3_TAG_PARTY_FLOW"));
}
int TagNet_TestCombatPads(void) {
    return TagNet_TestCase()==103 && getenv("BT3_CHECKPOINT_DIRECT_PRODUCER_TEST") &&
           getenv("BT3_CHECKPOINT_COMBAT_INPUT")!=NULL;
}
int TagNet_TestInputs(void) {return getenv("BT3_TAG_TEST_INPUT")!=NULL && (!checkpoint_observer_apply() || replayLoaded);}
void TagNet_TestCheck(int passed,int id) {
    fprintf(stderr,"tagnet test: %s %d\n",passed?"PASS":"FAIL",id);
    if(!passed){phase=5;go=0;resim=0;gPortResim=0;}
}
/* A joining GPU client must replay faster than real time. Rendering/pacing
   archived practice would leave it permanently behind an active host. */
/* A member who watches a lobby match is outside the barrier, so only its own copy can bring it back after a
   hitch: two seconds behind the confirmed inputs it runs without picture or pacing until it is level again. */
static int catching_up(void) {
    static int on;static unsigned from;unsigned behind;
    if(!config.party || config.practice || phase!=4 || !begun || role<0 || role>=TN_PLAYERS || predicts())return on=0;
    behind=confirmed()>frame?confirmed()-frame:0;
    if(!on && behind>120){on=1;from=behind;}
    else if(on && behind<8){on=0;fprintf(stderr,"tagnet: caught up at frame %u after falling %u blanks behind\n",frame,from);}
    return on;
}
/* Receiver-only presentation policy. Confirmed replay remains the sole input
   source. Rendering/audio and display pacing resume once its gap is small. */
extern unsigned Port_CheckpointSourceTick(void);extern int Port_CheckpointContinuationEnd(void);
/* Stage intro can enter before the observer has finished receiving.
   Suppress only this local camera sequence, never the resource barrier. */
int TagNet_ReplacementIntro(void){
 int fighters=config.size[0]+config.size[1];
 if(fighters!=4 && fighters!=10)return TagNet_PreparingReplacement();
 return !host && !replayLoaded && !replayError && checkpoint_observer_apply() &&
        fast_receiver_test();
}
int TagNet_PreparingReplacement(void){
 return phase==4 && begun && go && loaded && !replayLoaded && !replayError &&
        peers[0].checkpointDone==1 && checkpoint_observer_apply() &&
        fast_receiver_test();
}
static SDL_AtomicInt receiverPace;
int TagNet_ReceiverPictureLimit(void){
    /* Prefer fewer interpolated pictures to skipping the whole battle tick. */
    int trim=SDL_GetAtomicInt(&receiverPace);
    return trim>=250?1:trim>=100?2:trim>=50?3:0;
}
int TagNet_CheckpointCatchup(void){
 static int on;static uint64_t initial;uint64_t head,read,gap;
 if(!checkpoint_observer_apply() || replayError || phase!=4 || !replayLoaded)SDL_SetAtomicInt(&receiverPace,0);
 if(!checkpoint_observer_apply() || replayError || phase!=4)return on=0;
 if(!replayLoaded){
  /* Only advance the replacement's neutral preparation without presentation.
     Leave the real scene initialization and incoming state checks intact. */
  on=0;
  return TagNet_PreparingReplacement();
 }
 head=peers[0].feedHead;read=replayFeed.readMax>replayTail.boundary?replayFeed.readMax:replayTail.boundary;gap=head>read?head-read-1:0;
 /* Keep a seated local player near the confirmed input head. Hysteresis
    avoids toggling presentation on each ordinary packet arrival. */
 int tight=checkpointProofStatus==1 && getenv("BT3_LOCAL_RELAY_DEMO") &&
           getenv("BT3_RELAY_TIGHT_VIEW") && getenv("BT3_RELAY_RESPONSIVE");
 /* A normal burst of packets should not drop complete battle pictures.
    Trim local waits gradually, leaving host speed and input ticks alone. */
 int trim=0;
 if(tight && gap>2){
  /* When several confirmed inputs are already queued, show one genuine
     picture per tick and spend the interpolation budget on draining them. */
  trim=gap>=7?500:gap==6?250:gap==5?100:gap==4?50:20;
 }
 if(tight && frame%120==0 && !on && getenv("BT3_RELAY_TIMING"))
  fprintf(stderr,"checkpoint pacing: frame=%u host_speed=%d gap=%llu trim_per_mille=%d\n",frame,config.speed,(unsigned long long)gap,trim);
 if(!on && gap>(tight?10u:120u)){on=1;initial=gap;fprintf(stderr,"checkpoint presentation: CATCHUP gap=%llu; receiver display pacing skipped, confirmed inputs only\n",(unsigned long long)gap);}
 else if(on && gap<(tight?2u:8u)){on=0;fprintf(stderr,"checkpoint presentation: LIVE gap=%llu initial_gap=%llu; normal display pacing restored\n",(unsigned long long)gap,(unsigned long long)initial);}
 SDL_SetAtomicInt(&receiverPace,on?0:trim);
 return on;
}
static void checkpoint_presentation(void){gPortResim=TagNet_CheckpointCatchup();}
int TagNet_Resim(void) { return resim || (lateJoining && TagNet_IsPractice() && !local_produces(frame) && frame+60<replayTarget) || catching_up(); }
int TagNet_Stopped(void) { return TagNet_Enabled() && phase==5; }
static void say(const char *s) { snprintf(message,sizeof(message),"%s",s);fprintf(stderr,"tagnet: %s\n",s); }
/* Loss messages name the seat and the cause and say what happens next. The log keeps the English sentence,
   the player reads the game's language. */
static const char *const goneText[GONE_CAUSES]={"Player %d left.","Player %d was removed by the host.","Player %d stopped responding.",
    "Player %d could not finish loading.","Player %d's connection could not keep up.","Lost the connection to Player %d."};
static const char *const hostGoneText[GONE_CAUSES]={"The host left. The room is closed.","","The host stopped responding. The room is closed.",
    "","","Lost the connection to the host. The room is closed."};
static const char *const removedText[GONE_CAUSES]={"","The host removed you from the lobby.",
    "Your game stopped responding, so the host removed you. Join again for the next match.",
    "Your game took too long to load, so the match started without you. Join again for the next match.",
    "Your connection could not keep up, so the host removed you. Join again for the next match.",""};
static void announce(const char *cause,int seat,const char *next,int stop) {
    char en[192],local[192];int n;
    if(phase==5)return;
    n=snprintf(en,sizeof(en),cause,seat+1);if(next && n>0 && n<(int)sizeof(en)-1)snprintf(en+n,sizeof(en)-n," %s",next);
    n=snprintf(local,sizeof(local),Port_TagText(cause),seat+1);if(next && n>0 && n<(int)sizeof(local)-1)snprintf(local+n,sizeof(local)-n," %s",Port_TagText(next));
    snprintf(message,sizeof(message),"%s",local);fprintf(stderr,"tagnet: %s\n",en);
    if(stop){phase=5;go=0;resim=0;gPortResim=0;room_stopped();}
    if(stop || phase>=3 || hostMenu)Port_UiNotice(local);
}
static void ffa_closed(Peer *);
static void ffa_finish_confirmation(void);
static void close_peer(Peer *p) { ffa_closed(p);checkpoint_wire_drop(p);ffa_finish_confirmation();custom_drop(p);if(p->fd!=TN_BAD)closesocket(p->fd);memset(p,0,sizeof(*p));p->fd=TN_BAD;p->ping=-1; }
static int blocked(void) {
#ifdef _WIN32
    return WSAGetLastError()==WSAEWOULDBLOCK || WSAGetLastError()==WSAEINPROGRESS;
#else
    return errno==EAGAIN || errno==EWOULDBLOCK || errno==EINPROGRESS;
#endif
}
static void nonblock(tn_socket fd) {
    int on=1;
#ifdef _WIN32
    u_long one=1;ioctlsocket(fd,FIONBIO,&one);
#else
    fcntl(fd,F_SETFL,fcntl(fd,F_GETFL,0)|O_NONBLOCK);
#endif
    setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,(const char *)&on,sizeof(on));
}
static uint32_t get32(const void *p) { uint32_t v;memcpy(&v,p,4);return ntohl(v); }
static void put32(void *p,uint32_t v) { v=htonl(v);memcpy(p,&v,4); }
static unsigned player_mask(void) {
    unsigned mask=0;int i;
    if(config.party && config.practice){for(i=0;i<TN_PLAYERS;i++)if(config.lobby.members[i].present)mask|=1u<<i;return mask;}
    for(i=0;i<config.size[0]+config.size[1];i++)if(config.owner[i]>=0 && config.owner[i]<TN_PLAYERS)mask|=1u<<config.owner[i];
    return mask;
}
static int popcount(unsigned mask) {int n=0;for(;mask;mask>>=1)n+=mask&1;return n;}
static int spectators(void) {
    int i,n=role==TN_OBSERVER;
    if(!host)return roomSpectators;
    if(config.party) {
        unsigned mask=player_mask();n=0;
        for(i=0;i<TL_MEMBERS;i++)if(partyRoom.members[i].present && !(mask&(1u<<i)))n++;
        return n;
    }
    for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role==TN_OBSERVER)n++;
    return n;
}
/* Keep the loading picture through local fighter replacement. This clock
   only affects the UI. Catch-up, admission and the match keep running. */
static Uint64 ffaRevealAt,ffaModelReadyAt;
static int ffa_seat_settled(void);
static int ffa_loading_arena(void){
    if(!checkpointObserver || phase<3 || config.stage<0 || config.stage>=99 ||
       !getenv("BT3_PERSISTENT_FFA")){
        ffaRevealAt=ffaModelReadyAt=0;
        return -1;
    }
    if(!replayLoaded){
        ffaRevealAt=ffaModelReadyAt=0;
        return config.stage;
    }
    if(viewing_ffa() || replayError)return -1;
    Uint64 now=SDL_GetTicks();
    if(!ffaRevealAt)ffaRevealAt=now+2000;
    /* Fighter admission can finish after replay. Allow two tenths for
       the first settled pose. Already prepared seats may skip rebinding. */
    if(ffaModelReadyAt){
        if(now<ffaModelReadyAt)return config.stage;
    }else if(now<ffaRevealAt+6000 || (now<ffaRevealAt+90000 && !ffa_seat_settled())){
        return config.stage;
    }
    return now<ffaRevealAt?config.stage:-1;
}
static int loadingArena = -1;
int TagNet_LoadingArena(void) {
    int value;
    SDL_LockSpinlock(&uiLock);
    value=loadingArena;
    SDL_UnlockSpinlock(&uiLock);
    return value;
}
static void publish(void) {
    unsigned mask=host?player_mask():(unsigned)roomMask;
    SDL_LockSpinlock(&uiLock);
    loadingArena=ffa_loading_arena();
    status.phase=phase;status.role=role;status.host=host;status.connected=popcount(mask);status.playerMask=mask;
    memcpy(status.ready,ready,sizeof(ready));status.spectators=spectators();
    status.config=config;status.frame=frame;status.view=watchActor;status.freeCam=freeCam;
    status.syncing=customSync && phase==2;
    for(int i=0;i<TN_FIGHTERS;i++) {
        snprintf(status.customName[i],sizeof(status.customName[i]),"%s",customPicks[i].set?customPicks[i].name:"");
        status.customLocal[i]=customPicks[i].set?customPicks[i].local:-1;
    }
    snprintf(status.message,sizeof(status.message),"%s",message);
    SDL_UnlockSpinlock(&uiLock);
}
void TagNet_Status(TagNetStatus *out) { SDL_LockSpinlock(&uiLock);*out=status;SDL_UnlockSpinlock(&uiLock); }
void TagNet_Start(int r,const char *address,int port) {
    SDL_LockSpinlock(&uiLock);pendingRole=r;pendingPort=port;
    snprintf(pendingAddress,sizeof(pendingAddress),"%s",address);pendingStart=1;SDL_UnlockSpinlock(&uiLock);
}
void TagNet_Edit(const TagNetConfig *c) { SDL_LockSpinlock(&uiLock);pendingConfig=*c;pendingEdit=1;SDL_UnlockSpinlock(&uiLock); }
int TagNet_CustomLocal(int character) {
    int i;for(i=0;i<PORT_WARRIOR_PLAYABLE_MAX;i++)
        if(customLocalRoom[i]>=PORT_WARRIOR_SESSION_FIRST && customLocalRoom[i]==character)
            return PortWarriors_LocalCharacter(i);
    return character;
}
void TagNet_ChooseCustom(int index,int fighter,unsigned revision,const TlLoadout *selection,int cpuLevel) {
    if(!selection)return;
    SDL_LockSpinlock(&uiLock);pendingCustom=index;pendingCustomFighter=fighter;
    pendingCustomRevision=revision;pendingCustomSelection=*selection;pendingCustomCpu=cpuLevel;SDL_UnlockSpinlock(&uiLock);
}
void TagNet_Ready(int r) { SDL_LockSpinlock(&uiLock);pendingReady=r!=0;SDL_UnlockSpinlock(&uiLock); }
void TagNet_SwitchRole(int playing,int fighter) {
    SDL_LockSpinlock(&uiLock);pendingSwitch=playing!=0;pendingFighter=fighter;SDL_UnlockSpinlock(&uiLock);
}
void TagNet_Leave(void) { SDL_LockSpinlock(&uiLock);pendingLeave=1;SDL_UnlockSpinlock(&uiLock); }
void TagNet_Watch(int a,int f) { SDL_LockSpinlock(&uiLock);watchActor=a<0?0:a>9?9:a;freeCam=f!=0;SDL_UnlockSpinlock(&uiLock); }
static int manual_relay_slot(void);
int TagNet_View(void) {
    int a;static unsigned previous;unsigned buttons;unsigned char pad[PAD];
    /* Private player cameras follow the controller, not the spectator
       roster index. Do not also consume combat buttons as camera input. */
    int slot=manual_relay_slot();
    if(slot>=0)return TN_FIGHTERS+slot;
    if(TagNet_PersistentFfa())return 0; /* Select belongs to PortSpectator. */
    if(TagNet_Observer()) {
        memcpy(pad,idle,PAD);Port_PadRead(0,pad);buttons=(~(pad[0]|pad[1]<<8))&0xffff;
        SDL_LockSpinlock(&uiLock);
        if((buttons&~previous)&0x100)watchActor=(watchActor+config.size[0]+config.size[1]-1)%(config.size[0]+config.size[1]);
        if((buttons&~previous)&0x200)watchActor=(watchActor+1)%(config.size[0]+config.size[1]);
        if((buttons&~previous)&1)freeCam=!freeCam;
        previous=buttons;SDL_UnlockSpinlock(&uiLock);
    }
    SDL_LockSpinlock(&uiLock);a=watchActor;SDL_UnlockSpinlock(&uiLock);
    if(TagNet_Observer() && getenv("BT3_TAG_NET_WATCH_TEST"))a=(frame/60)%(config.size[0]+config.size[1]);
    return a;
}
int TagNet_SpeedMilli(void) {
    int speed;extern int Port_GameSpeed(void);
    SDL_LockSpinlock(&uiLock);speed=status.phase>=2 && status.phase<=4?status.config.speed:0;SDL_UnlockSpinlock(&uiLock);
    int base=(speed>=50 && speed<=200?speed:Port_GameSpeed())*10;
    return base+(speed?base*SDL_GetAtomicInt(&receiverPace)/1000:0);
}
int TagNet_Option(int id,int fallback) {
    int value=fallback;
    /* Renderer and game thread both read these. Publish one immutable rules
       snapshot rather than let the renderer race a room edit or teardown. */
    SDL_LockSpinlock(&uiLock);
    if(!hostMenu && status.phase>=3 && status.phase<=4 && id>=0 && id<TN_OPTIONS && !TagOption_IsPresentation(id))value=status.config.options[id];
    SDL_UnlockSpinlock(&uiLock);return value;
}
static int ffaReserved;
static unsigned char ffaReservedHash[32];
void TagNet_CopyConfig(unsigned addr) {
    TagNetConfig *out=(TagNetConfig *)(uintptr_t)addr;
    memcpy(out,&config,sizeof(config));
    /* Reserve a controller only in the battle copy, never in lobby readiness. */
    if(preview_ten()){
        for(int actor=0;actor<10;actor++){
            int row=(actor&1)*5+actor/2;
            out->owner[row]=actor;
            if(ffaReserved && actor>=2 && actor<2+(int)relay_count()){
                out->chara[row]=PORT_WARRIOR_SESSION_FIRST;out->costume[row]=0;
            }
        }
        return;
    }
    int nextController=2;
    if(independent_seat())for(int i=0;i<out->size[0]+out->size[1];i++)
        if(out->owner[i]<0){
            out->owner[i]=nextController++;
            if(ffaReserved){out->chara[i]=PORT_WARRIOR_SESSION_FIRST;out->costume[i]=0;}
            if(nextController==2+(int)relay_count())break;
        }
}
void TagNet_Audit(int actor,unsigned addr,unsigned size) {
    unsigned i,*p=(unsigned *)(uintptr_t)addr;
    ND_Audit(actor,p,size);
    if(recordOn) {
        if(actor==-1 && size==sizeof(recording.head))memcpy(recording.head,p,size);
        else if(actor==-2 && size==sizeof(recording.rnd))memcpy(recording.rnd,p,size);
        else if(actor>=0 && actor<REC_ACTORS && size==REC_ACTOR){memcpy(recording.actor[actor],p,size);if(recording.count<=(unsigned)actor)recording.count=(unsigned)actor+1;}
    }
    if(!getenv("BT3_TAG_NET_AUDIT"))return;
    fprintf(stderr,"audit frame=%u actor=%d:",frame,actor);
    for(i=0;i<size/4;i++)fprintf(stderr," %08x",p[i]);fputc('\n',stderr);
}

static uint64_t build_identity(void) {
    extern unsigned long long TagNet_BuildIdentity(void);
    return TagNet_BuildIdentity();
}
static int valid(const TagNetConfig *c) {
    int i,n,owners[TN_PLAYERS]={0};
    if(c->speed<50 || c->speed>200)return 0;
    if(c->disc!=PortGame_IsBT4() || c->revision<=0 || c->size[0]<1 || c->size[0]>5 || c->size[1]<1 || c->size[1]>5 ||
       c->stage<0 || c->stage>=PortGame_StageCount() || c->stage==35 || !PortGame_HasMusic(c->music) || c->time<0 || c->time>5 || c->cpu<0 || c->cpu>4)return 0;
    if(c->party<0 || c->party>1 || c->practice<0 || c->practice>1 || c->mode<0 || c->mode>TL_TOURNAMENT || c->preset<0 || c->preset>127 || c->heal<0 || c->heal>4)return 0;
    if(c->party)for(i=0;i<TL_MEMBERS;i++) {
        const TlMember *m=&c->lobby.members[i];int k;
        if(m->present<0 || m->present>1 || !PortGame_IsOnlineCharacter(m->loadout.chara) ||
           m->loadout.costume<0 || m->loadout.costume>=PortGame_Costumes(m->loadout.chara))return 0;
        for(k=0;k<8;k++)if(m->loadout.items[k]<0 || m->loadout.items[k]>350)return 0;
    }
    n=c->size[0]+c->size[1];
    if(c->party && c->mode==TL_TOURNAMENT && !c->practice) {
        int counts[4]={0};for(i=0;i<n;i++){int t=c->lobby.draft.team[i];if(t<0 || t>3 || ++counts[t]>5)return 0;}
    }
    /* Team Battle in a lobby: two teams are the two columns; three to five stand as the layout rule says. */
    if(c->party && !c->practice && c->mode==TL_TEAM && !TlTeams_Valid(c->lobby.draft.teams,n,c->size[0],c->lobby.draft.team))return 0;
    for(i=0;i<n;i++) {
        int k;
        if(!PortGame_IsOnlineCharacter(c->chara[i]) || c->costume[i]<0 || c->costume[i]>=PortGame_Costumes(c->chara[i]) || c->owner[i]<-1 || c->owner[i]>=TN_PLAYERS)return 0;
        if(c->cpuLevel[i]<-1 || c->cpuLevel[i]>4)return 0;
        for(k=0;k<8;k++)if(c->items[i][k]<0 || c->items[i][k]>350)return 0;
        if(c->owner[i]>=0)owners[c->owner[i]]++;
    }
    for(i=0;i<TN_OPTIONS;i++)if(c->options[i]<tagOptionInfo[i].min || c->options[i]>tagOptionInfo[i].max)return 0;
    for(i=0;i<TN_PLAYERS;i++)if(owners[i]>1)return 0;
    return 1;
}
static void diagnostic_context(FILE *f) {
    int i,j;
    fprintf(f,"config revision=%d disc=%d seed=%d stage=%d music=%d time=%d cpu=%d sizes=%d,%d party=%d practice=%d mode=%d preset=%d heal=%d speed=%d\n",config.revision,config.disc,config.seed,config.stage,config.music,config.time,config.cpu,config.size[0],config.size[1],config.party,config.practice,config.mode,config.preset,config.heal,config.speed);
    for(i=0;i<TN_FIGHTERS;i++){fprintf(f,"roster=%d chara=%d costume=%d owner=%d cpu=%d items=",i,config.chara[i],config.costume[i],config.owner[i],config.cpuLevel[i]);for(j=0;j<8;j++)fprintf(f,"%d,",config.items[i][j]);fputc('\n',f);}
    if(TagNet_TeamRoom(&config)){fprintf(f,"teams=%d slot_teams",config.lobby.draft.teams);for(i=0;i<config.size[0]+config.size[1];i++)fprintf(f," %d",config.lobby.draft.team[i]);fputc('\n',f);}
    fprintf(f,"options");for(i=0;i<TN_OPTIONS;i++)fprintf(f," %d",config.options[i]);fputc('\n',f);
}
static void diagnostic_dump(unsigned at,uint64_t remote,int peerRole) {
    unsigned t,start=at>60?at-60:0,end=at>~0u-60?~0u:at+60;
    if(end>frame)end=frame;
    for(t=start;t<=end;t++) {
        unsigned k,actualMask=0,usedMask=0;unsigned char u[TN_PLAYERS][PAD]={{0}},a[TN_PLAYERS][PAD]={{0}};
        for(k=0;k<TN_PLAYERS;k++) {
            if(inputStamp[k][t%RING]==t){actualMask|=1u<<k;memcpy(a[k],inputs[k][t%RING],PAD);}
            if((int)k==role && (actualMask&(1u<<k))){usedMask|=1u<<k;memcpy(u[k],a[k],PAD);}
            else if(usedStamp[t%RING]==t && (int)k!=role){usedMask|=1u<<k;memcpy(u[k],used[k][t%RING],PAD);}
        }
        ND_Inputs(t,usedMask,actualMask,&u[0][0],&a[0][0]);if(t==~0u)break;
    }
    ND_Dump(at,digest[at%RING],remote,identity,dataIdentity,host,role,peerRole,diagnostic_context);
}
static void failed(const char *s) { if(phase==5)return;report_write();say(s);phase=5;go=0;resim=0;gPortResim=0;Port_UiNotice(Port_TagText(s));room_stopped(); }
static const Record *record_at(unsigned at) {
    const Record *r=&records[(at/REC_EVERY)%REC_KEEP];
    return at!=~0u && at%REC_EVERY==0 && r->set && r->at==at?r:NULL;
}
static void report_fill(Report *r,unsigned at,unsigned agreed) {
    const Record *a;
    memset(r,0,sizeof(*r));r->have=1;r->at=at;r->agreed=agreed;r->seat=(unsigned)role;
    if(digestStamp[at%RING]==at)r->hash=digest[at%RING];
    if(agreed!=~0u && digestStamp[agreed%RING]==agreed)r->hashAgreed=digest[agreed%RING];
    if((a=record_at(at)))r->differing=*a;
    if((a=record_at(agreed)))r->same=*a;
}
static unsigned record_put(unsigned char *b,const Record *r) {
    unsigned n=r->set?r->count:0;
    put32(b,r->at);put32(b+4,r->set);put32(b+8,n);memcpy(b+12,r->head,REC_HEAD);memcpy(b+12+REC_HEAD,r->rnd,8);
    memcpy(b+REC_FIXED,r->actor,(size_t)n*REC_ACTOR);return REC_FIXED+n*REC_ACTOR;
}
static unsigned record_get(Record *r,const unsigned char *b,unsigned size) {
    unsigned n;
    memset(r,0,sizeof(*r));if(size<REC_FIXED)return 0;
    r->at=get32(b);r->set=get32(b+4)!=0;n=get32(b+8);if(n>REC_ACTORS || size<REC_FIXED+n*REC_ACTOR)return 0;
    r->count=n;memcpy(r->head,b+12,REC_HEAD);memcpy(r->rnd,b+12+REC_HEAD,8);memcpy(r->actor,b+REC_FIXED,(size_t)n*REC_ACTOR);return REC_FIXED+n*REC_ACTOR;
}
static void report_send(Peer *p,const Report *r) {
    static unsigned char b[32+2*(REC_FIXED+REC_ACTORS*REC_ACTOR)];unsigned n=32;
    put32(b,roundId);put32(b+4,r->at);put32(b+8,r->agreed);put32(b+12,r->seat);
    put32(b+16,(unsigned)(r->hash>>32));put32(b+20,(unsigned)r->hash);put32(b+24,(unsigned)(r->hashAgreed>>32));put32(b+28,(unsigned)r->hashAgreed);
    n+=record_put(b+n,&r->differing);n+=record_put(b+n,&r->same);
    send_packet(p,TN_REPORT,b,n);flush(p);
}
static int report_parse(Report *r,const unsigned char *b,unsigned size) {
    unsigned n=32,k;
    memset(r,0,sizeof(*r));if(size<32)return 0;
    r->at=get32(b+4);r->agreed=get32(b+8);r->seat=get32(b+12);
    r->hash=(uint64_t)get32(b+16)<<32|get32(b+20);r->hashAgreed=(uint64_t)get32(b+24)<<32|get32(b+28);
    if(!(k=record_get(&r->differing,b+n,size-n)))return 0;
    n+=k;if(!(k=record_get(&r->same,b+n,size-n)) || n+k!=size)return 0;
    r->have=1;return 1;
}
/* Beside the settings file (plat_settings.c: $BT3_SETTINGS, or the folder the game runs in). */
static void report_place(void) {
    const char *s=getenv("BT3_SETTINGS"),*c,*cut=NULL;
    if(s)for(c=s;*c;c++)if(*c=='/' || *c=='\\')cut=c;
    if(cut)snprintf(reportPath,sizeof(reportPath),"%.*stagnet-report.txt",(int)(cut-s+1),s);
    else {
        char *here=SDL_GetCurrentDirectory();
        snprintf(reportPath,sizeof(reportPath),"%stagnet-report.txt",here?here:"");SDL_free(here);
    }
}
static const char *const recordField[REC_VALUES+8]={"chara","costume","hp","max hp","ki","blast","action","target","player","lock-off","clash","fused","controller",
    "next controller","fusion seconds","swap seconds","revive","helper","assist","power","team","pos x","pos y","pos z","pos w","rot x","rot y","rot z","rot w"};
static void report_actor(FILE *f,const char *who,const Record *r,unsigned i) {
    int v[REC_VALUES];float q[8];
    if(!r->set || i>=r->count){fprintf(f,"    %-10s (no record)\n",who);return;}
    memcpy(v,r->actor[i],REC_VALUES*4);memcpy(q,r->actor[i]+REC_VALUES*4,32);
    fprintf(f,"    %-10s chara %d costume %d hp %d/%d ki %d blast %d action %d target %d player %d lock-off %d clash %d fused %d controller %d next %d seconds %d swap %d"
        " revive %d helper %d assist %d power %d team %d pos %.3f %.3f %.3f rot %.3f %.3f %.3f\n",who,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15],
        v[16],v[17],v[18],v[19],v[20]+1,(double)q[0],(double)q[1],(double)q[2],(double)q[4],(double)q[5],(double)q[6]);
}
static void report_blank(FILE *f,const char *title,unsigned at,const Record *mine,const Record *theirs,int both) {
    unsigned i,k,n=mine->count>theirs->count?mine->count:theirs->count;int h[REC_HEAD/4];
    if(at==~0u){fprintf(f,"\n%s: none among the last %d compared blanks\n",title,REC_KEEP-1);return;}
    fprintf(f,"\nBlank %u (%s)\n",at,title);
    if(mine->set){memcpy(h,mine->head,REC_HEAD);fprintf(f,"  this copy:  %d fighters, %d teams, winning team %d, sequence state %d, battle clock %d, generator %02x%02x%02x%02x%02x%02x%02x%02x\n",h[0],h[4],h[5]+1,h[1],h[2],
        mine->rnd[7],mine->rnd[6],mine->rnd[5],mine->rnd[4],mine->rnd[3],mine->rnd[2],mine->rnd[1],mine->rnd[0]);}
    else fprintf(f,"  this copy:  no record kept for this blank\n");
    if(theirs->set){memcpy(h,theirs->head,REC_HEAD);fprintf(f,"  other copy: %d fighters, %d teams, winning team %d, sequence state %d, battle clock %d, generator %02x%02x%02x%02x%02x%02x%02x%02x\n",h[0],h[4],h[5]+1,h[1],h[2],
        theirs->rnd[7],theirs->rnd[6],theirs->rnd[5],theirs->rnd[4],theirs->rnd[3],theirs->rnd[2],theirs->rnd[1],theirs->rnd[0]);}
    else fprintf(f,"  other copy: %s\n",both?"no record kept for this blank":"its record did not arrive");
    if(mine->set && theirs->set && (memcmp(mine->head,theirs->head,REC_HEAD) || memcmp(mine->rnd,theirs->rnd,8)))fprintf(f,"  differs: the header or the generator\n");
    for(i=0;i<n;i++) {
        fprintf(f,"  fighter %u\n",i+1);report_actor(f,"this copy",mine,i);report_actor(f,"other copy",theirs,i);
        if(mine->set && theirs->set && i<mine->count && i<theirs->count) {
            int any=0;
            for(k=0;k<REC_VALUES+8;k++)if(memcmp(mine->actor[i]+k*4,theirs->actor[i]+k*4,4)){fprintf(f,"%s%s",any?", ":"    differs: ",recordField[k]);any=1;}
            if(any)fputc('\n',f);
        }
    }
}
/* Writes the report once (when one is pending and this copy has a world); the other side's part is in it when
   it arrived in time. */
static void report_write(void) {
    FILE *f;time_t now=time(NULL);char stamp[32]="";struct tm *tm=localtime(&now);
    if(!reportUntil)return;
    reportUntil=0;
    if(!reportMine.have)return;
    report_place();
    if(tm)strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S",tm);
    if(!(f=fopen(reportPath,"w"))){fprintf(stderr,"tagnet: the mismatch report could not be written to %s\n",reportPath);reportPath[0]=0;return;}
    fprintf(f,"Tag Team online: the games went out of sync\n");
    fprintf(f,"Written %s by Player %d (%s), %s x86-64\n",stamp,role+1,host?"host":"guest",
#ifdef _WIN32
        "Windows");
#else
        "Linux");
#endif
    fprintf(f,"Build identity %016llx, game data %016llx, protocol %d, %s\n",(unsigned long long)identity,(unsigned long long)dataIdentity,PROTOCOL,config.disc?"BT4":"BT3");
    fprintf(f,"Room: %s, %s, round %u, %d against %d fighters, players %03x, input delay %d, window %d\n",config.party?"lobby":"plain room",config.practice?"practice":"match",
        roundId,config.size[0],config.size[1],player_mask(),inputDelay,reach);
    if(TagNet_TeamRoom(&config)){int i;fprintf(f,"Teams: %d, by setup slot:",config.lobby.draft.teams);for(i=0;i<config.size[0]+config.size[1];i++)fprintf(f,"%s%d",i==config.size[0]?" / ":" ",config.lobby.draft.team[i]+1);fputc('\n',f);}
    fprintf(f,"This copy was at blank %u with every input up to blank %u.\n",frame,confirmed());
    fprintf(f,"\nFirst differing blank %u: this copy %016llx, ",reportMine.at,(unsigned long long)reportMine.hash);
    if(reportTheirs.have)fprintf(f,"Player %u %016llx\n",reportTheirs.seat+1,(unsigned long long)reportTheirs.hash);else fprintf(f,"the other copy's record did not arrive\n");
    if(reportMine.agreed!=~0u)fprintf(f,"Last agreed blank %u: digest %016llx\n",reportMine.agreed,(unsigned long long)reportMine.hashAgreed);
    report_blank(f,"last agreed",reportMine.agreed,&reportMine.same,&reportTheirs.same,reportTheirs.have);
    report_blank(f,"first differing",reportMine.at,&reportMine.differing,&reportTheirs.differing,reportTheirs.have);
    fclose(f);
    fprintf(stderr,"tagnet: mismatch report written to %s (%s)\n",reportPath,reportTheirs.have?"both copies":"this copy only");
}
/* The match stops, as before; the message also says where the report is. */
static void report_finish(void) {
    char en[640],local[640];const char *shown;int n;
    if(phase==5){reportUntil=0;return;}
    reportPath[0]=0;report_write();
    shown=reportPath;if(strlen(shown)>72)shown+=strlen(shown)-72;
    n=snprintf(en,sizeof(en),"The games went out of sync. Match stopped.");
    if(reportPath[0])snprintf(en+n,sizeof(en)-n," A report was saved: %s",reportPath);
    n=snprintf(local,sizeof(local),"%s",Port_TagText("The games went out of sync. Match stopped."));
    if(reportPath[0]){local[n++]=' ';n+=snprintf(local+n,sizeof(local)-n,Port_TagText("A report was saved: %s%s"),shown==reportPath?"":"...",shown);}
    if(host){unsigned char b[4];put32(b,GONE_DESYNC);broadcast(TN_LEAVE,b,4,NULL);}
    snprintf(message,sizeof(message),"%s",local);fprintf(stderr,"tagnet: %s\n",en);
    phase=5;go=0;resim=0;gPortResim=0;Port_UiNotice(local);room_stopped();
}
/* Two digests of one blank differ. This copy sends what its digest was made of and gives the other side two
   seconds to answer with its own (handle: TN_REPORT); then, or at once when the answer is there, the report is
   written and the match stops. */
static void desync(unsigned at,Peer *p) {
    unsigned t,agreed=~0u;
    if(reportUntil || phase==5)return;
    fprintf(stderr,"tagnet: divergence at %u with player %d: local %016llx, remote %016llx\n",at,host?p->role+1:1,(unsigned long long)digest[at%RING],(unsigned long long)p->hash[at%RING]);
    diagnostic_dump(at,p->hash[at%RING],p->role);
    reportUntil=SDL_GetTicks()+REPORT_MS;
    if(host && hostMenu)return; /* (no world here: the guests' reports pass through this host) */
    for(t=at;t>=REC_EVERY && at-t<REC_EVERY*(REC_KEEP-1);) {
        t-=REC_EVERY;
        if(digestStamp[t%RING]==t && p->hashStamp[t%RING]==t && p->hash[t%RING]==digest[t%RING]){agreed=t;break;}
    }
    report_fill(&reportMine,at,agreed);report_send(p,&reportMine);
}
static void send_packet(Peer *p,int type,const void *data,unsigned size) {
    if(p->fd==TN_BAD || p->gone)return;
    if(size>MAX_PACKET-8 || p->tn-p->off+size+8>QUEUE) {
        /* A lobby goes on without a member whose queue is full: pump() hands that seat to the CPU. */
        if(host && config.party && p->hello){p->gone=GONE_SLOW+1;return;}
        if(p->hello && host && p->role<TN_PLAYERS)announce(goneText[GONE_SLOW],p->role,"The match has stopped.",1);
        else if(p->hello && !host)failed("Your connection to the host could not keep up. The room is closed.");
        close_peer(p);return;
    }
    if(p->off){memmove(p->tx,p->tx+p->off,p->tn-p->off);p->tn-=p->off;p->off=0;}
    put32(p->tx+p->tn,size+8);put32(p->tx+p->tn+4,type);
    if(size)memcpy(p->tx+p->tn+8,data,size);p->tn+=size+8;
}
static void broadcast(int type,const void *data,unsigned size,Peer *except) {
    int i;for(i=0;i<PEERS;i++)if(peers[i].hello && &peers[i]!=except && !(type==TN_INPUT && peers[i].catching) &&
        !(peers[i].bootstrap && (type==TN_INPUT || type==TN_DIGEST || type==TN_CLOCKS)))send_packet(&peers[i],type,data,size);
}
/* One push of what is queued, without waiting, for a peer that is about to be closed. */
static void flush(Peer *p) {
    int n;
    if(p->fd==TN_BAD || p->connecting || p->off>=p->tn)return;
#ifdef _WIN32
    n=send(p->fd,(const char *)p->tx+p->off,(int)(p->tn-p->off),0);
#else
    n=send(p->fd,p->tx+p->off,p->tn-p->off,MSG_NOSIGNAL);
#endif
    if(n>0)p->off+=(unsigned)n;
}
/* Close a peer that was just told why. Only the sending side is shut; the socket is read out for half a
   minute before it is closed. Closing it at once, with input unread or with a game on the other end that
   wakes up and sends a moment later, resets the connection and the reason is never read. */
static void retire(Peer *p) {
    flush(p);
    if(p->fd!=TN_BAD && leavingCount<PEERS) {
        shutdown(p->fd,1);leaving[leavingCount].fd=p->fd;leaving[leavingCount++].until=SDL_GetTicks()+30000;p->fd=TN_BAD;
    }
    close_peer(p);
}
static void reap(int all) {
    int i;char skip[2048];
    for(i=0;i<leavingCount;i++) {
        int n,k=0;
        while((n=recv(leaving[i].fd,skip,sizeof(skip),0))>0 && ++k<64){}
        if(all || n==0 || (n<0 && !blocked()) || SDL_GetTicks()>leaving[i].until){closesocket(leaving[i].fd);leaving[i--]=leaving[--leavingCount];}
    }
}
/* A stopped host says so at once; its guests would otherwise wait on a room that is already over. */
static void room_stopped(void) {int i;if(!host)return;broadcast(TN_LEAVE,NULL,0,NULL);for(i=0;i<PEERS;i++)flush(&peers[i]);}
static void send_event(Peer *p,const PracticeEvent *e) {
    unsigned char b[4+sizeof(*e)];unsigned i;put32(b,roundId);
    for(i=0;i<sizeof(*e)/4;i++)put32(b+4+i*4,((const unsigned *)e)[i]);
    send_packet(p,TN_MEMBER,b,sizeof(b));
}
static void practice_event(int id,int present,int kind) {
    PracticeEvent e;int i;memset(&e,0,sizeof(e));e.at=frame+120;
    if(eventCount && e.at<practiceEvents[eventCount-1].at)e.at=practiceEvents[eventCount-1].at;
    e.member=id;e.present=present;e.kind=kind;e.generation=partyRoom.members[id].generation;e.fighter=partyRoom.members[id].loadout;
    if(!event_add(&e)){failed("Could not synchronize the lobby membership.");return;}
    for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].loaded)send_event(&peers[i],&e);
}
static void member_event(int id,int present) {if(present)disconnectedMask&=~(1u<<id);practice_event(id,present,0);}
static void record_history(unsigned end) {
    unsigned t,p;PracticeInput *next;
    if(!host || !TagNet_IsPractice() || end<=historyCount)return;
    if(end>historyCapacity) {
        unsigned size=historyCapacity?historyCapacity:8192;while(size<end)size*=2;
        if(size>8388608 || !(next=realloc(practiceHistory,(size_t)size*sizeof(*next)))){failed("The practice history is full. Reopen the lobby to continue.");return;}
        practiceHistory=next;historyCapacity=size;
    }
    for(t=historyCount;t<end;t++)for(p=0;p<TN_PLAYERS;p++) {
        if(inputStamp[p][t%RING]!=t){failed("The lobby input history is incomplete.");return;}
        memcpy(practiceHistory[t].pads[p],inputs[p][t%RING],PAD);
    }
    historyCount=end;
}
static void stream_history(Peer *p) {
    unsigned char b[16+16*sizeof(PracticeInput)];unsigned n,end;
    if(!host || !p->catching || !p->loaded || !TagNet_IsPractice())return;
    end=historyCount;if(end>p->replayAck+RING/2)end=p->replayAck+RING/2;
    while(p->replayCursor<end && p->tn-p->off<32768) {
        n=end-p->replayCursor;if(n>16)n=16;
        put32(b,roundId);put32(b+4,p->replayCursor);put32(b+8,n);put32(b+12,historyCount);
        memcpy(b+16,practiceHistory+p->replayCursor,n*sizeof(PracticeInput));
        send_packet(p,TN_HISTORY,b,16+n*sizeof(PracticeInput));p->replayCursor+=n;
    }
    if(p->replayCursor==historyCount && p->replayAck+120>=historyCount) {
        unsigned t;int who;p->catching=0;
        /* Bridge the last archived blank to the live stream before allowing
           this guest to produce inputs. No raw process state crosses the wire. */
        for(who=0;who<TN_PLAYERS;who++)for(t=historyCount;t<have[who];t++) {
            unsigned char data[12+PAD];put32(data,who);put32(data+4,t);put32(data+8,roundId);memcpy(data+12,inputs[who][t%RING],PAD);send_packet(p,TN_INPUT,data,sizeof(data));
        }
        member_event(p->role,1);
        fprintf(stderr,"tagnet: guest %d caught up to practice frame %u\n",p->role+1,historyCount);
    }
}
static void send_config(Peer *p) {
    unsigned char data[sizeof(config)];unsigned i;const TagNetConfig *c=&config;static TagNetConfig bad;
    if(customCatalog.count && !custom_peer_ready(p))return;
    if(getenv("BT3_TAG_TEST_BAD_TEAMS") && TagNet_TeamRoom(&config)) {
        /* Opt-in room regression: the guests are sent this room with nobody on its last team and must refuse it. */
        bad=config;for(i=0;i<10;i++)if(bad.lobby.draft.team[i]==bad.lobby.draft.teams-1)bad.lobby.draft.team[i]=0;
        c=&bad;
    }
    for(i=0;i<sizeof(config)/4;i++)put32(data+i*4,((const unsigned *)c)[i]);
    send_packet(p,TN_CONFIG,data,sizeof(data));
    custom_pick_snapshot(p);
}
static void send_tournament(Peer *p) {
    unsigned char b[sizeof(tournament)];unsigned i;
    for(i=0;i<sizeof(tournament)/4;i++)put32(b+i*4,((unsigned *)&tournament)[i]);
    if(p)send_packet(p,TN_BRACKET,b,sizeof(b));else broadcast(TN_BRACKET,b,sizeof(b),NULL);
}
static void ready_packet(void) {
    unsigned char data[4+4*TN_PLAYERS];int i;put32(data,config.revision);
    for(i=0;i<TN_PLAYERS;i++)put32(data+4+i*4,ready[i]);
    broadcast(TN_READY,data,sizeof(data),NULL);
}
static void apply_edit(const TagNetConfig *c) {
    int i;custom_pick_config(c);config=*c;config.revision++;if(!customSync)memset(ready,0,sizeof(ready));lastPeerState=-1;
    /* The room record follows the live draft: a copy of it (a join, a return to practice) never resets the teams. */
    if(config.party)partyRoom.draft=config.lobby.draft;
    if(config.party && !config.practice && !tournament.active)for(i=0;i<config.size[0]+config.size[1];i++)if(config.owner[i]>=0) {
        int p=config.owner[i];TlLoadout *f=&partyRoom.members[p].loadout;
        f->chara=config.chara[i];f->costume=config.costume[i];memcpy(f->items,config.items[i],sizeof(f->items));config.lobby.members[p].loadout=*f;
    }
    for(i=0;i<PEERS;i++)if(peers[i].hello)send_config(&peers[i]);ready_packet();
    if(config.party)send_tournament(NULL);
}
static void tournament_match(void) {
    TagNetConfig c=config;int team,k,n=0;c.lobby=partyRoom;
    if(tournament.active==1)for(team=0;team<2;team++) {
        int id=team?tournament.right[tournament.match]:tournament.left[tournament.match];
        c.size[team]=tournament.count[id];
        for(k=0;k<c.size[team];k++,n++) {
            TlLoadout *f=&tournament.fighters[id][k];int p=tournament.owner[id][k];
            c.chara[n]=f->chara;c.costume[n]=f->costume;memcpy(c.items[n],f->items,sizeof(f->items));
            c.owner[n]=p>=0 && partyRoom.members[p].present?p:-1;c.cpuLevel[n]=tournament.cpu[id][k];
        }
    }
    /* The room draft is not the current match's roster, including after the
       final. Describe the two actual opponents for the shared config check. */
    for(k=0;k<c.size[0]+c.size[1];k++)c.lobby.draft.team[k]=k<c.size[0]?0:1;
    c.time=0;
    if(c.preset==0)c.stage=tournament.match==6?27:4;
    if(c.preset==2)c.stage=tournament.match==6?6:28;
    apply_edit(&c);
}
static int begin_tournament(void) {
    TlDraft d;int i,k;unsigned seed=(unsigned)config.seed;
    memset(&d,0,sizeof(d));d.count=config.size[0]+config.size[1];d.difficulty=config.cpu;
    for(i=0;i<d.count;i++) {
        d.team[i]=config.lobby.draft.team[i];d.owner[i]=config.owner[i];d.cpu[i]=config.cpuLevel[i]<0?config.cpu:config.cpuLevel[i];
        d.fighters[i].chara=config.chara[i];d.fighters[i].costume=config.costume[i];memcpy(d.fighters[i].items,config.items[i],sizeof(d.fighters[i].items));
    }
    if(TlTournament_Build(&tournament,&d)!=TL_OK){say("Each tournament team needs between one and five fighters.");return 0;}
    for(i=tournament.entered;i<8;i++)for(k=0;k<tournament.count[i];k++) {
        int id;do{seed=seed*1664525u+1013904223u;id=(int)(seed%(unsigned)PortGame_CharacterCount());}while(!PortGame_IsOnlineCharacter(id));
        tournament.fighters[i][k].chara=id;tournament.fighters[i][k].costume=0;memset(tournament.fighters[i][k].items,0,sizeof(tournament.fighters[i][k].items));
    }
    fprintf(stderr,"tagnet: tournament teams ");for(i=0;i<d.count;i++)fputc('0'+d.team[i],stderr);fputc('\n',stderr);
    tournament_match();say("Tournament drawn. Ready for the next match, or skip a CPU match.");return 1;
}
static void end_practice(int mode) {
    unsigned char b[12];
    if(!host || !TagNet_IsPractice())return;
    if(!practiceEnd)practiceEnd=frame+60;
    if(mode>=0)chosenMode=mode;
    put32(b,roundId);put32(b+4,practiceEnd);put32(b+8,chosenMode);
    broadcast(TN_PRACTICE_END,b,sizeof(b),NULL);
}
/* The host removes one lobby member and the room goes on: an open seat on the setup page, a CPU from an
   agreed blank in a match (the membership event, the only part of this that reaches the simulation).
   The member is told why when it can still hear it, and everybody is told who and why. */
static void member_lost(Peer *p,int cause) {
    int old=p->role,t,k,cpu;unsigned char b[12];
    if(customSync && phase==2){failed("A player left during custom character sync. Reopen the room to retry.");return;}
    p->gone=0;
    if(removedText[cause][0]){put32(b,cause);send_packet(p,TN_LEAVE,b,4);retire(p);} else close_peer(p);
    if(old<1 || old>=TL_MEMBERS)return;
    partyRoom.members[old].present=0;
    for(t=0;t<8;t++)for(k=0;k<5;k++)if(tournament.owner[t][k]==old)tournament.owner[t][k]=-1;
    cpu=phase>=3 && !config.practice && (player_mask()&(1u<<old))!=0;
    if(phase==2) {
        TagNetConfig c=config;int i;memcpy(c.lobby.members,partyRoom.members,sizeof(c.lobby.members));
        for(i=0;i<TN_FIGHTERS;i++)if(c.owner[i]==old)c.owner[i]=-1;
        apply_edit(&c);
    } else if(phase>=3 && phase<=4){disconnectedMask|=1u<<old;member_event(old,0);}
    put32(b,old);put32(b+4,cause);put32(b+8,cpu);broadcast(TN_GONE,b,12,NULL);
    announce(goneText[cause],old,cpu?"Their fighter is now a CPU.":NULL,0);
}
static void peer_lost(Peer *p,int cause) {
    if(host && p->bootstrap){fprintf(stderr,"checkpoint observer: DETACHED mask=%u frame=%u cause=%d; source continues\n",input_mask(),frame,cause);close_peer(p);return;}
    if(host && config.party && p->hello){member_lost(p,cause);return;}
    if(p->hello && (!host || p->role<TN_PLAYERS)) {
        if(host && phase==2) {
            TagNetConfig c=config;int i,old=p->role;
            close_peer(p);
            for(i=0;i<TN_FIGHTERS;i++)if(c.owner[i]==old)c.owner[i]=-1;
            apply_edit(&c);announce(goneText[cause],old,"Their fighter is now a CPU.",0);return;
        }
        if(host)announce(goneText[cause],p->role,"The match has stopped.",1);
        else failed(hostGoneText[cause][0]?hostGoneText[cause]:hostGoneText[GONE_ERROR]);
    }
    close_peer(p);
}
/* Only the host allocates input slots. Hosting remains independent of playing:
   the host may watch while other players fight. No occupied slot is stolen. */
static int switch_role(Peer *p,int playing,int fighter) {
    TagNetConfig c=config;int old=p?p->role:role,chosen=TN_OBSERVER,i,n=c.size[0]+c.size[1];
    const char *error=NULL;
    if(c.party) {
        if(tournament.active)return 0;
        chosen=old;
        if(old<0 || old>=TL_MEMBERS || !c.lobby.members[old].present || c.practice)return 0;
        if(playing) {
            if(fighter<0)for(i=0;i<n;i++)if(c.owner[i]==old){fighter=i;break;}
            if(fighter<0)for(i=0;i<n;i++)if(c.owner[i]<0){fighter=i;break;}
            if(fighter<0 || fighter>=n || (c.owner[fighter]>=0 && c.owner[fighter]!=old))return 0;
            if(c.mode==TL_GAUNTLET && fighter>=c.size[0])return 0;
        }
        for(i=0;i<n;i++)if(c.owner[i]==old)c.owner[i]=-1;
        if(playing) {
            TlLoadout *f=&c.lobby.members[old].loadout;
            c.owner[fighter]=old;c.chara[fighter]=f->chara;c.costume[fighter]=f->costume;memcpy(c.items[fighter],f->items,sizeof(f->items));
        }
        apply_edit(&c);return 1;
    }
    if(playing) {
        unsigned mask=player_mask();
        if(old<TN_PLAYERS)chosen=old;
        else for(chosen=0;chosen<TN_PLAYERS && (mask&(1u<<chosen));chosen++){}
        if(chosen==TN_PLAYERS)error="All ten player slots are occupied.";
        else {
            if(fighter<0) {
                /* Keep the two team leaders as the first defaults. */
                fighter=TagNet_TestCase()==2 && c.owner[1]<0?1:c.owner[c.size[0]]<0?c.size[0]:-1;
                for(i=0;fighter<0 && i<n;i++)if(c.owner[i]<0 || c.owner[i]==chosen)fighter=i;
            }
            if(fighter<0 && n<TN_FIGHTERS) {
                int team=c.size[1]<5?1:0,at=team?n:c.size[0];
                for(i=n;i>at;i--)TagNet_CopyFighter(&c,i,i-1);
                c.size[team]++;fighter=at;c.chara[at]=3;c.costume[at]=0;c.owner[at]=-1;c.cpuLevel[at]=-1;memset(c.items[at],0,sizeof(c.items[at]));n++;
            }
            if(fighter<0 || fighter>=n || (c.owner[fighter]>=0 && c.owner[fighter]!=chosen))error="Choose an available CPU fighter.";
        }
    } else if(old!=TN_OBSERVER && spectators()>=TN_SPECTATORS)error="All ten spectator seats are occupied.";
    if(error){if(p)send_packet(p,TN_NOTICE,error,(unsigned)strlen(error)+1);else say(error);return 0;}
    for(i=0;i<n;i++)if(c.owner[i]==old)c.owner[i]=-1;
    if(playing)c.owner[fighter]=chosen;
    if(p){unsigned char b[4];p->role=chosen;put32(b,chosen);send_packet(p,TN_ROLE,b,4);}
    else role=chosen;
    apply_edit(&c);
    fprintf(stderr,"tagnet: role %d -> %d, roster mask %03x\n",old,chosen,player_mask());
    return 1;
}
static void input_take(int who,unsigned at,const unsigned char *pad) {
    if(who<0 || who>=TN_PLAYERS || at>=have[who]+RING-64)return;
    if(at<have[who]) { if(inputStamp[who][at%RING]==at && memcmp(inputs[who][at%RING],pad,PAD))failed("A player sent conflicting inputs. Match stopped.");return; }
    memcpy(inputs[who][at%RING],pad,PAD);inputStamp[who][at%RING]=at;
    while(inputStamp[who][have[who]%RING]==have[who])have[who]++;
}
/* Room assets never enter rollback state. Catalog acknowledgements are bound to
   the connection generation so reusing an old player seat cannot inherit ready. */
#include "tag_net_assets.h"
static void ffa_clear_history(void);
static void custom_reset(void) {
    ffa_clear_history();
    checkpoint_wire_reset();custom_cleanup();
    memset(customPicks,0,sizeof(customPicks));customSync=0;customGrant=-1;
    Wnc_Init(&customCatalog);customSerial=customSelfGeneration=1;customAckSent=0;customCatalogReceived=0;
}
static void custom_drop(Peer *p) {
    Wnt_SendCancel(&p->customTx);Wnt_Cancel(&p->customRx);Wnt_Cancel(&p->recipeRx);p->recipeWait=0;p->recipeSending=0;p->customRequest=0;
    if(host && p->customGeneration)Wnc_Member(&customCatalog,(int)(p-peers)+1,0,-1,p->customGeneration);
}
static int custom_local_ready(void) {
    int i;
    if(customOffer.state || customCleanupPending || customRegistered!=customCatalog.count)return 0;
    for(i=0;i<PEERS;i++)if(peers[i].customRx.state || peers[i].recipeRx.state || peers[i].customRequest)return 0;
    return (host || customCatalogReceived) && Wnc_CanReady(&customCatalog);
}
static int custom_peer_ready(const Peer *p) {
    int slot=(int)(p-peers)+1;
    return slot>0 && slot<WNC_PEERS && customCatalog.members[slot].present &&
        customCatalog.members[slot].ack==customCatalog.revision;
}
static void custom_tick(void) {
    int i;unsigned char hash[WNT_HASH];
    if(phase<2 || phase>4)return;
    if(phase!=2){customSync=0;customGrant=-1;}
    customCatalog.locked=phase!=2;
    if(host) {
        Wnc_Member(&customCatalog,0,1,0,customSelfGeneration);
        if(Wnc_CanReady(&customCatalog)){Wnc_Digest(&customCatalog,hash);Wnc_Ack(&customCatalog,0,customSelfGeneration,customCatalog.revision,hash);}
        for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].fd!=TN_BAD && !peers[i].bootstrap) {
            Peer *p=&peers[i];WncMember *m=&customCatalog.members[i+1];int owner=p->role<TN_PLAYERS?p->role:-1;
            if(!p->customGeneration){if(customSerial==UINT32_MAX){close_peer(p);continue;}p->customGeneration=++customSerial;}
            if(!m->present || m->owner!=owner || m->generation!=p->customGeneration) {
                Wnc_Member(&customCatalog,i+1,1,owner,p->customGeneration);p->customCatalogSent=0;
            }
            if(p->customCatalogSent!=customCatalog.revision) {
                unsigned char seat[4],wire[WNC_WIRE_MAX];unsigned n=Wnc_Encode(&customCatalog,wire,sizeof(wire));
                put32(seat,p->customGeneration);send_packet(p,TN_CUSTOM_SEAT,seat,sizeof(seat));
                if(n){send_packet(p,TN_CUSTOM_CATALOG,wire,n);p->customCatalogSent=customCatalog.revision;}
            }
        }
    }else if(peers[0].hello && customSelfGeneration && custom_local_ready() && customAckSent!=customCatalog.revision) {
        unsigned char data[8+WNT_HASH];Wnc_Digest(&customCatalog,hash);
        put32(data,customCatalog.revision);put32(data+4,customSelfGeneration);memcpy(data+8,hash,WNT_HASH);
        send_packet(&peers[0],TN_CUSTOM_ACK,data,sizeof(data));customAckSent=customCatalog.revision;
        fprintf(stderr,"custom catalog: verified revision=%u forms=%u\n",customCatalog.revision,customCatalog.forms);
    }
    custom_assets_tick();
}
#include "tag_net_checkpoint_wire.h"
/* A busy room may offer a seat well after replay. For an already prepared
   model with no bind callback, wait until the local simulation has actually
   passed its control frame before using the time-based fallback. */
static int ffa_seat_settled(void){
    return relayStart && !relayWaiting && frame>=replayBase &&
           replayTail.boundary+(frame-replayBase)>=relayStart+24;
}

/* Only poll on generation of new local inputs. Replay/rollback uses
   the recorded pad bytes and never needs the host's console settings. */
static int ffa_bot_owned(int slot){
    if(slot<2)return slot==role;
    return host && (slot>=2+(int)relay_count() || !streams[slot-2].owner);
}
/* Only producers think. The native record travels with the same input
   history as human controls, so spectators and rollback never run AI. */
static unsigned char botOutput[10][6];
static int botSetting[10];
void TagNet_BotTrace(int slot,int level,int transform){
    static int seen[10];
    if((unsigned)slot<10 && seen[slot]!=level+1){
        seen[slot]=level+1;
        fprintf(stderr,"FFA native think slot=%d level=%d transform=%d\n",slot,level,transform);
    }
}
int TagNet_BotLevel(int slot){
 if((unsigned)slot>=10 || !botSetting[slot] || !ffa_bot_owned(slot))return -1;
 memset(botOutput[slot],0,6);
 return botSetting[slot]-1;
}
void TagNet_BotOutput(int slot,unsigned buttons,int x,int y){
 unsigned char *b=botOutput[slot];
 put32(b,buttons);b[4]=(unsigned char)(x+127);b[5]=(unsigned char)(y+127);
}
int TagNet_BotInput(int slot,unsigned *buttons,float *x,float *y){
 unsigned char p[PAD];
 if((unsigned)slot>=10 || !TagNet_PersistentFfa())return 0;
 TagNet_Input(slot,p);
 if(p[16]!=0xa1 || p[17]!=0xb7)return 0;
 *buttons=get32(p+8);*x=((int)p[12]-127)/127.f;*y=((int)p[13]-127)/127.f;
 return 1;
}
/* Stamp the same two phases into confirmed history for every seat.
   Keep fighter identity and team bytes intact during the absence. */
static void fallen_pad(int slot,unsigned at,unsigned char *pad){
    unsigned left=respawnAt[slot]-at;
    memcpy(pad,idle,6);
    pad[16]=0xfa;
    pad[17]=left<=600?0xce:(left<=1155 && left>1110?0xcf:0xcd);
}
int TagNet_DefeatCue(int slot){
    unsigned char pad[PAD];
    TagNet_Input(slot,pad);
    if(pad[16]!=0xfa)return 0;
    return pad[17]==0xcf?2:pad[17]==0xcd?1:0;
}
void TagNet_DefeatTrace(int actor,int chara,int status){
    fprintf(stderr,"FFA defeat voice actor=%d chara=%d line=42 status=%d frame=%u\n",actor,chara,status,frame);
}
static void preview_bot(int slot,unsigned at,unsigned char *pad,unsigned elapsed){
    static unsigned nextPoll,mask=3,meleeOnly;
    static unsigned char chosen[10]; /* stock id plus one, zero leaves the loaded model alone */
    static unsigned char levels[10]={1,1,1,1,1,1,1,1,1,1};
    const char *path=getenv("BT3_FFA_BOTS");
    if(!path || !TagNet_PersistentFfa())return;
    if(at>=nextPoll){
        FILE *fp=fopen(path,"rb");
        nextPoll=at+15;
        if(fp){
            unsigned char b[24],next[10];
            size_t n=fread(b,1,sizeof b,fp);
            if((n==3 || n==13 || n==23) && b[1]<4 && (b[2]&127)<=5){
                int valid=1;
                for(int i=0;i<10;i++){
                    next[i]=n==3?(b[2]&127):b[3+i];
                    if(next[i]>5)valid=0;
                }
                if(valid){
                    meleeOnly=b[2]&128;
                    unsigned requested=b[0]+256u*b[1];
                    if(requested!=mask || memcmp(levels,next,10))
                        fprintf(stderr,"FFA bot controls mask=%u difficulty=%u at=%u\n",requested,b[2]&127,at);
                    mask=requested;memcpy(levels,next,10);
                    if(n==23)memcpy(chosen,b+13,10);else memset(chosen,0,10);
                }
            }
            fclose(fp);
        }
    }
    memcpy(pad,idle,6);
    /* Only generated NPC pads carry the vacancy marker. Relay owners
       supply controls and validated taunts and cannot send it. Store it in the input
       history so replay and rollback see the same field membership. */
    /* Reserved bot-only bytes travel in the same recorded pad as vacancy.
       Keep the intended model while vacant so a late join can prepare it. */
    pad[14]=chosen[slot];pad[15]=chosen[slot]?0xb0:0;
    pad[16]=pad[17]=0;
    if(!(mask&(1u<<slot)) || at<respawnAt[slot]){
        /* Neutral, still present during the fall. Follow with 600 vacant ticks. */
        if(mask&(1u<<slot)){
            botSetting[slot]=0;fallen_pad(slot,at,pad);return;
        }
        botSetting[slot]=0;pad[16]=0xfa;pad[17]=0xce;return;
    }
    unsigned level=levels[slot];
    int setting=level==3?0:level<3?(int)level+1:(int)level;
    if(elapsed>=90 && botSetting[slot]!=setting){
        fprintf(stderr,"FFA native CPU slot=%d setting=%d frame=%u\n",slot,setting-1,at);
        memset(botOutput[slot],0,6);
        botSetting[slot]=setting;
    }
    /* Let both input producers publish the initial neutral arena before
       starting native combat. elapsed counts battle ticks, not wall time. */
    pad[16]=0xa1;pad[17]=0xb6; /* recorded idle bot, distinct from a human */
    if(elapsed<90){botSetting[slot]=0;return;}
    if(!setting)return;
    pad[16]=0xa1;pad[17]=0xb7;
    memcpy(pad+8,botOutput[slot],6);
    if(!pad[12] && !pad[13])pad[12]=pad[13]=127;
    if(meleeOnly)pad[11]&=~4u;
    if(at%1200==0)fprintf(stderr,"FFA AI pad slot=%d setting=%d buttons=%u x=%u y=%u\n",slot,setting-1,get32(pad+8),pad[12],pad[13]);
}
void TagNet_RoundPose(int winner,int action,int poses){
 fprintf(stderr,"FFA win pose actor=%d action=%d mask=%d frame=%u\n",winner,action,poses,frame);
}
int TagNet_FfaLineup(int *teams,int count,int *winner){
 unsigned char pad[PAD];
 int n;
 TagNet_Input(3,pad);n=(pad[7]>>3)&7;
 TagNet_Input(2,pad);*winner=(pad[7]>>3)&15;
 if(*winner>count)*winner=0;
 if(*winner){
  static int reported;
  if(!reported++)fprintf(stderr,"FFA result applied actor=%d teams=%d frame=%u\n",*winner-1,n,frame);
 }
 if(n<2 || n>5)return 0;
 for(int i=0;i<count;i++){
  TagNet_Input(i==1?0:i,pad);
  int t=(pad[7]>>(i==1?3:0))&7;
  if(!t || t>n)return 0;
  teams[i]=t-1;
 }
 return n;
}
int TagNet_FfaBotPad(int slot){
    unsigned char pad[PAD];
    if((unsigned)slot>=TN_PLAYERS)return 0;
    TagNet_Input(slot,pad);
    return pad[16]==0xa1 && (pad[17]==0xb6 || pad[17]==0xb7);
}
int TagNet_FfaVacant(int slot){
    unsigned char pad[PAD];
    if(!TagNet_PersistentFfa() || (unsigned)slot>=TN_PLAYERS)return 0;
    TagNet_Input(slot,pad);
    return pad[16]==0xfa && pad[17]==0xce;
}
int TagNet_FfaCheckForm(void){
 return getenv("BT3_CHECKPOINT_FORM_PROBE") && relaySlot==2 && relayStart &&
        relayNext>=relayStart+1260 && relayNext<relayStart+1263;
}
void TagNet_FfaFormEligibility(int slot,int id,int cost,int kind,int moon,int ki,int blast){
 fprintf(stderr,"FFA R3 slot=%d target=%d cost=%d kind=%d moon=%d ki=%d blast=%d\n",slot,id,cost,kind,moon,ki,blast);
}
void TagNet_FfaFormReport(int actor,int key,int current,int action,int blast){
    static int last[10],selection[10];
    if((unsigned)actor>=10 || key<=0)return;
    if(last[actor]!=current || selection[actor]!=key){
        fprintf(stderr,"FFA active form actor=%d key=%d character=%d action=%d blast=%d frame=%u\n",
                actor,key,current,action,blast,frame);
        last[actor]=current;selection[actor]=key;
    }
}
/* Refresh from the live binding, including rollback and seat reuse. */
void TagNet_FfaLabel(int actor,int key){
 if((unsigned)actor>=TN_PLAYERS || (unsigned)actor>=TN_FIGHTERS)return;
 int id=!key?config.chara[actor]:(unsigned)key-FFA_BOT_KEY<250?key-FFA_BOT_KEY:
        (unsigned)key-FFA_STOCK_KEY<FFA_SELECTIONS?ffaStock[key-FFA_STOCK_KEY].chara:key;
 if(ffaNamed[actor]==id+1)return;
 const char *name=PortGame_CharacterName(id);
 if(!name || !*name)return;
 char label[128];
 snprintf(label,sizeof(label),"%s",name);
 for(char *s=label;*s;s++)if((unsigned char)*s<32 || *s==127)*s=' ';
 SDL_LockSpinlock(&uiLock);
 snprintf(ffaNames[actor],sizeof(ffaNames[actor]),"%s",label);
 ffaNamed[actor]=id+1;
 SDL_UnlockSpinlock(&uiLock);
 fprintf(stderr,"FFA label seat=%d name=%s\n",actor,label);
}
void TagNet_FfaFieldReport(unsigned mask){
    static unsigned last=~0u;
    if(mask!=last){fprintf(stderr,"FFA vacant actors mask=%u frame=%u\n",mask,frame);last=mask;}
}
static void checkpoint_periodic_refused(unsigned unchanged){
 CheckpointGeneration *g=checkpointLatest;
 /* The standalone emitter inspection cannot represent all combined impact
    graphs. A checked whole packet may already be waiting for confirmation.
    In either case the previous published generation must still be intact. */
 int intact=g && unchanged && g->info.epoch==roundId && TcTransfer_Hash(g->snapshot,g->info.snapshotBytes)==g->info.snapshotHash && TcTransfer_Hash(g->inputs,g->info.tailBytes)==g->info.tailHash;
 int ok=intact && !freshPending && freshSaved && freshTailState==1 && g->info.boundary==freshFrame && g->info.snapshotHash==freshHash;
 if(freshPending && checkpoint_direct_enabled()){
  int staged=intact && !freshSaved && !freshTailState && freshFrame==frame && freshEpoch==roundId &&
   freshMask==input_mask() && freshBuild==identity && freshData==dataIdentity && freshHash &&
   g->info.boundary<frame && frame>checkpointDirectContext.boundary &&
   freshTick==checkpointDirectTick+(frame-checkpointDirectContext.boundary)/2;
  fprintf(stderr,"checkpoint combined staging: %s frame=%u prior=%llu; awaiting confirmation\n",staged?"PASS":"FAIL",frame,(unsigned long long)(g?g->info.serial:0));
  return;
 }
 fprintf(stderr,"checkpoint periodic refusal: %s frame=%u serial=%llu boundary=%llu oldest=%llu head=%llu; prior snapshot/tail rehashed, no pending candidate, RNG unchanged\n",ok?"PASS":"FAIL",frame,(unsigned long long)(g?g->info.serial:0),(unsigned long long)(g?g->info.boundary:0),(unsigned long long)checkpointHistory.first,(unsigned long long)checkpointHistory.next);
}
/* Save the next capture for the queued player instead of spending
   it immediately before a scheduled model change. */
static int checkpoint_reserve_bind(void){
 return ffaCold && ffaNext.order && ffaSwapFrame && frame<=ffaSwapFrame &&
        TagNet_DualSeat() && getenv("BT3_CHECKPOINT_OVERLAP_CAPTURE");
}
static int checkpoint_file_pending(void){
 /* Give forwarding a head start to keep the replay tail short. */
 if(ffaX.prepareFrame && !ffaX.abandoned && frame>=ffaX.prepareFrame &&
    frame-ffaX.prepareFrame>=(ffaX.parallel?30u:80u))return 0;
 return ffaCold && ffaX.enabled && ffaX.state!=FX_DONE && ffaX.state!=FX_FAILED &&
        (ffaX.state==FX_FULL || ffaX.receivedFull || ffaX.tx || ffaX.sentHistoryFile);
}
static int checkpoint_periodic_ready(unsigned limit){return freshSaved && !freshPending && freshTailState==1 && checkpointFreshWireAttempt && checkpointLatest && checkpointLatest->info.epoch==roundId && checkpointLatest->info.boundary==freshFrame && checkpointLatest->info.snapshotHash==freshHash && checkpointLatest->info.serial>=(checkpoint_direct_enabled()?1u:2u) && (getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?checkpointLatest->info.serial<UINT64_MAX:checkpointLatest->info.serial<(checkpoint_direct_enabled()?1u:2u)+(uint64_t)limit);}
/* The independent prototype owns one rotating input stream. A waiting
   transport has no checkpoint, character offer or pad rights. Peer teardown
   clears its ticket even if the socket index is reused. */
static Uint64 nextAdmission;
static void start_observer(Peer *p) {
    unsigned char b[12];
    if(!p->preloading)p->admissionOrder=0;
    put32(b,roundId);put32(b+4,input_mask());send_packet(p,TN_CHECKPOINT_BOOT,b,8);
    put32(b,config.revision);put32(b+4,roundId);put32(b+8,inputDelay);send_packet(p,TN_START,b,12);
    fprintf(stderr,"checkpoint observer: ACCEPT role=%d mask=%u frame=%u; no input seat\n",p->role,input_mask(),frame);
}
static void advance_admission(void) {
    Peer *first=NULL;
    int i;
    if(!host || phase!=4 || !ffaCold || !ffaX.enabled || !independent_seat() ||
       ffaWatch || ffaX.worker)return;
    if(TagNet_DualSeat()){
        if(free_relay()==relay_count() && !preview_viewer(1))return;
        /* Finish the scheduled load before using the one transfer buffer again. */
        if(ffaX.state==FX_DONE && ffaSwapFrame && ffaLastHostBind>=ffaSwapFrame &&
           relay_owner(ffaX.from)>=0)ffa_discard();
    }else if(streams[0].owner)return;
    int busy=ffaX.state!=FX_WAIT;
    for(i=0;i<PEERS;i++){
        Peer *q=&peers[i];
        if(!q->bootstrap || q->fd==TN_BAD)continue;
        if(q->watchOnly==2 || (TagNet_DualSeat() && relay_owner(q)>=0))continue;
        if(free_relay()==relay_count() && !q->watchOnly)continue;
        if(!q->admissionOrder){busy=1;continue;}
        if(!first || q->admissionOrder<first->admissionOrder)first=q;
    }
    if(ffaNext.order && (!first || first->admissionOrder!=ffaNext.order)){
        if(!SDL_GetAtomicInt(&ffaNext.done))return;
        fprintf(stderr,"FFA retired prebuild order=%llu frame=%u\n",(unsigned long long)ffaNext.order,frame);
        ffa_forget_next();
    }
    if(busy){
        if(first && !first->gone && (ffaX.state==FX_SENT || ffaX.state==FX_DONE)) {
            ffa_prefetch(first);
            ffa_prefetch_upload(first);
        }
        return;
    }
    if(ffaNext.order && !SDL_GetAtomicInt(&ffaNext.done))return;
    if(first && !first->gone){
        fprintf(stderr,"FFA queue promote order=%llu frame=%u\n",(unsigned long long)first->admissionOrder,frame);
        if(first->watchOnly){
            /* Send only the already-verified roster. Never allocate a seat,
               cache a new selection, or accept an upload from this client. */
            ffaX.from=first;ffaX.historySending=1;ffaX.state=FX_DONE;
        }
        if(first->preloading){
            first->admissionOrder=0;first->preloading=0;
            if(first->queuedBytes)ffa_xfer_packet(first,TN_FFA_RECIPE,first->queuedOffer,first->queuedBytes);
            if(first->loaded && first->queuedRequest){
                checkpoint_wire_epoch(first);
                first->checkpointRequest=1;
                first->checkpointStarted=SDL_GetTicks();
            }
            first->queuedBytes=0;
            ffa_forget_next();
        }else start_observer(first);
    }
}
static void handle(Peer *p,int type,const unsigned char *data,unsigned n) {
    unsigned i;
    /* Dedicated readiness probe, before assigning a peer or starting a
       transfer. A listening socket alone does not imply a joinable match. */
    if(host && !p->hello && (type==0x4646413f || type==0x4646414d) && !n && TagNet_PersistentFfa()){
        int ready=phase==4 && checkpointLatest && checkpointLatest->info.epoch==roundId;
        if(ready && type==0x4646414d){
            unsigned char map[4];put32(map,config.stage);
            send_packet(p,0x46464121,map,sizeof(map));
        }else send_packet(p,ready?0x46464121:0x4646412e,NULL,0);
        return;
    }
    if(!p->hello && type!=TN_HELLO && !(!host && type==TN_REJECT))return;
    if(type==TN_HELLO && host && customSync && phase==2) {
        const char *busy="The room is syncing a match. Please reconnect after it starts.";
        send_packet(p,TN_REJECT,busy,(unsigned)strlen(busy)+1);flush(p);close_peer(p);return;
    }
    /* Loading can finish in the queue. Remember readiness only; the
       queue gate still blocks all checkpoint and gameplay traffic. */
    if(host && p->admissionOrder && p->preloading && type==TN_LOADED){
        if(n==4 && get32(data)==roundId)p->loaded=1;
        return;
    }
    if(host && p->watchOnly && (type==TN_FFA_RECIPE || type==TN_FFA_FULL || type==TN_SEAT_PAD))return;
    if(host && p->admissionOrder && p->preloading && type==TN_CHECKPOINT_REQUEST){
        if(p->loaded && n==4 && get32(data)==roundId)p->queuedRequest=1;
        return;
    }
    if(host && p->admissionOrder && p->preloading && type==TN_FFA_FULL){
        WntReceive *r=&ffaNext.upload.package;
        if(ffaNext.order!=p->admissionOrder || !r->data || n<=8 || get32(data)!=roundId ||
           !Wnt_Chunk(r,1,1,get32(data+4),data+8,n-8,SDL_GetTicks())){
            p->gone=GONE_ERROR+1;return;
        }
        if(r->received==n-8 || r->received==r->size)
            fprintf(stderr,"FFA queued progress order=%llu bytes=%u total=%u frame=%u\n",
              (unsigned long long)p->admissionOrder,r->received,r->size,frame);
        return;
    }
    if(host && p->admissionOrder && p->preloading && type==TN_FFA_RECIPE){
        if(!p->queuedBytes && (n>44 || (n==44 && getenv("BT3_LOCAL_RELAY_DEMO") && getenv("BT3_DEMO_FULL_ONLY"))) && n<=44+sizeof(ffaX.recipe) && get32(data)==roundId){
            memcpy(p->queuedOffer,data,n);p->queuedBytes=n;
            fprintf(stderr,"FFA queued recipe order=%llu frame=%u\n",(unsigned long long)p->admissionOrder,frame);
        }
        return;
    }
    if(host && p->admissionOrder && type!=TN_PING && type!=TN_PONG && type!=TN_LEAVE)return;
    /* A bootstrap connection is transport-only, never a lobby member or input producer. */
    if(host && p->bootstrap && type!=TN_PING && type!=TN_PONG && type!=TN_LEAVE && type!=TN_LOADED &&
       type!=TN_CHECKPOINT_REQUEST && type!=TN_CHECKPOINT_ACK && type!=TN_CHECKPOINT_FEED_REQUEST &&
       !((type==TN_FFA_DONE || type==TN_FFA_NEED) && ffa_member(p)>=0 && (p==ffaX.to || ffa_send_for(p)) &&
         ffaX.state==FX_SENT && ffaCold && TagNet_DualSeat()) &&
       !((type==TN_FFA_TEAM || type==TN_SEAT_PAD || type==TN_FFA_ACK || type==TN_FFA_RECIPE || type==TN_FFA_FULL) && seat_test()) &&
       !(type==TN_CHECKPOINT_VERIFY && getenv("BT3_CHECKPOINT_AUTO_VERIFY")) &&
       !(type==TN_CHECKPOINT_REFRESH && getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST"))) {
        fprintf(stderr,"checkpoint observer: BLOCKED type=%d role=%d mask=%u frame=%u\n",type,p->role,input_mask(),frame);return;
    }
    if(type==TN_CHECKPOINT_BOOT && !host) {
        if(n!=8 || phase!=2 || role!=TN_OBSERVER || !checkpoint_wire_enabled() || !getenv("BT3_CHECKPOINT_OBSERVER") ||
           !get32(data) || get32(data+4)!=input_mask() || config.party){failed("Invalid checkpoint observer bootstrap.");return;}
        checkpointObserver=1;roundId=get32(data);return;
    }
    if(type==TN_FFA_TEAM){
        int lane=relay_owner(p);
        if(host && phase==4 && TagNet_PersistentFfa() && n==12 && lane>=0 &&
           get32(data)==roundId && get32(data+4)==streams[lane].ticket &&
           frame>=streams[lane].start && !streams[lane].leave && !rules.winner){
            unsigned t=get32(data+8);
            if(t && t<=rules.teams && rules.team[lane+2]!=t && team_size(t,lane+2)<5){
                rules.team[lane+2]=t;
                fprintf(stderr,"FFA switch slot=%d team=%u frame=%u\n",lane+2,t,frame);
                publish_rules();
            }
        }
        return;
    }
    if(type==TN_FFA_RESTART){
        const char *file=getenv("BT3_FFA_RESTART_FILE");
        if(file && !host && p==peers && TagNet_PersistentFfa() && phase==4 &&
           checkpointObserver && checkpointProofStatus==1 && (n==4 || n==8) && get32(data)==roundId){
            if(n==8 && get32(data+4)<99)pending_map((int)get32(data+4));
            FILE *out=fopen(file,"wb");if(out)fclose(out);
        }
        return;
    }
    if(type==TN_FFA_BOARD){ffa_receive_score(p,data,n);return;}
    if(type>=TN_FFA_RECIPE && type<=TN_FFA_ROSTER){ffa_xfer_packet(p,type,data,n);return;}
    if(type==TN_FFA_CHECK || type==TN_FFA_ACK){ffa_confirm(p,type,data,n);return;}
    if(type==TN_SEAT_PAD || type==TN_SEAT_OFFER){seat_packet(p,type,data,n);return;}
    if(checkpoint_wire_packet(p,type,data,n))return;
    if(custom_recipe_packet(p,type,data,n))return;
    if(custom_pick_packet(p,type,data,n))return;
    if(customSync && phase==2 && (type==TN_EDIT || type==TN_ROLE || type==TN_READY))return;
    if(custom_packet(p,type,data,n))return;
    if(type==TN_CUSTOM_SEAT && !host && n==4 && get32(data)) {
        customSelfGeneration=get32(data);customAckSent=0;return;
    }else if(type==TN_CUSTOM_CATALOG && !host) {
        if(!Wnc_Decode(&customCatalog,data,n)){failed("The custom character catalog is invalid. Room stopped.");return;}
        customCatalogReceived=1;customAckSent=0;return;
    }else if(type==TN_CUSTOM_ACK && host && n==8+WNT_HASH) {
        if(Wnc_Ack(&customCatalog,(int)(p-peers)+1,get32(data+4),get32(data),data+8)) {
            fprintf(stderr,"custom catalog: peer=%d acknowledged revision=%u forms=%u\n",p->role,customCatalog.revision,customCatalog.forms);
            if(customCatalog.count)send_config(p);
            if(customCatalog.count && phase==4 && config.party && config.practice && p->catching) {
                unsigned char start[16];put32(start,config.revision);put32(start+4,roundId);
                put32(start+8,inputDelay);put32(start+12,historyCount);send_packet(p,TN_START,start,sizeof(start));
            }
        }
        return;
    }else if(type==TN_START && !host && customCatalog.count && !custom_local_ready()) {
        failed("Custom characters have not finished loading. Match refused.");return;
    }else if(type==TN_HELLO) {
        if(p->hello)return;
        const char *mismatch=NULL;
        if(n!=40 || get32(data)!=MAGIC || get32(data+4)!=PROTOCOL)
            mismatch="Online versions differ. Both players must install the same update.";
        else if(get32(data+36)!=TN_PLATFORM)
            mismatch="These CPU architectures cannot share a room. Use the Windows or Linux x86-64 build.";
        else if(get32(data+12)!=(uint32_t)(identity>>32) || get32(data+16)!=(uint32_t)identity)
            mismatch="The native game builds differ. Update both installations from the same release.";
        else if(get32(data+8)!=(unsigned)config.disc || get32(data+24)!=(uint32_t)(dataIdentity>>32) || get32(data+28)!=(uint32_t)dataIdentity)
            mismatch="The game data differs. Use the same disc revision and game-data mods on both PCs.";
        else if(get32(data+32)!=(unsigned)TagNet_IsParty())
            mismatch="The host is using a different online mode.";
        if(mismatch){send_packet(p,TN_REJECT,mismatch,(unsigned)strlen(mismatch)+1);return;}
        if(host) {
            int r=(int)get32(data+20);
            if(r==3 || (r==4 && TagNet_PersistentFfa())) {
                unsigned char b[12];
                if(r==4 && preview_viewer(1)){
                    const char *why="Spectator slot already occupied.";
                    send_packet(p,TN_REJECT,why,(unsigned)strlen(why)+1);return;
                }
                p->watchOnly=r==4;
                if(!checkpoint_wire_enabled() || !getenv("BT3_CHECKPOINT_OBSERVER_HOST") || phase!=4 || config.party ||
                   customCatalog.count || spectators()>=TN_SPECTATORS) {
                    const char *why="Experimental checkpoint observer is unavailable.";
                    send_packet(p,TN_REJECT,why,(unsigned)strlen(why)+1);return;
                }
                p->bootstrap=1;p->role=TN_OBSERVER;p->hello=1;p->joined=SDL_GetTicks();lastPing=0;
                send_packet(p,TN_HELLO,data,n);put32(b,TN_OBSERVER);send_packet(p,TN_ROLE,b,4);send_config(p);
                if(ffaCold && ffaX.enabled && independent_seat()){
                    p->admissionOrder=++nextAdmission;
                    advance_admission();
                    if(p->admissionOrder)fprintf(stderr,"FFA queue wait order=%llu frame=%u\n",(unsigned long long)p->admissionOrder,frame);
                    if(p->admissionOrder && TagNet_DualSeat() && getenv("BT3_CHECKPOINT_PRELOAD_QUEUE")){
                        p->preloading=1;start_observer(p);
                    }
                }else start_observer(p);
                return;
            }
            if(config.party && (phase==2 || phase==4)) {
                unsigned char b[8];int id;
                for(id=1;id<TL_MEMBERS && partyRoom.members[id].present;id++){}
                if(id==TL_MEMBERS){const char *s="All ten lobby seats are occupied.";send_packet(p,TN_REJECT,s,(unsigned)strlen(s)+1);return;}
                partyRoom.members[id].present=1;partyRoom.members[id].generation=++partyRoom.generation;
                memset(&partyRoom.members[id].loadout,0,sizeof(TlLoadout));
                partyRoom.members[id].wins=partyRoom.members[id].losses=partyRoom.members[id].draws=0;
                partyRoom.members[id].slot=partyRoom.members[id].team=-1;
                p->role=id;p->hello=1;p->joined=SDL_GetTicks();lastPing=0;send_packet(p,TN_HELLO,data,n);put32(b,id);put32(b+4,partyRoom.members[id].generation);send_packet(p,TN_ROLE,b,8);
                send_config(p);
                if(phase==2){TagNetConfig c=config;c.lobby=partyRoom;apply_edit(&c);}
                else if(config.practice) {unsigned char start[16];p->catching=1;p->loaded=0;put32(start,config.revision);put32(start+4,roundId);put32(start+8,inputDelay);put32(start+12,historyCount);if(!customCatalog.count || custom_peer_ready(p))send_packet(p,TN_START,start,sizeof(start));}
                else {const char *s="A match is in progress. You will join the lobby when it ends.";send_packet(p,TN_NOTICE,s,(unsigned)strlen(s)+1);send_tournament(p);}
                say("A guest joined the lobby.");return;
            }
            if(phase!=2 || (r!=1 && r!=2) || (r==1 && popcount(player_mask())>=TN_PLAYERS) || (r==2 && spectators()>=TN_SPECTATORS)) {
                const char *s="This room is full or the match has already started.";send_packet(p,TN_REJECT,s,(unsigned)strlen(s)+1);return;
            }
            p->role=TN_OBSERVER;p->hello=1;p->joined=SDL_GetTicks();lastPing=0;send_packet(p,TN_HELLO,data,n);
            if(r==1)switch_role(p,1,-1);
            else {unsigned char b[4];put32(b,TN_OBSERVER);send_packet(p,TN_ROLE,b,4);send_config(p);ready_packet();}
            say("Connected. Choose the teams and ready up.");
        } else {p->role=TN_OBSERVER;p->hello=1;}
    } else if((type==TN_REJECT || type==TN_NOTICE) && !host) {
        char s[192];if(n>191)n=191;memcpy(s,data,n);s[n]=0;if(type==TN_REJECT)failed(s);else say(s);
    } else if(type==TN_ROLE && phase==2) {
        if(host && n==12 && get32(data)==(unsigned)config.revision && get32(data+4)<=1)switch_role(p,(int)get32(data+4),(int)get32(data+8));
        else if(!host && (n==4 || n==8) && get32(data)<=TN_OBSERVER){role=(int)get32(data);localGeneration=n==8?get32(data+4):0;TagNet_Watch(0,0);}
    } else if(type==TN_CONFIG && !host && phase==2 && n==sizeof(config)) {
        TagNetConfig c;for(i=0;i<n/4;i++)((unsigned *)&c)[i]=get32(data+i*4);
        if(!valid(&c)){failed("The room contains unsupported fighters, outfits or rules.");return;}
        custom_pick_config(&c);config=c;if(!customSync){memset(ready,0,sizeof(ready));say("Choose your fighter, then ready up.");}
    } else if(type==TN_BRACKET && !host && config.party && phase==2 && n==sizeof(tournament)) {
        TlTournament t;int k;for(i=0;i<n/4;i++)((unsigned *)&t)[i]=get32(data+i*4);
        if(t.active<0 || t.active>2 || t.match<0 || t.match>7 || t.entered<0 || t.entered>4)return;
        if(t.active) {
            for(i=0;i<8;i++){if(t.count[i]<1 || t.count[i]>5)return;for(k=0;k<t.count[i];k++) {
                TlLoadout *f=&t.fighters[i][k];int j;if(!PortGame_IsOnlineCharacter(f->chara) || f->costume<0 || f->costume>=PortGame_Costumes(f->chara) || t.owner[i][k]<-1 || t.owner[i][k]>=TN_PLAYERS || t.cpu[i][k]<0 || t.cpu[i][k]>4)return;
                for(j=0;j<8;j++)if(f->items[j]<0 || f->items[j]>350)return;
            }}
            for(i=0;i<7;i++)if(t.left[i]<-1 || t.left[i]>7 || t.right[i]<-1 || t.right[i]>7 || t.winner[i]<-1 || t.winner[i]>7)return;
        }
        tournament=t;
    } else if(type==TN_READY && phase==2 && n==4+4*TN_PLAYERS && get32(data)==(unsigned)config.revision) {
        if(host && p->role<TN_PLAYERS){ready[p->role]=get32(data+4+4*p->role)!=0 && custom_peer_ready(p);ready_packet();}
        else if(!host)for(i=0;i<TN_PLAYERS;i++)ready[i]=get32(data+4+4*i)!=0;
    } else if(type==TN_EDIT && host && phase==2 && !tournament.active && p->role<TN_PLAYERS && n==sizeof(config)) {
        TagNetConfig request,c=config;int selected=-1,previous=-1;
        for(i=0;i<n/4;i++)((unsigned *)&request)[i]=get32(data+i*4);
        if(request.revision!=config.revision)return;
        for(i=0;i<(unsigned)(config.size[0]+config.size[1]);i++) {
            if(config.owner[i]==p->role)previous=(int)i;
            if(request.owner[i]==p->role){if(selected>=0)return;selected=(int)i;}
        }
        if(selected<0 || previous<0 || (config.owner[selected]>=0 && config.owner[selected]!=p->role))return;
        c.owner[previous]=-1;c.owner[selected]=p->role;
        c.chara[selected]=request.chara[selected];c.costume[selected]=request.costume[selected];
        if(c.party && c.mode==TL_TOURNAMENT && !tournament.active)c.lobby.draft.team[selected]=request.lobby.draft.team[selected];
        memcpy(c.items[selected],request.items[selected],sizeof(c.items[selected]));
        /* Three to five teams: the guest's own slot may change team; the host then puts every fighter where the layout wants it. */
        if(TagNet_TeamRoom(&c)){c.lobby.draft.team[selected]=request.lobby.draft.team[selected];if(TagNet_ArrangeTeams(&c,selected)<0)return;}
        if(valid(&c))apply_edit(&c);
    } else if(type==TN_PRACTICE_END && !host && TagNet_IsPractice() && n==12 && get32(data)==roundId) {
        unsigned end=get32(data+4);int mode=(int)get32(data+8);
        if(end<frame || end>8388608 || mode< -1 || mode>TL_TOURNAMENT){failed("Invalid lobby transition.");return;}
        practiceEnd=end;chosenMode=mode;
    } else if(type==TN_START && !host && phase==2 && (n==12 || n==16) && get32(data)==(unsigned)config.revision) {
        /* (the session's input delay comes with its start: every copy enters its pads the same number of blanks ahead) */
        if(get32(data+8)<DELAY || get32(data+8)>DELAY_MAX){failed("Invalid network message. Match stopped.");return;}
        roundId=get32(data+4);inputDelay=(int)get32(data+8);lateJoining=n==16;localJoinAt=lateJoining?~0u:0;replayTarget=n==16?get32(data+12):0;phase=3;say("Loading the match...");
    } else if(type==TN_LOADED && host && phase>=3 && n==4 && get32(data)==roundId) {p->loaded=1;
        if(phase==3){unsigned k;for(k=0;k<eventCount;k++)send_event(p,&practiceEvents[k]);}
        if(TagNet_IsPractice() && phase==4 && p->catching) {
            unsigned k;send_packet(p,TN_GO,data,4);for(k=0;k<eventCount;k++)send_event(p,&practiceEvents[k]);
            if(practiceEnd){unsigned char b[12];put32(b,roundId);put32(b+4,practiceEnd);put32(b+8,chosenMode);send_packet(p,TN_PRACTICE_END,b,sizeof(b));}
        }
    } else if(type==TN_HISTORY && !host && TagNet_IsPractice() && n>=16 && get32(data)==roundId) {
        unsigned start=get32(data+4),count=get32(data+8),t,j;
        if(!count || count>16 || n!=16+count*sizeof(PracticeInput) || start>frame+RING/2+16 || start+count<start){failed("Invalid practice replay packet.");return;}
        replayTarget=get32(data+12);
        for(t=0;t<count;t++)for(j=0;j<TN_PLAYERS;j++)input_take(j,start+t,data+16+t*sizeof(PracticeInput)+j*PAD);
    } else if(type==TN_REPLAY_PROGRESS && host && p->catching && n==8 && get32(data)==roundId) {
        unsigned at=get32(data+4);if(at>=p->replayAck && at<=historyCount)p->replayAck=at;
    } else if(type==TN_MEMBER && !host && config.party && phase>=3 && phase<=4 && n==4+sizeof(PracticeEvent) && get32(data)==roundId) {
        PracticeEvent e;for(i=0;i<sizeof(e)/4;i++)((unsigned *)&e)[i]=get32(data+4+i*4);
        if(!event_add(&e)){failed("Invalid practice membership event.");return;}
    } else if(type==TN_PRACTICE_EDIT && host && TagNet_IsPractice() && n==4 && get32(data)==roundId && p->role>0 && p->role<TL_MEMBERS && produces(p->role,frame)) {
        practice_event(p->role,1,1);
    } else if(type==TN_PRACTICE_LOADOUT && host && TagNet_IsPractice() && n==4+sizeof(TlLoadout) && get32(data)==roundId && p->role>0 && p->role<TL_MEMBERS && produces(p->role,frame)) {
        TlLoadout f;int k;for(k=0;k<sizeof(f)/4;k++)((unsigned *)&f)[k]=get32(data+4+k*4);
        if(!PortGame_IsOnlineCharacter(f.chara) || f.costume<0 || f.costume>=PortGame_Costumes(f.chara))return;
        for(k=0;k<8;k++)if(f.items[k]<0 || f.items[k]>350)return;
        partyRoom.members[p->role].loadout=f;practice_event(p->role,1,2);
    } else if(type==TN_GO && !host && phase==3 && n==4 && get32(data)==roundId) {go=1;hostWait=0;
    } else if(type==TN_FINISHED && host && phase==4 && n==4 && get32(data)==roundId) {p->finished=1;
    } else if(type==TN_ROOM && !host && phase==4 && n==4 && get32(data)==roundId) {returned=1;hostWait=0;if(config.party)phase=2;
    } else if(type==TN_INPUT && phase>=3 && phase<=4 && n==12+PAD && get32(data+8)==roundId) {
        int who=(int)get32(data);unsigned at=get32(data+4);
        if(who<0 || who>=TN_PLAYERS || !(input_mask()&(1u<<who)))return;
        if(host && (p->role>=TN_PLAYERS || who!=p->role || !produces(who,at)))return;
        if(!host && who==role && produces(who,at))return;
        input_take(who,at,data+12);
        if(host)broadcast(TN_INPUT,data,n,p);
    } else if(type==TN_DIGEST && phase==4 && n==16 && get32(data+12)==roundId) {
        unsigned at=get32(data);uint64_t h=(uint64_t)get32(data+4)<<32|get32(data+8);
        if(host && p->role>=TN_PLAYERS)return;
        if(at+RING>frame && at<frame+RING){
            p->hashStamp[at%RING]=at;p->hash[at%RING]=h;
            if(hostMenu && config.practice) {
                if(digestStamp[at%RING]==at && digest[at%RING]!=h){desync(at,p);return;}
                if(digestStamp[at%RING]!=at){digestStamp[at%RING]=at;digest[at%RING]=h;broadcast(TN_DIGEST,data,n,NULL);}
            }
        }
    } else if(type==TN_PING && n==4) {
        send_packet(p,TN_PONG,data,n);flush(p); /* (answered at once: the ping is the line's, not this copy's frame time) */
    } else if(type==TN_AHEAD && host && phase==4 && n==4+TN_PLAYERS && get32(data)==roundId && p->role<TN_PLAYERS) {
        memcpy(aheadTable[p->role],data+4,TN_PLAYERS);aheadAt[p->role]=SDL_GetTicks();
    } else if(type==TN_CLOCKS && !host && phase==4 && n==8+TN_PLAYERS*TN_PLAYERS && get32(data)==roundId) {
        unsigned mask=get32(data+4);
        for(i=0;i<TN_PLAYERS;i++)if((mask&(1u<<i)) && (int)i!=role){memcpy(aheadTable[i],data+8+i*TN_PLAYERS,TN_PLAYERS);aheadAt[i]=SDL_GetTicks();}
    } else if(type==TN_REPORT && phase==4 && n>=32 && get32(data)==roundId && (!host || p->role<TN_PLAYERS)) {
        if(host && hostMenu) {
            /* The host of a practice lobby has no world. The first report goes to every other guest, the first
               answer goes back, and then the room stops. */
            if(reportFrom<0) {
                reportFrom=p->role;reportUntil=SDL_GetTicks()+REPORT_MS;
                for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].loaded && &peers[i]!=p){send_packet(&peers[i],TN_REPORT,data,n);flush(&peers[i]);}
            } else if(p->role!=reportFrom && !reportRelayed) {
                reportRelayed=1;reportUntil=SDL_GetTicks()+200;
                for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role==reportFrom){send_packet(&peers[i],TN_REPORT,data,n);flush(&peers[i]);}
            }
        } else if(!reportTheirs.have && report_parse(&reportTheirs,data,n)) {
            diagnostic_dump(reportTheirs.at,reportTheirs.hash,p->role);
            /* The other side found the difference first, or answers this copy's report. */
            if(!reportMine.have){reportUntil=SDL_GetTicks()+REPORT_MS;report_fill(&reportMine,reportTheirs.at,reportTheirs.agreed);report_send(p,&reportMine);}
            report_finish();
        }
    } else if(type==TN_PONG && n==4 && get32(data)==p->pingToken && p->pingSent) {
        unsigned elapsed=(unsigned)(SDL_GetTicks()-p->pingSent);
        if(elapsed<15000)p->ping=p->ping<0?(int)elapsed:(p->ping*3+(int)elapsed)/4;
        p->pingSent=0;
    } else if(type==TN_ROSTER && !host && n==4+4*TN_PLAYERS) {
        rosterMask=get32(data)&1023;for(i=0;i<TN_PLAYERS;i++)rosterPing[i]=(int)get32(data+4+4*i);
    } else if(type==TN_SCORES && host && hostMenu && n==8+12*TL_MEMBERS && get32(data)==roundId) {
        int authority=1,k;for(k=1;k<p->role;k++)if(partyRoom.members[k].present)authority=0;
        if(authority && get32(data+4)<=frame+WINDOW_MAX)for(k=0;k<TL_MEMBERS;k++) {
            partyRoom.members[k].wins=get32(data+8+k*12);partyRoom.members[k].losses=get32(data+12+k*12);partyRoom.members[k].draws=get32(data+16+k*12);
        }
    } else if(type==TN_PEERS && !host && n==8) {
        roomSpectators=(int)get32(data);roomMask=(int)get32(data+4);
    } else if(type==TN_GONE && !host && n==12 && get32(data)<TN_PLAYERS && get32(data+4)<GONE_CAUSES) {
        /* Told, never simulated: the fighter itself changes hands through the membership event. */
        announce(goneText[get32(data+4)],(int)get32(data),get32(data+8)?"Their fighter is now a CPU.":NULL,0);
    } else if(type==TN_WAIT && !host && n==4) {hostWait=get32(data)&((1u<<TN_PLAYERS)-1);
    } else if(type==TN_LEAVE && !host && config.party && n==4 && get32(data)<GONE_CAUSES && removedText[get32(data)][0]) {
        failed(removedText[get32(data)]);close_peer(p);
    } else if(type==TN_LEAVE && !host && n==4 && get32(data)==GONE_DESYNC) {
        if(reportUntil && reportMine.have)report_finish();else failed("The games went out of sync. Match stopped.");
    } else if(type==TN_LEAVE && n==0)peer_lost(p,GONE_LEFT);
}
static unsigned silent_ms(void) {return frame>=120?SILENT_MS:2*SILENT_MS;} /* (a match's first blanks may hitch) */
static void pump(void) {
    int i;
    reap(0);
    advance_admission();
    if(host && TagNet_PersistentFfa()){
        static unsigned lastCheck;
        const char *file=getenv("BT3_FFA_RESTART_FILE");
        if(file && SDL_GetTicks()-lastCheck>100){
            lastCheck=SDL_GetTicks();
            FILE *in=fopen(file,"rb");
            if(in){
                unsigned char b[8];int dest=fgetc(in);fclose(in);put32(b,roundId);
                put32(b+4,(unsigned)dest<99?(unsigned)dest:(unsigned)config.stage);
                for(int j=0;j<PEERS;j++)if(peers[j].hello && peers[j].fd!=TN_BAD && peers[j].role>=TN_PLAYERS)
                    send_packet(&peers[j],TN_FFA_RESTART,b,8);
            }
        }
    }
    if(SDL_GetTicks()-lastPing>1000){
        unsigned char b[4];lastPing=SDL_GetTicks();
        for(i=0;i<PEERS;i++)if(peers[i].hello){peers[i].pingToken++;peers[i].pingSent=lastPing;put32(b,peers[i].pingToken);send_packet(&peers[i],TN_PING,b,4);}
    }
    if(host && config.party && SDL_GetTicks()-lastRoster>1000) {
        unsigned char b[4+4*TN_PLAYERS];int mask=0;
        lastRoster=SDL_GetTicks();for(i=0;i<TN_PLAYERS;i++){if(partyRoom.members[i].present)mask|=1<<i;rosterPing[i]=i? -1:0;}
        for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role<TN_PLAYERS)rosterPing[peers[i].role]=peers[i].ping;
        put32(b,mask);for(i=0;i<TN_PLAYERS;i++)put32(b+4+4*i,rosterPing[i]);broadcast(TN_ROSTER,b,sizeof(b),NULL);
    }
    if(listener!=TN_BAD) {
        tn_socket fd=accept(listener,NULL,NULL);
        if(fd!=TN_BAD){for(i=0;i<PEERS;i++)if(peers[i].fd==TN_BAD)break;
            if(i==PEERS)closesocket(fd);else {nonblock(fd);peers[i].fd=fd;peers[i].last=SDL_GetTicks();}}
    }
    for(i=0;i<PEERS;i++) {
        Peer *p=&peers[i];int n;
        if(p->fd==TN_BAD)continue;
        if(p->gone){member_lost(p,p->gone-1);continue;}
        stream_history(p);
        if(!p->admissionOrder){
            ffa_xfer_tick(p);
            checkpoint_wire_tick(p);
        }
        if(p->connecting) {
            fd_set writeSet,errorSet;struct timeval wait={0,0};int error=0;
#ifdef _WIN32
            int size=sizeof(error);
#else
            socklen_t size=sizeof(error);
#endif
            FD_ZERO(&writeSet);FD_ZERO(&errorSet);FD_SET(p->fd,&writeSet);FD_SET(p->fd,&errorSet);
            n=select((int)p->fd+1,NULL,&writeSet,&errorSet,&wait);
            if(n<0 || SDL_GetTicks()-p->last>10000){failed("Could not reach the host. Check its address and port.");close_peer(p);continue;}
            if(!n)continue;
            getsockopt(p->fd,SOL_SOCKET,SO_ERROR,(char *)&error,&size);
            if(error || FD_ISSET(p->fd,&errorSet)){failed("Could not connect to the host.");close_peer(p);continue;}
            p->connecting=0;
        }
        if(p->off<p->tn) {
#ifdef _WIN32
            n=send(p->fd,(const char *)p->tx+p->off,(int)(p->tn-p->off),0);
#else
            n=send(p->fd,p->tx+p->off,p->tn-p->off,MSG_NOSIGNAL);
#endif
            if(n>0)p->off+=(unsigned)n;else if(n<0 && !blocked()){peer_lost(p,GONE_ERROR);continue;}
            if(p->off==p->tn)p->off=p->tn=0;
        }
        /* Only a requested FFA fallback may drain a burst. Match the sender's
           bounded file budget without increasing the accepted packet size. */
        int reads=0, lost=0;
        do {
            n=recv(p->fd,(char *)p->rx+p->rn,(int)(sizeof(p->rx)-p->rn),0);
            if(n==0 || (n<0 && !blocked())) {
                peer_lost(p,GONE_ERROR);lost=1;break;
            }
            if(n>0){p->rn+=(unsigned)n;p->last=SDL_GetTicks();}
            while(p->rn>=8 && p->fd!=TN_BAD) {
                unsigned size=get32(p->rx);if(size<8 || size>MAX_PACKET){
                    if(p->hello && host && config.party){member_lost(p,GONE_ERROR);break;}
                    if(p->hello && (!host||p->role<TN_PLAYERS))failed("Invalid network message. Match stopped.");
                    close_peer(p);break;
                }
                if(p->rn<size)break;
                handle(p,(int)get32(p->rx+4),p->rx+8,size-8);
                if(p->fd==TN_BAD)break;
                memmove(p->rx,p->rx+size,p->rn-size);p->rn-=size;
            }
        } while(n>0 && p->fd!=TN_BAD && !p->gone && ((ffaX.state==FX_FULL && p==ffaX.from) ||
                (host && p->preloading && p->admissionOrder && p->admissionOrder==ffaNext.order &&
                 ffaNext.upload.package.data && ffaNext.upload.package.received<ffaNext.upload.package.size) ||
                (ffaX.historyAt && p==peers && !host)) && ++reads<(int)ffa_file_batch());
        if(lost)continue;
        if(p->fd!=TN_BAD && !p->hello && SDL_GetTicks()-p->last>10000)close_peer(p);
        if(p->fd!=TN_BAD && p->hello) {
            Uint64 quiet=SDL_GetTicks()-p->last;
            /* N1: a loaded member of a running lobby session that says nothing for five seconds has dropped
               off the network. Its seat goes to the CPU through the membership event and nobody else stops.
               A member that is still loading is given LOAD_MS by the loading waits instead. */
            if(host && config.party && phase==4 && p->loaded && !p->catching){if(quiet>silent_ms())member_lost(p,GONE_SILENT);}
            else if(quiet>(phase==3?120000:host && config.party && phase==4 && !p->loaded?LOAD_MS:15000))peer_lost(p,GONE_SILENT);
        }
    }
    if(host) {
        int mask=(int)player_mask(),n=spectators(),state=(mask<<5)|n;unsigned char data[8];
        if(state!=lastPeerState){lastPeerState=state;put32(data,n);put32(data+4,mask);broadcast(TN_PEERS,data,8,NULL);}
    }
    if(host && phase==4 && SDL_GetTicks()-lastClocks>=AHEAD_EVERY*1000/60) {
        unsigned char b[8+TN_PLAYERS*TN_PLAYERS];unsigned mask=0;Uint64 now=SDL_GetTicks();
        lastClocks=now;
        for(i=0;i<TN_PLAYERS;i++)if(aheadAt[i] && now-aheadAt[i]<AHEAD_FRESH_MS)mask|=1u<<i;
        if(mask){put32(b,roundId);put32(b+4,mask);memcpy(b+8,aheadTable,sizeof(aheadTable));broadcast(TN_CLOCKS,b,sizeof(b),NULL);}
    }
    if(reportUntil && phase!=5 && SDL_GetTicks()>=reportUntil)report_finish();
    custom_tick();
}
static void begin_socket(int r,const char *address,int port) {
    struct sockaddr_in addr;tn_socket fd;int i,on=1;
    if(r<0 || r>2 || port<1024 || port>65535)return;
    for(i=0;i<PEERS;i++)close_peer(&peers[i]);
    custom_reset();
    ffa_reset();ffaReserved=0;
    if(ffaX.enabled && getenv("BT3_CHECKPOINT_RESERVED_PACKAGE") &&
       !ffa_reserve(getenv("BT3_CHECKPOINT_RESERVED_PACKAGE"))){
        failed("Could not prepare reserved fighter.");return;
    }
    ffa_preload(getenv("BT3_CHECKPOINT_WARRIOR_FILE"));ffa_source();
    reap(1);
    if(listener!=TN_BAD){closesocket(listener);listener=TN_BAD;}
    memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_port=htons((unsigned short)port);
    fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(fd==TN_BAD){say("Could not create the room connection.");return;}
    checkpointMidHolding=checkpointMidDone=checkpointMidUsed=0;checkpointRecoveryRearmed=1;checkpointCatchupStarted=0;checkpointWholeOriginFrame=checkpointWholeOriginTick=0;checkpointRefreshSerial=checkpointRefreshBoundary=0;checkpointWarmDelay=0;checkpointRefreshAttempts=0;checkpointRefreshReply=0;checkpointObserver=0;checkpointFollowReported=0;replayLoaded=replayError=0;memset(&replayFeed,0,sizeof(replayFeed));host=r==0;role=host?0:TN_OBSERVER;memset(ready,0,sizeof(ready));phase=2;lastPeerState=-1;roomSpectators=roomMask=0;
    config.party=TagNet_IsParty();config.practice=config.party;config.mode=TL_TEAM;config.preset=0;config.heal=2;
    memset(&tournament,0,sizeof(tournament));pendingSkip=0;
    if(host){for(i=0;i<TN_FIGHTERS;i++)config.owner[i]=-1;config.owner[0]=0;config.revision++;
        if(config.party){
            memset(&partyRoom,0,sizeof(partyRoom));partyRoom.revision=partyRoom.generation=1;partyRoom.members[0].present=1;
            for(i=0;i<TL_MEMBERS;i++){partyRoom.members[i].loadout.chara=0;partyRoom.members[i].generation=1;}
            config.lobby=partyRoom;
        }
    }
    if(r==0) {
        addr.sin_addr.s_addr=htonl(getenv("BT3_LOCAL_RELAY_DEMO")?INADDR_LOOPBACK:INADDR_ANY);
        const char *local=getenv("BT3_PREVIEW_ADDRESS");
        if(getenv("BT3_LOCAL_RELAY_DEMO") && local){
            if(inet_pton(AF_INET,local,&addr.sin_addr)!=1 || !addr.sin_addr.s_addr){
                closesocket(fd);phase=1;say("Invalid preview interface.");return;
            }
        }
        setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,(const char *)&on,sizeof(on));
        if(bind(fd,(struct sockaddr *)&addr,sizeof(addr)) || listen(fd,32)){closesocket(fd);phase=1;say("Could not open that port. Try a different port.");return;}
        listener=fd;nonblock(fd);say("Room open. Invite players or spectators.");
        if(getenv("BT3_TAG_TEST_HOST_SPECTATOR"))TagNet_SwitchRole(0,-1);
    } else {
        /* Numeric addresses keep connection setup bounded; DNS/UI can be
           added separately without blocking the simulation thread. */
        if(inet_pton(AF_INET,address,&addr.sin_addr)!=1){closesocket(fd);phase=1;say("Enter the host's IPv4 address.");return;}
        nonblock(fd);
        i=connect(fd,(struct sockaddr *)&addr,sizeof(addr));
        if(i && !blocked()){closesocket(fd);phase=1;say("Could not connect to the host.");return;}
        peers[0].fd=fd;peers[0].last=SDL_GetTicks();peers[0].connecting=i!=0;
        {unsigned char h[40];put32(h,MAGIC);put32(h+4,PROTOCOL);put32(h+8,config.disc);put32(h+12,(unsigned)(identity>>32));put32(h+16,(unsigned)identity);put32(h+20,r==2 && getenv("BT3_CHECKPOINT_OBSERVER") && checkpoint_wire_enabled()?(viewing_ffa()?4:3):r);put32(h+24,(unsigned)(dataIdentity>>32));put32(h+28,(unsigned)dataIdentity);put32(h+32,TagNet_IsParty());put32(h+36,TN_PLATFORM);send_packet(&peers[0],TN_HELLO,h,40);}
        say("Connecting to the host...");
    }
}
static void commands(void) {
    int start,edit,r,port,rd,leave,sw,fighter,mode,practice,custom,customFighter,customCpu;unsigned customRevision;char address[128];TagNetConfig c;TlLoadout customSelection;
    SDL_LockSpinlock(&uiLock);start=pendingStart;pendingStart=0;r=pendingRole;port=pendingPort;
    memcpy(address,pendingAddress,sizeof(address));edit=pendingEdit;pendingEdit=0;c=pendingConfig;
    rd=pendingReady;pendingReady=-1;leave=pendingLeave;pendingLeave=0;
    sw=pendingSwitch;pendingSwitch=-1;fighter=pendingFighter;mode=pendingMode;if(mode>=0){chosenPreset=pendingPreset;chosenTeams=pendingTeams;}pendingMode=-1;practice=pendingPractice;pendingPractice=0;
    custom=pendingCustom;pendingCustom=-1;customFighter=pendingCustomFighter;customRevision=pendingCustomRevision;customSelection=pendingCustomSelection;customCpu=pendingCustomCpu;
    SDL_UnlockSpinlock(&uiLock);
    if(customSync){edit=0;sw=-1;custom=-1;rd=-1;mode=-1;practice=0;}
    if(mode>=0 && host && TagNet_IsPractice())end_practice(mode);
    if(pendingKick>0) {
        int k,id=pendingKick;pendingKick=-1;
        if(host && config.party)for(k=0;k<PEERS;k++)if(peers[k].hello && peers[k].role==id){member_lost(&peers[k],GONE_KICKED);break;}
    }
    if(pendingPracticeEdit) {unsigned char b[4];put32(b,roundId);if(!host && TagNet_IsPractice())send_packet(&peers[0],TN_PRACTICE_EDIT,b,4);pendingPracticeEdit=0;}
    if(pendingLoadout) {
        unsigned char b[4+sizeof(TlLoadout)];unsigned k;put32(b,roundId);for(k=0;k<sizeof(TlLoadout)/4;k++)put32(b+4+k*4,((unsigned *)&editedLoadout)[k]);
        if(!host && TagNet_IsPractice())send_packet(&peers[0],TN_PRACTICE_LOADOUT,b,sizeof(b));pendingLoadout=0;
    }
    if(practice && host && config.party && phase==2) {TagNetConfig next=config;next.practice=1;partyRoom.phase=TL_WAITING;next.lobby=partyRoom;memset(&tournament,0,sizeof(tournament));apply_edit(&next);}
    if(pendingSkip) {pendingSkip=0;if(host && phase==2 && config.party && TlTournament_CpuMatch(&tournament)){TlTournament_Advance(&tournament,(config.seed+tournament.match)&1);tournament_match();}}
    if(leave) {
        if(phase==5 || (nativeMenu && phase==2)) {
            if(phase==2){broadcast(TN_LEAVE,NULL,0,NULL);pump();}
            int i;for(i=0;i<PEERS;i++)close_peer(&peers[i]);
            reap(1);
            if(listener!=TN_BAD){closesocket(listener);listener=TN_BAD;}
            phase=1;role=-1;host=0;say("");
            custom_reset();
        } else {broadcast(TN_LEAVE,NULL,0,NULL);pump();failed("You left the room.");}
    }
    if(start && phase<=2)begin_socket(r,address,port);
    if(edit && phase==2 && !tournament.active && c.revision==config.revision && host && valid(&c)) {
        /* UI may move a claimed fighter, but must not create/remove a client. */
        unsigned old=player_mask(),next=0;int i;
        for(i=0;i<c.size[0]+c.size[1];i++)if(c.owner[i]>=0)next|=1u<<c.owner[i];
        if(next==old){c.seed=config.seed;c.disc=config.disc;apply_edit(&c);}
    } else if(edit && phase==2 && !host && role<TN_PLAYERS) {
        unsigned char data[sizeof(c)];unsigned i;
        for(i=0;i<sizeof(c)/4;i++)put32(data+i*4,((unsigned *)&c)[i]);send_packet(&peers[0],TN_EDIT,data,sizeof(data));
    }
    if(sw>=0 && phase==2) {
        if(host)switch_role(NULL,sw,fighter);
        else {unsigned char p[12];put32(p,config.revision);put32(p+4,sw);put32(p+8,fighter);send_packet(&peers[0],TN_ROLE,p,12);}
    }
    if(custom>=0 || custom==-2) {
        if(phase!=2 || customRevision!=(unsigned)config.revision ||
           !custom_choose(custom,(unsigned)customFighter,&customSelection,customCpu))
            say("The saved fighter could not be shared. Check your slot and the room's form limit, then select again.");
    }
    if(rd>=0 && !customSync && phase==2 && role<TN_PLAYERS && role>=0 && sw<0 && !edit) {
        if(rd && (!custom_local_ready() || (!config.practice && getenv("BT3_TAG_CUSTOM_TEST_INDEX") && !customProbeDone))) {
            if(strcmp(message,"Waiting for custom character verification."))say("Waiting for custom character verification.");
            rd=0;
        }
        ready[role]=rd;if(host)ready_packet();else {
            unsigned char p[4+4*TN_PLAYERS]={0};put32(p,config.revision);put32(p+4+4*role,rd);send_packet(&peers[0],TN_READY,p,sizeof(p));
        }
    }
}
/* The host chooses the session's input delay from the pings it measured in the room: the longest way between
   two players in blanks (guest to guest goes through the host: half of the two longest round trips together),
   less the three blanks the players are left to predict; 2 to 5. BT3_TAG_NET_DELAY=<n> fixes it. */
static int choose_delay(void) {
    const char *s=getenv("BT3_TAG_NET_DELAY");int i,first=0,second=0,d;
    if(s && *s>='0' && *s<='9')d=atoi(s);
    else {
        for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role<TN_PLAYERS && (input_mask()&(1u<<peers[i].role)) && peers[i].ping>0) {
            if(peers[i].ping>first){second=first;first=peers[i].ping;}
            else if(peers[i].ping>second)second=peers[i].ping;
        }
        d=((first+second)*60+1999)/2000-3;
    }
    return d<DELAY?DELAY:d>DELAY_MAX?DELAY_MAX:d;
}
/* A player who joined a moment ago is pinged at once, and a match waits (a second and a half at most) for that
   first answer, so that the choice above never falls on a missing ping. */
static int pings_known(void) {
    const char *s=getenv("BT3_TAG_NET_DELAY");int i;
    if(s && *s>='0' && *s<='9')return 1;
    for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role<TN_PLAYERS && peers[i].ping<0 && SDL_GetTicks()-peers[i].joined<1500)return 0;
    return 1;
}
/* Opt-in room regression (BT3_TAG_TEST_TEAM=<team>[m]) in a room of three to five teams: this member takes a
   free fighter of that team or, with m or when none is free, moves its own fighter there with the edit that
   L1 / R1 send. 1 until its fighter is on that team, so it does not ready before. */
static int test_team(void) {
    static int asked;const char *s=getenv("BT3_TAG_TEST_TEAM");int want,at=-1,open=-1,i,n=config.size[0]+config.size[1];
    if(!s || !TagNet_TeamRoom(&config))return 0;
    want=atoi(s)-1;
    for(i=0;i<n;i++){if(config.owner[i]==role)at=i;else if(open<0 && config.owner[i]<0 && config.lobby.draft.team[i]==want)open=i;}
    if(at<0 || config.lobby.draft.team[at]==want)return 0;
    if(asked!=config.revision) {
        asked=config.revision;
        if(!strchr(s,'m') && open>=0)TagNet_SwitchRole(1,open);
        else {TagNetConfig c=config;c.lobby.draft.team[at]=want;if(host && TagNet_ArrangeTeams(&c,at)<0)return 0;TagNet_Edit(&c);}
    }
    return 1;
}
static int all_ready(void) {
    int i;unsigned mask=player_mask();
    if(tournament.active==2)return 0;
    if(config.party && !config.practice){if(!ready[0])return 0;}
    else if(!mask)return 0;
    /* Opt-in room regression: exchange the host and first observer's seats
       before the first match, then exchange them back before the rematch. */
    if(getenv("BT3_TAG_TEST_ROLE_SWAP") && role!=(roundId==0?TN_OBSERVER:0))return 0;
    if(getenv("BT3_TAG_TEST_PLAYERS") && (!config.party || config.practice) && popcount(mask)<atoi(getenv("BT3_TAG_TEST_PLAYERS")))return 0;
    if(config.party && !config.practice && !tournament.active && getenv("BT3_TAG_PARTY_FLOW") && getenv("BT3_TAG_TEST_PLAYERS")) {
        int wanted=atoi(getenv("BT3_TAG_TEST_PLAYERS"));if(config.mode==TL_GAUNTLET && wanted>5)wanted=5;
        if(popcount(mask)<wanted)return 0;
    }
    for(i=0;i<TN_PLAYERS;i++)if((mask&(1u<<i)) && !ready[i])return 0;
    if(custom_sync_step())return 0;
    if(!custom_local_ready() || !Wnc_CanStart(&customCatalog))return 0;
    return 1;
}
void TagNet_MenuPoll(void) {commands();pump();publish();}
int TagNet_HostPoll(void) {
    if(!hostMenu)return 0;
    commands();pump();coordinator();publish();
    return phase==5 || phase<2 || (phase==2 && !config.practice);
}
int TagNet_DataProgress(unsigned done,unsigned total) {
    extern int TagOnlineMenu_Frame(void);
    if(total)snprintf(message,sizeof(message),"Checking game compatibility... %u%% (%u / %u files)",done*100/total,done,total);
    else snprintf(message,sizeof(message),"Checking game compatibility...");
    publish();return TagOnlineMenu_Frame();
}
int TagNet_Room(void) {
    extern void TagOnlineMenu_Open(void),TagOnlineMenu_Close(void);
    extern void TagOnline_SaveScope(int);
    extern unsigned long long TagOnline_SaveFingerprint(void);
    extern int TagOnlineMenu_Frame(void);
    static unsigned long long offlineSaveHash;
    static int checkingSave;
    int i,leaveMenu=0;
    /* Battle_Term has completed before returning here. File handles and the
       session registry must remain alive until this safe point. */
    customWorldLive=0;
    if(customCleanupPending)custom_cleanup();
    if(getenv("BT3_TAG_SAVE_CHECK") && !checkingSave){offlineSaveHash=TagOnline_SaveFingerprint();checkingSave=1;}
    TagOnline_SaveScope(1);
    hostMenu=0;nativeMenu=1;TagOnlineMenu_Open();
    if(!roomInitialized) {
#ifdef _WIN32
        WSADATA w;WSAStartup(MAKEWORD(2,2),&w);
#endif
        for(i=0;i<PEERS;i++){peers[i].fd=TN_BAD;peers[i].ping=-1;}
        identity=build_identity();roomInitialized=1;phase=1;
        { extern unsigned long long TagNet_DataIdentity(void);
          say("Checking game compatibility...");publish();TagOnlineMenu_Frame();
          dataIdentity=TagNet_DataIdentity();
          {extern int TagNet_DataCancelled(void);if(TagNet_DataCancelled()){roomInitialized=0;leaveMenu=1;goto close_menu;}}
          if(!identity || !dataIdentity){failed("Could not check the native build or game files. Restore the complete game data.");} }
        config.revision=1;config.disc=PortGame_IsBT4();config.seed=0x127391;
        {extern int Port_GameSpeed(void);config.speed=Port_GameSpeed();}
        config.stage=2;config.music=0;config.time=3;config.cpu=2;config.size[0]=config.size[1]=3;
        for(i=0;i<10;i++){config.chara[i]=i%2?31:3;config.owner[i]=-1;config.cpuLevel[i]=-1;}
        config.owner[0]=0;
        for(i=0;i<TN_OPTIONS;i++)config.options[i]=Port_TagOption(i);
        if(TagNet_TestCase()==103 && getenv("BT3_PERSISTENT_FFA") && getenv("BT3_FFA_MAP")){
            const char *value=getenv("BT3_FFA_MAP");
            char *end=NULL;
            long stage=strtol(value,&end,10);
            if(end!=value && !*end && stage>=0 && stage<PortGame_StageCount() && stage!=35){
                config.stage=(int)stage;
                fprintf(stderr,"FFA stage configured=%d\n",config.stage);
            }
        }
        if(getenv("BT3_TAG_TEST_SIZE")) {
            int a=3,b=3;sscanf(getenv("BT3_TAG_TEST_SIZE"),"%d,%d",&a,&b);
            if(a>=1&&a<=5&&b>=1&&b<=5){config.size[0]=a;config.size[1]=b;for(i=0;i<10;i++)config.owner[i]=-1;config.owner[0]=0;}
        }
        if(TagNet_TestCase()) {
            for(i=0;i<10;i++)config.owner[i]=-1;
            config.owner[0]=0;/* Player seats are assigned when peers join. */
            if(!getenv("BT3_PERSISTENT_FFA"))config.options[TAG_OPT_CINEMATIC_PAUSE]=2;
            else {
                const char *list=getenv("BT3_FFA_BOT_ROSTER");
                for(i=0;list && *list && i<10;i++){
                    char *end;long id=strtol(list,&end,10);
                    if(end==list || (*end && *end!=','))break;
                    if(id>=0 && id<250 && PortGame_IsOnlineCharacter((int)id))config.chara[i]=(int)id;
                    list=*end?end+1:end;
                }
                fprintf(stderr,"FFA rules speed=%d pause=%d fighters=%d,%d\n",config.speed,config.options[TAG_OPT_CINEMATIC_PAUSE],config.chara[0],config.chara[1]);
            }
            config.options[TAG_OPT_EXTRA_INTROS]=0;
            if(TagNet_TestCase()==2) {

                config.chara[0]=3;config.chara[1]=PortGame_IsBT4()?31:34;
                config.options[TAG_OPT_FUSION_SECONDS]=10;config.options[TAG_OPT_FUSION_SWAP_SECONDS]=5;
            }
            if(TagNet_TestCase()==3 || TagNet_TestCase()==4) {
                for(i=0;i<10;i++)config.chara[i]=10;
                config.options[TAG_OPT_SHARED_CLASH]=0;
                config.options[TAG_OPT_BEAM_ASSIST_CPU]=0;
            }
            if(TagNet_TestCase()==6 || TagNet_TestCase()==7) {
                config.chara[0]=0;config.chara[1]=3;
                config.options[TAG_OPT_LOCAL_CINEMATICS]=1;
                config.options[TAG_OPT_SHARED_TRANSFORM]=0;
                config.options[TAG_OPT_SHARED_ULTIMATE]=0;
            }
        }
        if(phase!=5)say("");
        if(phase!=5){const char *h=getenv("BT3_TAG_HOST"),*j=getenv("BT3_TAG_JOIN"),*w=getenv("BT3_TAG_WATCH");
         if(h)TagNet_Start(0,"",atoi(h));
         else if(j||w){char a[128];int p=7001;if(sscanf(j?j:w,"%127[^:]:%d",a,&p)>=1)TagNet_Start(w?2:1,a,p);}}
    }
    if(!Port_RollCan())failed("Rollback state files are missing. Rebuild or restore the complete native build.");
    while(phase!=3) {
        commands();pump();
        if(phase==2 && getenv("BT3_TAG_CUSTOM_TEST_EXIT_AFTER") &&
           atoi(getenv("BT3_TAG_CUSTOM_TEST_EXIT_AFTER"))>0 &&
           roundId>=(unsigned)atoi(getenv("BT3_TAG_CUSTOM_TEST_EXIT_AFTER"))) {
            TagNet_Leave();commands();leaveMenu=1;break;
        }
        if(host && phase==2 && !customSync) {
            extern int Port_GameSpeed(void);int speed=Port_GameSpeed();
            if(config.speed!=speed){TagNetConfig c=config;c.speed=speed;apply_edit(&c);}
        }
        if((!identity || !dataIdentity) && phase!=5)failed("Could not check the native build or game files. Restore the complete game data.");
        if(phase==2 && getenv("BT3_TAG_TEST_ROLE_SWAP")) {
            if(host) {
                if(roundId==0 && role==0 && player_mask()==3 && spectators()>0)TagNet_SwitchRole(0,-1);
                if(roundId==1 && role==TN_OBSERVER && player_mask()==2)TagNet_SwitchRole(1,0);
            } else if(getenv("BT3_TAG_WATCH")) {
                if(roundId==0 && role==TN_OBSERVER && roomMask==2)TagNet_SwitchRole(1,0);
                if(roundId==1 && role==0)TagNet_SwitchRole(0,-1);
            }
        }
        if((getenv("BT3_TAG_AUTO_READY") || (config.party && config.practice)) && phase==2 && role>=0 && role<TN_PLAYERS && (host || peers[0].hello) && !ready[role] && !test_team())TagNet_Ready(1);
        if(config.party && !config.practice && !tournament.active && getenv("BT3_TAG_PARTY_FLOW") && phase==2 && role>0 && role<TN_PLAYERS && !(player_mask()&(1u<<role)))TagNet_SwitchRole(1,-1);
        if(host && config.party && tournament.active==2 && getenv("BT3_TAG_PARTY_FLOW"))TagNet_ReturnPractice();
        if(host && phase==2 && config.party && !config.practice && config.mode==TL_TOURNAMENT && !tournament.active && getenv("BT3_TAG_TEST_DRAFT")) {
            /* Opt-in room regression: the host deals the setup slots to tournament teams once per setup page. */
            static unsigned dealt;
            if(dealt!=roundId+1) {
                TagNetConfig c=config;const char *s=getenv("BT3_TAG_TEST_DRAFT");
                dealt=roundId+1;
                for(i=0;i<10 && *s;i++){c.lobby.draft.team[i]=atoi(s);while(*s && *s!=',')s++;if(*s)s++;}
                if(valid(&c))apply_edit(&c);
            }
        }
        if(host && phase==2 && all_ready() && valid(&config) && pings_known()) {
            if(config.party && !config.practice && config.mode==TL_TOURNAMENT && !tournament.active){begin_tournament();continue;}
            if(getenv("BT3_TAG_TEST_HIGH_FUSION") && popcount(player_mask())==10 && config.owner[0]==0) {
                TagNetConfig c=config;
                for(i=0;i<TN_FIGHTERS;i++) {
                    int p=c.owner[i];
                    c.owner[i]=p==0?8:p==8?0:p==1?9:p==9?1:p;
                }
                apply_edit(&c);continue;
            }
            unsigned char p[12];inputDelay=choose_delay();put32(p,config.revision);put32(p+4,++roundId);put32(p+8,inputDelay);broadcast(TN_START,p,12,NULL);phase=3;say("Loading the match...");
        }
        publish();
        if(TagOnlineMenu_Frame()){leaveMenu=1;break;}
        if(phase==5 && getenv("BT3_TAG_AUTO_READY")){leaveMenu=1;break;}
    }
close_menu:
    TagOnlineMenu_Close();nativeMenu=0;
    if(leaveMenu || phase==5) {
        broadcast(TN_LEAVE,NULL,0,NULL);pump();
        for(i=0;i<PEERS;i++)close_peer(&peers[i]);
        reap(1);
        if(listener!=TN_BAD){closesocket(listener);listener=TN_BAD;}
        phase=1;role=-1;host=0;roomMask=roomSpectators=0;
        custom_reset();
        memset(ready,0,sizeof(ready));pendingLeave=pendingStart=pendingEdit=0;
        pendingReady=pendingSwitch=-1;publish();TagNet_Enable(0);TagOnline_SaveScope(0);
        if(checkingSave){TagNet_TestCheck(offlineSaveHash==TagOnline_SaveFingerprint(),2600);checkingSave=0;}
        return 0;
    }
    memset(botSetting,0,sizeof(botSetting));
    memset(&rules,0,sizeof rules);ffaSequence=0;SDL_LockSpinlock(&uiLock);memset(&ffaBoard,0,sizeof(ffaBoard));memset(ffaNames,0,sizeof(ffaNames));memset(ffaNamed,0,sizeof(ffaNamed));SDL_UnlockSpinlock(&uiLock);
    SDL_SetAtomicInt(&receiverPace,0);
    memset(respawnAt,0,sizeof(respawnAt));memset(ffaKo,0,sizeof(ffaKo));memset(ffaKills,0,sizeof(ffaKills));memset(ffaDeaths,0,sizeof(ffaDeaths));
    frame=live=checked=sentDigest=0;memset(have,0,sizeof(have));TagNet_Watch(0,0);
    ND_Reset(roundId);
    nextSend=inputDelay+1;
    {const char *s=getenv("BT3_TAG_NET_WINDOW");reach=s?atoi(s):8;if(reach<ROLLBACK)reach=ROLLBACK;if(reach>WINDOW_MAX)reach=WINDOW_MAX;}
    memset(aheadTable,AHEAD_NONE,sizeof(aheadTable));memset(aheadAt,0,sizeof(aheadAt));balance=0;lastClocks=0;balancedAt=~0u;
    memset(&lap,0,sizeof(lap));memset(records,0,sizeof(records));memset(&reportMine,0,sizeof(reportMine));memset(&reportTheirs,0,sizeof(reportTheirs));
    reportUntil=0;reportFrom=-1;reportRelayed=0;recordOn=0;
    fprintf(stderr,"tagnet: input delay %d, window %d\n",inputDelay,reach);
    begun=resim=loaded=go=returned=0;
    hostWait=0;toldWait=shownWait=~0u;waitSince=0;
    practiceEnd=0;chosenMode=-1;
    battleWinner=-1;battleTeams=0;battleTeam=-1;
    if(TagNet_TeamRoom(&config)) {
        fprintf(stderr,"tagnet: %d teams, by setup slot:",config.lobby.draft.teams);
        for(i=0;i<config.size[0]+config.size[1];i++)fprintf(stderr,"%s%d",i==config.size[0]?" / ":" ",config.lobby.draft.team[i]+1);
        fprintf(stderr,"; players");for(i=0;i<config.size[0]+config.size[1];i++)fprintf(stderr," %d",config.owner[i]+1);fputc('\n',stderr);
    }
    practiceMenu=practiceChoice=0;practiceButtons=0;ffaConfirmHeld=0;
    historyCount=eventCount=replayReported=0;
    disconnectedMask=0;
    for(i=0;i<TN_PLAYERS;i++){inputStart[i]=config.lobby.members[i].present?0:~0u;inputEnd[i]=~0u;}
    for(i=0;i<PEERS;i++){peers[i].loaded=peers[i].finished=peers[i].catching=0;peers[i].replayCursor=peers[i].replayAck=0;memset(peers[i].hashStamp,255,sizeof(peers[i].hashStamp));}
    memset(inputStamp,255,sizeof(inputStamp));memset(usedStamp,255,sizeof(usedStamp));memset(digestStamp,255,sizeof(digestStamp));
    for(i=0;i<=inputDelay;i++) {int p;for(p=0;p<TN_PLAYERS;p++)if(input_mask()&(1u<<p))input_take(p,i,idle);}
    if(host && config.party && config.practice) {
        hostMenu=1;loaded=1;coordinatorLoadStart=SDL_GetTicks();coordinatorClock=SDL_GetTicksNS();coordinatorLogged=0;
        fprintf(stderr,"tagnet: host remains on native mode menu; no practice battle loaded\n");
        return 2;
    }
    customWorldLive=1;
    return 1;
}
/* N7: a copy that waits for the others for more than a second says for whom, and Start held for a second
   leaves the room. Presentation and a local command only. */
static void waiting(unsigned mask) {
    char who[80]="",text[224];unsigned char pad[PAD];Uint64 now=SDL_GetTicks();int p,n=0;
    if(!waitSince){waitSince=now;holdSince=0;shownWait=~0u;}
    if(now-waitSince<1000)return;
    if(mask!=shownWait) {
        shownWait=mask;
        for(p=0;p<TN_PLAYERS;p++)if(mask&(1u<<p)){if(n)n+=snprintf(who+n,sizeof(who)-n,", ");n+=snprintf(who+n,sizeof(who)-n,Port_TagText("P%d"),p+1);}
        n=snprintf(text,sizeof(text),Port_TagText("Waiting for %s..."),mask?who:Port_TagText("the other players"));
        if(n>0 && n<(int)sizeof(text)-1)snprintf(text+n,sizeof(text)-n,"\n%s",Port_TagText("Hold Start to leave the room."));
        Port_UiBanner(text,0);
        fprintf(stderr,"tagnet: waiting for");
        if(!mask)fprintf(stderr," the other players");
        for(p=0;p<TN_PLAYERS;p++)if(mask&(1u<<p))fprintf(stderr," P%d",p+1);
        fputc('\n',stderr);
    }
    memcpy(pad,idle,PAD);Port_PadRead(0,pad);
    if(!(pad[0]&8) || getenv("BT3_TAG_TEST_HOLD_START")) {
        if(!holdSince)holdSince=now;
        else if(now-holdSince>=1000){holdSince=now;TagNet_Leave();}
    } else holdSince=0;
}
static void waited(void) {if(waitSince && shownWait!=~0u)Port_UiBanner(NULL,0);waitSince=0;}
/* The host knows who has not loaded or not returned; its guests show the same seats. */
static void host_waits(unsigned mask) {
    unsigned char b[4];
    if(mask==toldWait)return;
    toldWait=mask;put32(b,mask);broadcast(TN_WAIT,b,4,NULL);
}
static void checkpoint_observer_abort(void){
 if(!checkpoint_observer_follow())return;
 fprintf(stderr,"checkpoint observer: REFRESH REQUIRED feed_state=%d local_frame=%u; old replay cache discarded, no automatic snapshot supplied\n",peers[0].feedDone,frame);
 replayLoaded=0;replayError=1;memset(&replayFeed,0,sizeof(replayFeed));
 send_packet(&peers[0],TN_LEAVE,NULL,0);flush(&peers[0]);close_peer(&peers[0]);
 failed("Spectator input history is unavailable. A fresh checkpoint is required.");
}
static void checkpoint_observer_probes(void){
 if(getenv("BT3_CHECKPOINT_OBSERVER_PERMISSION_TEST")) {
  unsigned char bad[12+PAD],packet[4];memset(bad,0,sizeof(bad));put32(bad,0);put32(bad+4,1);put32(bad+8,roundId);put32(packet,roundId);
  send_packet(&peers[0],TN_INPUT,bad,sizeof(bad));send_packet(&peers[0],TN_ROLE,bad,12);
  send_packet(&peers[0],TN_FINISHED,packet,4);send_packet(&peers[0],TN_EDIT,&config,sizeof(config));
 }
}
/* Directed active-replay recovery. Old native state and replay history stay
   held while only socket transfer metadata moves to the newer generation. */
static int checkpoint_mid_receive(void){Peer *p=&peers[0];Uint64 start=SDL_GetTicks(),sent=0;uint64_t previous=checkpoint_mid_history_hash(),missing=p->feedNext;
 if(!checkpointMidHolding || !getenv("BT3_CHECKPOINT_MID_REFRESH_TEST") || !getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST") || checkpointRefreshAttempts>=2)return 0;
 checkpointRefreshContext=checkpoint_feed_context(&p->checkpointRx.info);
 if(!TcVerify_Encode(&checkpointRefreshContext,missing,checkpointRefreshContext.snapshot,TC_VERIFY_REQUEST,checkpointRefreshRequest,sizeof(checkpointRefreshRequest)))return 0;
 checkpointRefreshAttempts++;checkpointRefreshReply=TC_VERIFY_WAIT;
 fprintf(stderr,"checkpoint mid refresh: WAIT old_serial=%llu missing=%llu local=%u; native world and old replay held\n",(unsigned long long)checkpointRefreshContext.serial,(unsigned long long)missing,frame);
 while(phase==4 && SDL_GetTicks()-start<30000){
  if(checkpointRefreshReply==TC_VERIFY_WAIT && (!sent || SDL_GetTicks()-sent>=200)){send_packet(p,TN_CHECKPOINT_REFRESH,checkpointRefreshRequest,sizeof(checkpointRefreshRequest));sent=SDL_GetTicks();}
  pump();if(checkpointRefreshReply<0 || p->checkpointDone<0)return 0;
  if(checkpointRefreshReply==TC_VERIFY_ACCEPT && p->checkpointDone==1){int ok=previous==checkpoint_mid_history_hash() && p->checkpointRx.info.serial>checkpointRefreshContext.serial && p->checkpointRx.info.boundary>checkpointRefreshContext.boundary && TcRefresh_ForwardWorld(checkpointRefreshContext.boundary,replayFeed.readMax,missing,p->checkpointRx.info.boundary);
   fprintf(stderr,"checkpoint mid refresh: %s serial=%llu boundary=%llu world_read=%llu; old replay checksum retained until native transaction\n",ok?"STAGED":"FAIL",(unsigned long long)p->checkpointRx.info.serial,(unsigned long long)p->checkpointRx.info.boundary,(unsigned long long)replayFeed.readMax);return ok;}
  Gs_HoldFrame();SDL_Delay(2);
 }
 fprintf(stderr,"checkpoint mid refresh: FAIL timeout; held world never activated\n");return 0;
}
/* Pre-apply refresh only: no old world or rollback state may be live here. */
static int checkpoint_observer_preflight(Peer *p){Uint64 start=SDL_GetTicks(),delayStart=start,requestAt=0;unsigned delay=0;const char *setting=getenv("BT3_CHECKPOINT_REFRESH_HOLD_MS");
 if(!getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST"))return checkpoint_observer_prime(p);
 int warm=ffaCold && !replayLoaded && frame && p->feedDone==-2 && p->checkpointDone==1 && !replayError && !checkpointProofStatus;
 if(replayLoaded || (!warm && (frame || begun)) || !checkpointWholeOriginFrame)return 0;
 if(!warm && setting){delay=(unsigned)strtoul(setting,NULL,10);if(delay>15000)return 0;}
 fprintf(stderr,"checkpoint refresh: PREAPPLY HOLD ms=%u frame=%u; only newcomer held\n",delay,frame);
 while(phase==4 && SDL_GetTicks()-delayStart<delay){commands();pump();Gs_HoldFrame();SDL_Delay(2);}
 if(!warm && !checkpoint_observer_prime(p))return 0;
 while(phase==4 && SDL_GetTicks()-start<30000){
  commands();pump();
  if(p->checkpointDone<0 || p->feedDone==-1)return 0;
  if(p->checkpointDone==1 && p->feedSeen>0 && p->feedDone>=0){fprintf(stderr,"checkpoint refresh: PREAPPLY READY serial=%llu boundary=%llu attempts=%u; current confirmed feed available, native state still untouched\n",(unsigned long long)p->checkpointRx.info.serial,(unsigned long long)p->checkpointRx.info.boundary,checkpointRefreshAttempts);return 1;}
  if(p->feedDone==-2){
   if(!checkpointRefreshReply){
    checkpointRefreshContext=checkpoint_feed_context(&p->checkpointRx.info);
    if(checkpointRefreshAttempts>=2 || !TcVerify_Encode(&checkpointRefreshContext,p->feedNext,checkpointRefreshContext.snapshot,TC_VERIFY_REQUEST,checkpointRefreshRequest,sizeof(checkpointRefreshRequest)))return 0;
    checkpointRefreshAttempts++;checkpointRefreshReply=TC_VERIFY_WAIT;requestAt=0;
    fprintf(stderr,"checkpoint refresh: REQUEST old_serial=%llu missing=%llu attempt=%u; no native apply\n",(unsigned long long)checkpointRefreshContext.serial,(unsigned long long)p->feedNext,checkpointRefreshAttempts);
   }
   if(checkpointRefreshReply<0)return 0;
   if(!requestAt || SDL_GetTicks()-requestAt>=200){send_packet(p,TN_CHECKPOINT_REFRESH,checkpointRefreshRequest,sizeof(checkpointRefreshRequest));requestAt=SDL_GetTicks();}
  }
  if(checkpointRefreshReply==TC_VERIFY_ACCEPT && p->checkpointDone==1 && !replayFeed.ready){
   checkpointRefreshReply=0;if(!checkpoint_observer_prime(p))return 0;
  }
  Gs_HoldFrame();SDL_Delay(2);
 }
 fprintf(stderr,"checkpoint refresh: REJECT preapply deadline; no spectator activation\n");return 0;
}
void TagNet_Loaded(void) {
    Uint64 since=SDL_GetTicks();int i;
    if(!TagNet_Active())return;
    if(getenv("BT3_TAG_TEST_LOAD_DELAY_MS") && (!getenv("BT3_TAG_TEST_LOAD_DELAY_ROUND") || (unsigned)atoi(getenv("BT3_TAG_TEST_LOAD_DELAY_ROUND"))==roundId)) {
        unsigned delay=(unsigned)atoi(getenv("BT3_TAG_TEST_LOAD_DELAY_MS"));
        while(phase!=5 && SDL_GetTicks()-since<delay){commands();pump();Gs_HoldFrame();SDL_Delay(2);}
        if(phase==5)return;
        since=SDL_GetTicks();
    }
    unsigned char packet[4];put32(packet,roundId);
    loaded=1;if(!host)send_packet(&peers[0],TN_LOADED,packet,4);
    if(!host && checkpointObserver) {
        int complete=0;phase=4;
        fprintf(stderr,"checkpoint observer: PRELOADED role=%d mask=%u epoch=%u; simulation held\n",role,input_mask(),roundId);
        while(phase==4) {
            commands();pump();
            if(checkpoint_observer_apply() && peers[0].checkpointDone==1) {
                extern void TagOnline_Seed(void);
                if(!checkpoint_observer_preflight(&peers[0])){failed("Checkpoint observer replay preparation rejected.");return;}
                TagOnline_Seed();go=1;fprintf(stderr,"checkpoint observer: RESOURCE READY; local neutral warmup before checked restore, no source inputs sent\n");return;
            }
            if(!complete && peers[0].checkpointDone==1 && peers[0].feedDone==1) {
                complete=1;
                fprintf(stderr,"checkpoint observer: PREFETCH PASS rows=%u mask=%u frame=%u; no simulation apply/admission\n",peers[0].feedSeen,input_mask(),frame);
                checkpoint_observer_probes();
            }
            if(SDL_GetTicks()-since>(preview_ten()?checkpoint_queue_ms()+15000u:90000u)){failed("Checkpoint observer preload timed out.");break;}
            Gs_HoldFrame();SDL_Delay(2);
        }
        return;
    }
    while(!go && phase!=5) {
        unsigned late=0;
        commands();pump();
        if(host) {
            for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role<TN_PLAYERS && !peers[i].loaded) {
                /* N5: a lobby match starts without a member that cannot load; the membership event makes
                   its fighter a CPU from an agreed blank on every copy. */
                if(config.party && SDL_GetTicks()-since>LOAD_MS)member_lost(&peers[i],GONE_LOADING);
                else late|=1u<<peers[i].role;
            }
            if(!late){go=1;broadcast(TN_GO,packet,4,NULL);}
            else host_waits(late);
        }
        if(SDL_GetTicks()-since>120000) {
            for(i=0;i<TN_PLAYERS-1 && !(late&(1u<<i));i++){}
            if(host)announce(goneText[GONE_LOADING],i,"The match has stopped.",1);
            else failed("The match did not start in time. The room is closed.");
        }
        if(!go && phase!=5)waiting(host?late:hostWait);
        publish();Gs_HoldFrame();SDL_Delay(2);
    }
    waited();toldWait=~0u;
    if(go){
        /* Loading can reuse cached resources on existing clients while a
           newcomer loads them for the first time. Start the simulation from
           the agreed RNG seed after both paths have completed. */
        extern void TagOnline_Seed(void);TagOnline_Seed();
        phase=4;say("Match started.");publish();
    }
}
static void send_input(int who,unsigned at,const unsigned char *pad) {
    unsigned char p[12+PAD];put32(p,who);put32(p+4,at);put32(p+8,roundId);memcpy(p+12,pad,PAD);
    if(host)broadcast(TN_INPUT,p,sizeof(p),NULL);else send_packet(&peers[0],TN_INPUT,p,sizeof(p));
}
/* The slowest active input producer bounds prediction. Empty player slots
   and spectators never hold the battle in the input barrier. */
static unsigned confirmed(void) {
    unsigned limit=~0u,mask=input_mask();int p;
    for(p=0;p<TN_PLAYERS;p++)if((mask&(1u<<p)) && have[p]<limit)limit=have[p];
    return limit==~0u?0:limit;
}
/* Keep a departed member's immutable input stream neutral until the agreed transition; the set of streams
   never changes inside a session. This also runs while the host itself waits: a member that is dropped
   during the wait would otherwise never be filled, and nobody would move again. */
static void fill_absent(void) {
    int p;
    if(!host || !config.party)return;
    for(p=1;p<TL_MEMBERS;p++)
        while((input_mask()&(1u<<p)) && have[p]<=frame+inputDelay && (!produces(p,have[p]) || (disconnectedMask&(1u<<p)))){unsigned at=have[p];input_take(p,at,idle);send_input(p,at,idle);}
}
/* This copy needs every input below `need` and does not have them. In a lobby the host hands the member it
   waits for to the CPU after silent_ms() and everybody goes on; a guest gives up only on the host itself. */
static void stalled(Uint64 since,unsigned need) {
    Uint64 now=SDL_GetTicks();unsigned low=confirmed(),mask=input_mask(),late=0;int p,i;
    if(low>=need || phase==5)return;
    for(p=0;p<TN_PLAYERS;p++)if((mask&(1u<<p)) && have[p]==low)late|=1u<<p;
    if(host && config.party) {
        if(now-since>silent_ms())for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].role<TN_PLAYERS && (late&(1u<<peers[i].role)))member_lost(&peers[i],GONE_SILENT);
        if(now-since>4*SILENT_MS)failed("Inputs stopped arriving. The match has stopped.");
    } else if(host) {
        for(p=0;p<TN_PLAYERS-1 && !(late&(1u<<p));p++){}
        if(now-since>10000)announce("Player %d stopped sending inputs.",p,"The match has stopped.",1);
    } else if(now-since>HOST_SILENT_MS && peers[0].fd!=TN_BAD && now-peers[0].last>HOST_SILENT_MS)failed(hostGoneText[GONE_SILENT]);
    if(phase!=5)waiting(late);
}
/* The host coordinates practice without loading Battle_Main, stage assets,
   voices or fighter state. Only guests own a practice simulation. */
static void coordinator(void) {
    Uint64 now=SDL_GetTicks();int i,complete=1,guests=0;unsigned target,limit;
    if(!hostMenu || !config.practice || phase<3 || phase>4)return;
    for(i=0;i<PEERS;i++)if(peers[i].hello){guests++;if(!peers[i].loaded)complete=0;}
    if(phase==3) {
        if(!complete) {
            /* N5: practice starts without a guest that cannot load it. Meanwhile the others are told who. */
            unsigned late=0;
            for(i=0;i<PEERS;i++)if(peers[i].hello && !peers[i].loaded) {
                if(now-coordinatorLoadStart>LOAD_MS)member_lost(&peers[i],GONE_LOADING);
                else if(peers[i].role<TN_PLAYERS)late|=1u<<peers[i].role;
            }
            host_waits(late);
            return;
        }
        toldWait=~0u;
        {unsigned char b[4];put32(b,roundId);broadcast(TN_GO,b,4,NULL);}
        go=1;phase=4;coordinatorClock=SDL_GetTicksNS();say("Practice is ready. Choose a mode from the native menu.");
    }
    /* No guests means no practice world needs time. Resuming still uses the
       same archive and generation-tagged membership events. */
    if(!guests){coordinatorClock=SDL_GetTicksNS();if(practiceEnd)frame=practiceEnd;}
    target=TagPracticeClock_Target(&coordinatorClock,SDL_GetTicksNS(),frame);
    /* Keep supplying inputs through the native exit fade and pending jobs.
       Guests acknowledge FINISHED only after that transition has completed. */
    for(i=0;i<TN_PLAYERS;i++) {
        unsigned end=target+inputDelay+1;
        while(have[i]<end && (!i || !produces(i,have[i]) || (disconnectedMask&(1u<<i)))) {
            unsigned at=have[i];input_take(i,at,idle);send_input(i,at,idle);
        }
    }
    limit=confirmed();if(target>limit)target=limit;
    if(target>frame){TagPracticeClock_Advance(&coordinatorClock,target-frame);frame=target;}
    record_history(frame);
    /* A paced host can cross 600 between two updates. Trigger the opt-in
       editor fixture once at that boundary, before advancing its log marker. */
    if(frame>=600 && coordinatorLogged<600 && (TagNet_TestCase()==10 || TagNet_TestCase()==12))practice_event(1,1,1);
    if(frame/600>coordinatorLogged/600){coordinatorLogged=frame;fprintf(stderr,"tagnet: frame %u, confirmed %u, players %d, host menu only\n",frame/600*600,confirmed(),popcount(player_mask()));}
    if(!practiceEnd && frame>=600 && test_practice_round() && getenv("BT3_TAG_PARTY_FLOW"))end_practice(test_flow());
    if(frame>=600 && getenv("BT3_TAG_TEST_KICK") && partyRoom.members[1].present)TagNet_Kick(1);
    if(practiceEnd && frame>=practiceEnd) {
        complete=1;for(i=0;i<PEERS;i++)if(peers[i].hello && peers[i].loaded && !peers[i].finished)complete=0;
        if(complete){unsigned char b[4];put32(b,roundId);broadcast(TN_ROOM,b,4,NULL);returned=1;finish_room();}
    }
}
static int inputs_match(unsigned at) {
    int p;unsigned mask=input_mask();
    if(usedStamp[at%RING]!=at)return 0;
    for(p=0;p<TN_PLAYERS;p++)if((mask&(1u<<p)) && p!=role &&
        memcmp(used[p][at%RING],inputs[p][at%RING],PAD))return 0;
    return 1;
}
/* Opt-in fixtures of the smoothness runs (real time only): BT3_TAG_TEST_SLOW_MS=<ms>, every blank of this copy
   takes that long more; BT3_TAG_TEST_HITCH=<blank>:<ms>, this copy stands still once for that long. */
static void test_slow(void) {
    static int ms=-1,hitchAt,hitchMs;static unsigned done=~0u;
    if(ms<0){const char *s=getenv("BT3_TAG_TEST_SLOW_MS"),*h=getenv("BT3_TAG_TEST_HITCH");ms=s?atoi(s):0;if(h)sscanf(h,"%d:%d",&hitchAt,&hitchMs);}
    if(done==frame)return;
    done=frame;
    if(ms>0)SDL_Delay((Uint32)ms);
    if(hitchMs>0 && frame==(unsigned)hitchAt)SDL_Delay((Uint32)hitchMs);
}
/* Opt-in fixture of the mismatch report: BT3_TAG_TEST_DIFFER=<blank>[:<fighter>], this copy alone takes health
   from one fighter whenever it simulates that blank, so its digests differ from then on. */
static void test_differ(void) {
    static int at=-1,fighter;extern void TagOnline_TestDiffer(int);
    if(at<0){const char *s=getenv("BT3_TAG_TEST_DIFFER");at=0;if(s)sscanf(s,"%d:%d",&at,&fighter);}
    if(at>0 && frame==(unsigned)at)TagOnline_TestDiffer(fighter);
}
/* This copy's row, once per blank it plays for the first time, taken where its inputs are sent; then how far
   it is ahead of the slowest copy whose own row is fresh, and the stretch. BT3_TAG_NET_BALANCE=0 measures and
   sends as always but never stretches. */
static void balance_tick(void) {
    static int on=-1;Uint64 now=SDL_GetTicks();int j,lead=0;
    if(on<0){const char *s=getenv("BT3_TAG_NET_BALANCE");on=!(s && *s=='0');}
    if(balancedAt==frame)return; /* (a blank that is the present again after a rollback was counted already) */
    balancedAt=frame;lap.blanks++;lap.ahead+=(int)frame-(int)confirmed();
    for(j=0;j<TN_PLAYERS;j++) {
        int a=AHEAD_NONE;
        if(j!=role && produces(j,frame) && !(disconnectedMask&(1u<<j))){a=(int)frame-(int)have[j];a=a<-64?-64:a>63?63:a;}
        aheadRow[j]=(signed char)a;
    }
    memcpy(aheadTable[role],aheadRow,sizeof(aheadRow));aheadAt[role]=now;
    if(!host && frame%AHEAD_EVERY==0){unsigned char b[4+TN_PLAYERS];put32(b,roundId);memcpy(b+4,aheadRow,TN_PLAYERS);send_packet(&peers[0],TN_AHEAD,b,sizeof(b));}
    for(j=0;j<TN_PLAYERS;j++)if(aheadRow[j]!=AHEAD_NONE && aheadTable[j][role]!=AHEAD_NONE && aheadAt[j] && now-aheadAt[j]<AHEAD_FRESH_MS) {
        int d=aheadRow[j]-aheadTable[j][role];if(d>lead)lead=d;
    }
    balance+=(lead*16-balance)/16;
    if(on && balance>BALANCE_DEAD && gPortPaceShiftNs<50000000u) {
        unsigned ns=(unsigned)(balance-BALANCE_DEAD)*BALANCE_NS;if(ns>BALANCE_MAX_NS)ns=BALANCE_MAX_NS;
        gPortPaceShiftNs+=ns;lap.slowedUs+=ns/1000;
    }
}
static void check_digests(unsigned limit) {
    unsigned t;int i;
    for(t=limit>120?limit-120:0;t<limit;t++)if(digestStamp[t%RING]==t)
        for(i=0;i<PEERS;i++)if(peers[i].hello && (!host || peers[i].role<TN_PLAYERS) &&
            peers[i].hashStamp[t%RING]==t && peers[i].hash[t%RING]!=digest[t%RING]){desync(t,&peers[i]);return;}
}
void TagNet_Tick(unsigned blank) {
    /* Native room pages render game frames too. They must never advance the
       previous match's input stream while the next roster is being loaded. */
    if(nativeMenu)return;
    unsigned t,limit,window;int p;Uint64 since;
    if(phase==5){gPortResim=0;return;}
    if(!TagNet_Active())return;
    if(!loaded || !go){commands();pump();publish();Gs_HoldFrame();return;}
    if(!begun){begun=1;baseBlank=blank;checked=0;lap.since=SDL_GetTicks();}
    frame=blank-baseBlank;
    if(TagNet_TestCase()==103 && getenv("BT3_CHECKPOINT_TRACE_FRAME") && TagNet_DualSeat()){
        uint64_t source=frame;
        int observing=checkpoint_observer_apply();
        if(observing && replayLoaded && frame>replayBase)
            source=replayTail.boundary+(frame-replayBase);
        int traceJoin=getenv("BT3_FFA_TRACE_JOIN") && source>14400 && TagNet_PersistentFfa();
        int traceDue=traceJoin && observing && replayLoaded && source==replayTail.boundary+28;
        if(traceJoin && host)for(int i=0;i<PEERS;i++){
            Peer *p=&peers[i];
            if(p->bootstrap && p->checkpointTxBound && p->checkpointTxInfo.boundary>14400 &&
               source>=p->checkpointTxInfo.boundary+28 && source<=p->checkpointTxInfo.boundary+32)
                traceDue=1;
        }
        if(traceDue || ((host || (observing && replayLoaded)) && source==strtoul(getenv("BT3_CHECKPOINT_TRACE_FRAME"),NULL,10))){
            const char *base=getenv("BT3_CHECKPOINT_CONTINUATION_OUT");char file[1024];
            if(base && snprintf(file,sizeof(file),"%s.draw",base)<(int)sizeof(file))ND_CheckpointDump(file);
        }
        if(observing && replayLoaded)ND_Begin((unsigned)source,0,0,0,0,0);
    }
    if(checkpoint_observer_apply()) {
        /* The prepared receiver owns only its local warmup and confirmed replay clock. */
        commands();pump();
        /* The isolated observer has not committed native state yet. Only
           ask for a replacement on explicit expiry, never on corrupt data. */
        if(ffaCold && !replayLoaded && ffaPriorAt && frame>=700 && !checkpointWarmDelay &&
           getenv("BT3_CHECKPOINT_WARM_DELAY_TEST") && !peers[0].feedPending && !peers[0].feedDone){
            Uint64 since=SDL_GetTicks();checkpointWarmDelay=1;
            while(phase==4 && SDL_GetTicks()-since<11000){commands();pump();Gs_HoldFrame();SDL_Delay(2);}
            checkpointWarmDelay=2;peers[0].feedDeadline=SDL_GetTicks()+10000;
        }
        if(ffaCold && frame && !replayLoaded && !replayError && !checkpointProofStatus &&
           peers[0].feedDone==-2 && peers[0].checkpointDone==1){
            uint64_t old=peers[0].checkpointRx.info.boundary;
            if(!checkpoint_observer_preflight(&peers[0]) || peers[0].checkpointRx.info.boundary<=old ||
               (ffa_models_changed(old,peers[0].checkpointRx.info.boundary) && frame>900)){
                checkpoint_observer_abort();return;
            }
            fprintf(stderr,"checkpoint warm recovery: PASS old=%llu new=%llu local=%u\n",
              (unsigned long long)old,(unsigned long long)peers[0].checkpointRx.info.boundary,frame);
        }
        /* The previous completed simulation frame may have emitted a full
           state/effect sample. Verify it before the fixed audit endpoint
           once the receiver is close enough for a round trip. */
        if(replayLoaded && !replayError && !checkpointProofStatus && (adaptive_seat_test() || fast_receiver_test()) &&
           checkpoint_observer_follow() &&
           peers[0].feedDone>=0 && peers[0].checkpointDone==1 && frame>replayBase &&
           checkpointProofLocalFrame==frame-1 && checkpointProofLocalEpoch==roundId &&
           replayFeed.ready && replayFeedReads && replayMax==frame-1-replayBase &&
           checkpointObserverHeadAt && SDL_GetTicks()-checkpointObserverHeadAt<=1000){
            uint64_t at=replayTail.boundary+replayMax,head=peers[0].feedHead;
            if(at<replayFeed.history.next && head>at && head-at<=LJ_MAX_LEAD/2){
                fprintf(stderr,"adaptive seat: proof at=%llu head=%llu\n",(unsigned long long)at,(unsigned long long)head);
                if(!checkpoint_proof_wait(at,frame-1) || peers[0].feedHead<=at ||
                   peers[0].feedHead-at>LJ_MAX_LEAD || SDL_GetTicks()-checkpointObserverHeadAt>1000){
                    checkpoint_observer_abort();return;
                }
            }
        }
        if(TagNet_PersistentFfa() && getenv("BT3_FFA_LEAVE_FILE")){
            unsigned char local[PAD];
            extern int Port_FfaMenuPad(unsigned char *);
            if(practiceMenu ? Port_FfaMenuPad(local) : Port_PadRead(0,local)){
                unsigned buttons=(~(local[0]|local[1]<<8))&65535;
                if(local[5]<64)buttons|=16;
                if(local[5]>192)buttons|=64;
                unsigned edge=buttons&~practiceButtons;
                practiceButtons=buttons;
                if(!(buttons&0x4000))ffaConfirmHeld=0;
                else if(practiceMenu)ffaConfirmHeld=1;
                if(edge&8){practiceMenu=!practiceMenu;practiceChoice=0;
                    if(practiceMenu){
                        read_admin(getenv("BT3_FFA_ADMIN_FILE"));
                        menuTeam=relaySlot<10?ffaBoard.team[relaySlot]:1;
                        menuBotTeam=menuBots?ffaBoard.team[menuRoster[2*menuBot]]:1;
                        menuLimit=ffaBoard.limit;
                    }}
                else if(practiceMenu){
                    const char *admin=getenv("BT3_FFA_ADMIN_FILE");
                    int teams=ffaBoard.teams;
                    int choices=admin?(teams?12:10):(teams && !viewing_ffa()?3:2);
                    int personal=teams && !viewing_ffa() && practiceChoice==(admin?11:2);
                    if(personal && (edge&0xa0))menuTeam=1+(menuTeam+(edge&32?0:teams-2))%teams;
                    if(admin && practiceChoice==9 && (edge&0xca0)){
                        int delta=(edge&0xc00)?5:1;
                        menuLimit=(menuLimit+1000+((edge&0x820)?delta:-delta))%1000;
                    }
                    if(admin && teams && practiceChoice==10 && menuBots && (edge&0xc00))
                        menuBotTeam=1+(menuBotTeam+(edge&0x800?0:teams-2))%teams;
                    if(admin && practiceChoice==7 && menuBots && (edge&0xc00))
                        menuLevels[menuBot]=(menuLevels[menuBot]+(edge&0x800?1:5))%6;
                    if(admin && (edge&0xa0)){
                        int dir=edge&32?1:-1;
                        if(practiceChoice==2){
                            for(int n=0;n<251;n++){
                                menuFighter=(menuFighter+1+dir+251)%251-1;
                                if(menuFighter<0 || PortGame_IsOnlineCharacter(menuFighter))break;
                            }
                        }
                        if((practiceChoice==3 || practiceChoice==7) && menuBots)menuBot=(menuBot+dir+menuBots)%menuBots;
                        if(practiceChoice==10 && menuBots){
                            menuBot=(menuBot+dir+menuBots)%menuBots;
                            menuBotTeam=ffaBoard.team[menuRoster[2*menuBot]];
                        }
                        if(practiceChoice==6 && menuMaps)menuMap=(menuMap+dir+menuMaps)%menuMaps;
                    }
                    if(edge&0x50)practiceChoice=(practiceChoice+((edge&16)?choices-1:1))%choices;
                    if(edge&0x1000)practiceMenu=0;
                    if(edge&0x4000){
                        if(personal && relayStart && menuTeam>0 && menuTeam<=teams){
                            unsigned char req[12];put32(req,roundId);put32(req+4,relayTicket);put32(req+8,menuTeam);
                            send_packet(peers,TN_FFA_TEAM,req,sizeof req);
                            practiceMenu=0;
                        }
                        else if(admin && (practiceChoice==7 || practiceChoice==10) && !menuBots){}
                        else if(admin && practiceChoice>=2){
                            FILE *f=fopen(admin,"wb");
                            if(f){
                                int value=TagNet_AdminPick(practiceChoice);
                                if(practiceChoice==6)pending_map(value);
                                if(practiceChoice==8){fputc(8,f);fputc(0,f);}
                                else if(practiceChoice==9){fputc(9,f);fputc(menuLimit&255,f);fputc(menuLimit>>8,f);}
                                else if(practiceChoice==10){fputc(10,f);fputc(value,f);fputc(TagNet_AdminPick(8),f);fputc(menuBotTeam,f);}
                                else if(value>=0){
                                    fputc(practiceChoice,f);fputc(value,f);
                                    if(practiceChoice==7){fputc(TagNet_AdminPick(8),f);fputc(TagNet_AdminPick(9),f);}
                                }
                                else if(practiceChoice!=6 && practiceChoice!=7)fputc('0'+practiceChoice,f);
                                fclose(f);
                            }
                            practiceMenu=0;
                        }else if(practiceChoice==1){
                            FILE *quit=fopen(getenv("BT3_FFA_LEAVE_FILE"),"wb");
                            if(quit)fclose(quit);
                        }else practiceMenu=0;
                    }
                }
            }
        }
        seat_send();
        if(replayFinishFrame!=~0u){Uint64 start=SDL_GetTicks();while(phase==4 && SDL_GetTicks()-start<30000){commands();pump();Gs_HoldFrame();SDL_Delay(2);}return;}
        if(replayError || peers[0].feedDone<0 || peers[0].checkpointDone<0){
            if(checkpoint_observer_follow())checkpoint_observer_abort();else failed("Checkpoint observer input replay rejected.");return;
        }
        /* Full package fallback can push the scripted seat past the usual
           diagnostic endpoint. Observe the departure and continued play too. */
        if(checkpoint_observer_follow() && replayLoaded && !checkpointFollowReported &&
           (!ffaCold || (ffaSwapFrame && replayFeed.readMax>=(uint64_t)ffaSwapFrame+552)) &&
           replayFeed.readMax>=replayTail.boundary+(Port_CheckpointContinuationEnd()>900?2u*(Port_CheckpointContinuationEnd()-Port_CheckpointSourceTick())+600u:2340u) &&
           peers[0].feedHead>replayFeed.readMax && peers[0].feedHead-replayFeed.readMax-1<=LJ_MAX_LEAD && SDL_GetTicks()-checkpointObserverHeadAt<1000 && (!getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST") || TcRefresh_CaughtUp(&(TcRefreshPressure){replayTail.boundary,replayFeed.readMax,replayFeed.history.first,replayFeed.history.next,peers[0].feedOldest,peers[0].feedHead,SDL_GetTicks()-checkpointObserverHeadAt}))){
            if(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")){
             if(replayFeed.history.first<=replayTail.boundary+1){failed("Spectator continuation did not roll its input cache.");return;}
             fprintf(stderr,"checkpoint recovery follow: LIVE ordinal=%u read=%llu head=%llu age_ms=%llu; continued native replay is current, independent diagnostics do not hold the world\n",checkpointMidUsed,(unsigned long long)replayFeed.readMax,(unsigned long long)peers[0].feedHead,(unsigned long long)(SDL_GetTicks()-checkpointObserverHeadAt));
             fprintf(stderr,"checkpoint recovery cache: ROLLED ordinal=%u first=%llu boundary=%llu rows=%llu; verified after continued replay, not required at a nearby comparison boundary\n",checkpointMidUsed,(unsigned long long)replayFeed.history.first,(unsigned long long)replayTail.boundary,(unsigned long long)(replayFeed.history.next-replayFeed.history.first));
            }
            checkpointFollowReported=1;fprintf(stderr,"checkpoint observer: FOLLOW PROGRESS consumed_delta=%llu accepted=%llu cache_rows=%llu head=%llu; simulation continued after verified endpoint\n",(unsigned long long)(replayFeed.readMax-replayTail.boundary),(unsigned long long)replayFeed.accepted,(unsigned long long)(replayFeed.history.next-replayFeed.history.first),(unsigned long long)peers[0].feedHead);
        }
        checkpoint_presentation();publish();return;
    }
    if(resim && frame>=live) {
        resim=0;
        if(lap.rollAt){unsigned us=(unsigned)((SDL_GetTicksNS()-lap.rollAt)/1000);lap.resimUs+=us;if(us>lap.resimWorst)lap.resimWorst=us;lap.rollAt=0;}
    }
    if(!resim) {
        const char *probe=getenv("BT3_CHECKPOINT_FIGHTER_TEST");
        if(probe && frame==(unsigned)strtoul(probe,NULL,10)) {
            extern void TagOnline_CheckpointCoreProbe(void);
            TagOnline_CheckpointCoreProbe();
        }
    }
    test_differ();
    recordOn=frame%REC_EVERY==0;
    if(recordOn){memset(&recording,0,sizeof(recording));recording.at=frame;recording.set=1;}
    ND_Begin(frame,resim,input_mask(),confirmed(),checked,status.rollbacks);
    ND_Phase(NP_NET_TICK);ND_View(-1);
    digest[frame%RING]=Port_NetDigest();digestStamp[frame%RING]=frame;
    ND_End(digest[frame%RING]);
    if(!resim && getenv("BT3_CHECKPOINT_AUDIT")) {
        extern void Port_CheckpointAudit(unsigned,unsigned long long);
        Port_CheckpointAudit(frame,(unsigned long long)digest[frame%RING]);
    }
    if(recordOn){records[(frame/REC_EVERY)%REC_KEEP]=recording;recordOn=0;}
    if(!resim) {
        unsigned char pad[PAD];test_slow();practice_ui_input();commands();pump();
        if(host && TagNet_IsPractice() && getenv("BT3_TAG_PARTY_FLOW") && frame==600 && test_practice_round())end_practice(test_flow());
        if(host && TagNet_IsPractice() && (TagNet_TestCase()==10 || TagNet_TestCase()==12) && frame==600)practice_event(1,1,1);
        if(host && TagNet_IsPractice() && getenv("BT3_TAG_TEST_KICK") && frame==600)TagNet_Kick(1);
        fill_absent();
        if(host && independent_seat()){
            if(TagNet_PersistentFfa())server_rules_update();
            int last=preview_ten()?9:1+(int)relay_count();
            for(int slot=2;slot<=last;slot++)while(have[slot]<=frame+inputDelay){
                unsigned at=have[slot];
                memcpy(pad,idle,PAD);pad[6]=(unsigned char)((slot+1)*10);
                int humanLane=slot<2+(int)relay_count();
                if(humanLane)seat_apply(slot,at,pad);
                if((!humanLane || !streams[slot-2].owner) && checkpointDirectTick &&
                   at>checkpointDirectContext.boundary && TagNet_TestCombatPads())
                    preview_bot(slot,at,pad,(at-checkpointDirectContext.boundary)/2);
                if(humanLane && streams[slot-2].owner && at<respawnAt[slot])
                    fallen_pad(slot,at,pad);
                if(TagNet_PersistentFfa())pad[7]=rules.team[slot] |
                    (slot==2?rules.winner<<3:slot==3?rules.teams<<3:0);
                input_take(slot,at,pad);send_input(slot,at,pad);
                if(have[slot]<=at){failed("Reserved input failed to advance.");return;}
            }
        }
        if(role<TN_PLAYERS && local_produces(frame+inputDelay) && frame+inputDelay>=have[role]) {
            memcpy(pad,idle,PAD);Port_PadRead(0,pad);
            if(config.party && !config.practice && !(player_mask()&(1u<<role)))memcpy(pad,idle,PAD);
            if(TagNet_IsPractice()) {
                if(host || practiceMenu)memcpy(pad,idle,PAD);
                /* Start belongs to the local practice overlay, never the
                   shared battle pause state or another guest's controller. */
                pad[0]|=8;
            }
            if(getenv("BT3_TAG_TEST_INPUT")) {
                /* A changing input stream for the local socket/rollback harness. (2: every player changes on
                   its own blanks, as players do, instead of all of them on the same ones.) */
                unsigned at=frame+(*getenv("BT3_TAG_TEST_INPUT")=='2'?(unsigned)role*7:0);
                pad[6]=(unsigned char)((role+1)*10+(at/17)%2);
                if(!TagNet_TestCase()) {
                    if((at/45)%2)pad[4]=(unsigned char)(role?200:55);
                    if(at%90<10)pad[1]&=~128;
                }
            }
            /* Opt-in local reproduction: these are ordinary pad bytes sent
               through the existing input stream, never out-of-band game state. */
            if(getenv("BT3_TAG_TEST_TARGET_INPUT") && role==atoi(getenv("BT3_TAG_TEST_TARGET_INPUT"))) {
                unsigned at=frame%360;
                if(at<64 || (at>=110 && at<118))pad[0]&=~2; /* hold L3, then tap to relock */
                if(at>=200 && at<208){pad[2]=0x80;pad[3]=0;} /* right stick up */
                if(at>=270 && at<278){pad[2]=0x80;pad[3]=0xff;}
            }
            if(TagNet_TestCase()==8 && role==popcount(player_mask())-1) {
                /* Actual remote pad inputs exercise open/cancel, then the
                   pause menu's Return to room confirmation. */
                static const unsigned at[]={2000,2060,2120,2180,2220,2260,2300,2340};
                static const unsigned key[]={8,0x1000,8,0x40,0x40,0x4000,0x10,0x4000};
                unsigned k;for(k=0;k<sizeof(at)/sizeof(*at);k++)if(frame>=at[k] && frame<at[k]+4) {
                    pad[0]&=~key[k];pad[1]&=~(key[k]>>8);
                }
            }
            if(TagNet_TestCase()==10 && role==1 && frame>=850 && frame<1700 && frame%150<4)pad[1]&=~0x40;
            if(TagNet_TestCase()==10 && role==1 && frame>=800 && frame<804)pad[0]&=~0x20;
            if(TagNet_TestCase()==12 && role==1 && frame>=800 && frame<804)pad[1]&=~0x10;
            /* Test-only source commands travel through the ordinary input
               packets, are confirmed, recorded, then replayed by the receiver. */
            if(getenv("BT3_CHECKPOINT_TAIL_TEST_INPUT") && checkpointPending && role==0 && frame+inputDelay>checkpointTail.boundary){
                unsigned delta=(unsigned)(frame+inputDelay-checkpointTail.boundary);
                if(delta>=32 && delta<48)pad[0]&=~2; /* L3: lock-on toggle */
                if(delta>=80 && delta<88){pad[2]=128;pad[3]=0;} /* right-stick target command */
            }
            /* Direct spectator probe: only the producers generate controls.
               Timing is relative to battle start, independent of loading time. */
            if(checkpoint_direct_enabled() && checkpointDirectContext.epoch==roundId &&
               checkpointDirectTick && TagNet_TestCombatPads() &&
               frame+inputDelay>checkpointDirectContext.boundary) {
                unsigned elapsed=(frame+inputDelay-checkpointDirectContext.boundary)/2;
                /* The long custom reconnect probe samples every 30 ticks.
                   Vary the scripted volley phase to cover short flights. */
                unsigned step=(elapsed+role*90)%180;
                if(ffaCold && elapsed>=2400 && Port_CheckpointContinuationEnd()>2400)
                    step=(elapsed-2400+60+role*90)%173;
                /* Fourth-arrival test: align short flights with the 30-tick
                   audit interval, leaving earlier reconnect scripts intact. */
                if(ffaCold && elapsed>=3750 && Port_CheckpointContinuationEnd()==4800)
                    step=(elapsed-3750+23+role*90)%180;
                if(step>=8 && step<32)pad[4]=role?224:32;
                if(step>=40 && step<46)pad[1]&=~0x10; /* Triangle */
                if(step>=100 && step<106)pad[1]&=~0x80; /* Square */
                if(role<2)preview_bot(role,frame+inputDelay,pad,elapsed);
            }
            if(host && role==0 && seat_test() && !independent_seat())seat_apply(0,frame+inputDelay,pad);
            if(host && role==0 && TagNet_PersistentFfa())pad[7]=rules.team[0]|(rules.team[1]<<3);
            input_take(role,frame+inputDelay,pad);
        }
        if(role<TN_PLAYERS && local_produces(frame+inputDelay)) {
            unsigned lag=getenv("BT3_TAG_TEST_LAG")?6:0;
            if(config.party && config.practice && nextSend<inputStart[role])nextSend=inputStart[role];
            while(nextSend<have[role] && frame+inputDelay>=nextSend+lag) {
                send_input(role,nextSend,inputs[role][nextSend%RING]);nextSend++;
            }
        }
        since=SDL_GetTicks();window=(!predicts() || (lateJoining && !local_produces(frame)))?0:(unsigned)reach;
        if(window)balance_tick();
        if(phase!=5 && frame>=confirmed()+window) {
            Uint64 from=SDL_GetTicksNS();
            while(phase!=5 && frame>=confirmed()+window) {
                pump();commands();fill_absent();stalled(since,frame+1-window);
                Gs_HoldFrame();SDL_Delay(1);
            }
            if(window){lap.waits++;lap.waitNs+=SDL_GetTicksNS()-from;}
        }
        waited();
        if(phase==5)return;
        limit=confirmed();if(limit>frame)limit=frame;
        record_history(limit);
        if(lateJoining && frame>=replayReported+64) {
            unsigned char b[8];put32(b,roundId);put32(b+4,frame);send_packet(&peers[0],TN_REPLAY_PROGRESS,b,8);replayReported=frame;
        }
        if(predicts()) {
            for(t=checked;t<limit && inputs_match(t);t++){}
            checked=t;
            if(t<limit) {
                live=frame;resim=1;gPortResim=1;SDL_LockSpinlock(&uiLock);status.rollbacks++;SDL_UnlockSpinlock(&uiLock);
                lap.rolls++;lap.depth+=frame-t;if(frame-t>lap.deepest)lap.deepest=frame-t;lap.rollAt=SDL_GetTicksNS();
                checkpoint_fresh_rollback(t);Port_RollBack((int)(frame-t));
            }
        } else checked=limit;
        for(t=sentDigest;t<checked;t++)if(t%30==0 && digestStamp[t%RING]==t && (host || role<TN_PLAYERS)) {
            unsigned char b[16];uint64_t h=digest[t%RING];
            put32(b,t);put32(b+4,(unsigned)(h>>32));put32(b+8,(unsigned)h);put32(b+12,roundId);
            if(host)broadcast(TN_DIGEST,b,16,NULL);else send_packet(&peers[0],TN_DIGEST,b,16);
        }
        if((host || role==1) && TagNet_PersistentFfa())for(t=sentDigest;t<checked;t++)ffa_score(t);
        check_digests(checked);sentDigest=checked;
        checkpoint_confirmed_tail();
        if(frame%600==0) {
            /* The old fields first (the runners read them); then the blanks since the last line: real time,
               rollbacks with their mean and greatest depth and what running them again cost, waits at the
               window, the mean lead over the slowest input, and how much the clock balance stretched. */
            Uint64 now=SDL_GetTicks();unsigned r=lap.rolls?lap.rolls:1,b=lap.blanks?lap.blanks:1;int lead=lap.ahead*100/(int)b;
            fprintf(stderr,"tagnet: frame %u, confirmed %u, players %d, rewinds %u, speed %d%%, in %u ms: rollbacks %u, depth %u.%02u max %u, resim %u.%02u ms max %u.%02u ms, "
                "waits %u, waited %u ms, ahead %s%d.%02d, slowed %u ms, delay %d, window %d\n",frame,confirmed(),popcount(player_mask()),status.rollbacks,TagNet_SpeedMilli()/10,
                (unsigned)(now-lap.since),lap.rolls,lap.depth/r,lap.depth*100/r%100,lap.deepest,lap.resimUs/r/1000,lap.resimUs/r/10%100,lap.resimWorst/1000,lap.resimWorst/10%100,
                lap.waits,(unsigned)(lap.waitNs/1000000),lead<0?"-":"",abs(lead)/100,abs(lead)%100,lap.slowedUs/1000,inputDelay,reach);
            memset(&lap,0,sizeof(lap));lap.since=now;
        }
        pump();publish();
    }
    if(predicts()) {
        if(Port_RollSave()!=0)frame=blank-baseBlank;
        for(p=0;p<TN_PLAYERS;p++)if((input_mask()&(1u<<p)) && p!=role) {
            t=frame<have[p]?frame:have[p]-1;
            memcpy(used[p][frame%RING],inputs[p][t%RING],PAD);
        }
        usedStamp[frame%RING]=frame;
    }
    if((host || role==1) && TagNet_PersistentFfa())ffaKo[frame%RING].mask=0;
    gPortResim=TagNet_Resim();
}
/* Do not free battle resources until every producer confirms the result. */
void TagNet_Finished(void) {
    Uint64 since=SDL_GetTicks();unsigned t;int i;
    unsigned char packet[4];put32(packet,roundId);
    if(!TagNet_Active())return;
    if(role<TN_PLAYERS && local_produces(frame))while(nextSend<have[role]){send_input(role,nextSend,inputs[role][nextSend%RING]);nextSend++;}
    while(phase!=5 && confirmed()<frame) {
        commands();pump();fill_absent();stalled(since,frame);Gs_HoldFrame();SDL_Delay(1);
    }
    waited();
    if(phase==5)return;
    record_history(confirmed());
    if(predicts())for(t=checked;t<frame;t++)if(!inputs_match(t)) {
        live=frame;resim=1;gPortResim=1;checkpoint_fresh_rollback(t);Port_RollBack((int)(frame-t+1));
    }
    if(!host)send_packet(&peers[0],TN_FINISHED,packet,4);
    since=SDL_GetTicks();
    while(phase!=5 && !returned) {
        commands();pump();
        if(host) {
            int complete=1;unsigned late=0;
            for(i=0;i<PEERS;i++)if(peers[i].hello && !peers[i].bootstrap && (!config.party || peers[i].loaded) && !peers[i].finished) {
                if(peers[i].role==TN_OBSERVER && SDL_GetTicks()-since>10000)close_peer(&peers[i]);
                /* The lobby returns without a member whose copy never reaches the result. */
                else if(config.party && SDL_GetTicks()-since>RESULT_MS)member_lost(&peers[i],GONE_SILENT);
                else {complete=0;if(peers[i].role<TN_PLAYERS)late|=1u<<peers[i].role;}
            }
            if(complete){returned=1;broadcast(TN_ROOM,packet,4,NULL);}
            else {host_waits(late);waiting(late);}
        } else if(!returned)waiting(hostWait);
        if(SDL_GetTicks()-since>120000) {
            if(host)failed("A player did not return from the match. The room is closed.");
            else failed("The host did not close the match. The room is closed.");
        }
        Gs_HoldFrame();SDL_Delay(2);
    }
    waited();toldWait=~0u;
    if(phase!=5 && battleTeams>=3) {
        /* Three to five teams: every copy says who won; the winner itself is part of the compared digest. */
        char en[64],local[128];
        if(battleTeam>=0){snprintf(en,sizeof(en),"Team %d won.",battleTeam+1);snprintf(local,sizeof(local),Port_TagText("Team %d won."),battleTeam+1);}
        else {snprintf(en,sizeof(en),"The match ended in a draw.");snprintf(local,sizeof(local),"%s",Port_TagText("The match ended in a draw."));}
        fprintf(stderr,"tagnet: %s\n",en);Port_UiNotice(local);
    }
    finish_room();
}
static void finish_room(void) {
    int i;
    /* A prepared observer has no result or next-round vote. End its bootstrap epoch. */
    if(host)for(i=0;i<PEERS;i++)if(peers[i].bootstrap)peer_lost(&peers[i],GONE_LEFT);
    if(phase!=5){phase=2;memset(ready,0,sizeof(ready));
        if(host && config.party) {
            TagNetConfig c=config;
            if(!c.practice && c.mode==TL_TOURNAMENT && tournament.active==1 && battleWinner>=0) {
                TlTournament_Advance(&tournament,battleWinner);tournament_match();
                say(tournament.active==2?"Tournament complete!":"Round complete. The next match is ready.");pump();publish();return;
            }
            int teams=2;
            if(c.practice && chosenMode>=0) {
                c.practice=0;c.mode=chosenMode;c.size[0]=c.size[1]=5;
                if(c.mode==TL_TEAM)teams=chosenTeams;
                c.preset=chosenPreset;memset(&tournament,0,sizeof(tournament));
                c.stage=2;c.music=24;c.time=c.mode==TL_TRAINING || c.mode==TL_GAUNTLET || c.mode==TL_TOURNAMENT?0:3;
                {const char *s=getenv("BT3_TAG_TEST_TIME");if(s && c.mode==TL_TEAM && atoi(s)>=0 && atoi(s)<=5)c.time=atoi(s);} /* (opt-in room regression) */
                for(i=0;i<10;i++){c.owner[i]=-1;c.chara[i]=0;c.costume[i]=0;memset(c.items[i],0,sizeof(c.items[i]));}
                c.owner[0]=0;partyRoom.phase=TL_READY_CHECK;
                if(c.mode==TL_GAUNTLET) {
                    extern void TagChallenge_Choose(int);
                    extern int TagChallenge_Capacity(void),TagChallenge_FirstCount(void),TagChallenge_FirstFighter(int,int);
                    TagChallenge_Choose(c.preset);c.size[1]=TagChallenge_Capacity();
                    for(i=0;i<c.size[1];i++){int k=c.size[0]+i,j=i%TagChallenge_FirstCount();c.chara[k]=TagChallenge_FirstFighter(j,0);c.costume[k]=TagChallenge_FirstFighter(j,1);}
                }
            } else {c.practice=1;partyRoom.phase=TL_WAITING;memset(&tournament,0,sizeof(tournament));}
            c.lobby=partyRoom;for(i=0;i<10;i++)c.lobby.draft.team[i]=i<c.size[0]?0:1;
            c.lobby.draft.teams=2;
            if(teams>=3) {
                /* Three to five teams: two fighters each, standing where the offline layout puts them. */
                int size[TAG_SQUAD_TEAMS]={0},rows[2],r,m;signed char slot[2][TAG_SQUAD_ROW];
                for(i=0;i<teams;i++)size[i]=2;
                if(TagSquad_Layout(teams,size,rows,slot)) {
                    c.size[0]=rows[0];c.size[1]=rows[1];c.lobby.draft.teams=teams;
                    for(r=0;r<2;r++)for(m=0;m<rows[r];m++)c.lobby.draft.team[(r?rows[0]:0)+m]=slot[r][m];
                }
            }
            if(!TagNet_TestCase())for(i=0;i<TN_OPTIONS;i++)c.options[i]=Port_TagOption(i);
            apply_edit(&c);
        }
        say(config.party?(config.practice?"Back in the lobby. Returning to practice.":"Choose teams. Press Start to take a place."):"Back in the room. Change fighters or ready up for another match.");pump();publish();}
}
void TagNet_Input(int player,unsigned char *data) {
    const unsigned char *p=idle;
    {int replay=checkpoint_tail_input(player,data);if(replay){if(replay<0)memcpy(data,idle,PAD);return;}}
    if(phase==4 && begun && player>=0 && player<TN_PLAYERS && (input_mask()&(1u<<player))) {
        if(predicts() && player!=role) { if(usedStamp[frame%RING]==frame)p=used[player][frame%RING]; }
        else if(inputStamp[player][frame%RING]==frame)p=inputs[player][frame%RING];
    }
    memcpy(data,p,PAD);
}

/* Camera state is local presentation, never sent as an input or saved by rollback. */
int TagNet_FreeCamera(float *p,float *r) {
    static float pos[4],rot[4];static int initialized;unsigned char pad[PAD];int on;
    if(manual_relay_slot()>=0)return 0;
    on=TagNet_Observer();SDL_LockSpinlock(&uiLock);on=on&&freeCam;SDL_UnlockSpinlock(&uiLock);
    if(TagNet_Observer() && getenv("BT3_TAG_NET_WATCH_TEST"))on=(frame/120)%2;
    if(!on){initialized=0;return 0;}
    if(!initialized){memcpy(pos,p,16);memcpy(rot,r,16);initialized=1;}
    memcpy(pad,idle,PAD);Port_PadRead(0,pad);
    if(getenv("BT3_TAG_NET_WATCH_TEST")){pad[4]=180;pad[2]=145;}
    {float x=(pad[4]-128)/128.0f,z=(pad[5]-128)/128.0f;extern float sinf(float),cosf(float);
     rot[1]+=(pad[2]-128)*0.0003f;rot[0]+=(pad[3]-128)*0.0003f;
     pos[0]+=(x*cosf(rot[1])+z*sinf(rot[1]))*2;pos[2]+=(z*cosf(rot[1])-x*sinf(rot[1]))*2;
     if(!(pad[1]&4))pos[1]-=2;if(!(pad[1]&8))pos[1]+=2;}
    memcpy(p,pos,16);memcpy(r,rot,16);return 1;
}

/* Accelerate local presentation only. Custom swaps retain their own
   resource verification, proof and input admission schedule. */
static int fast_receiver_test(void){
 if(!getenv("BT3_CHECKPOINT_FAST_PREPARE_TEST"))return 0;
 return adaptive_seat_test() || (ffaCold && ffaX.enabled && independent_seat() &&
        getenv("BT3_CHECKPOINT_LIVE_RECIPE") && !getenv("BT3_CHECKPOINT_WARM_DELAY_TEST"));
}
static int cold_ffa_seat(void){return ffaCold && ffaX.enabled && independent_seat();}
int TagNet_PrivateFfaPresentation(void){
 /* Stock replacements also start with empty sprite slots and no prior
    mouth animation. Keep those local differences out of the shared RNG. */
 return TagNet_DualSeat() || cold_ffa_seat();
}
int TagNet_FixedAuraFacing(void){
 return ffaCold && ffaX.enabled && independent_seat();
}
