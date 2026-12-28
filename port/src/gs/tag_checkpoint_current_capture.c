/* Opt-in CURRENT supported state; no old fixture extras or publication to peers. */
#include "../../include/tag_checkpoint_current_capture.h"
#include "../../include/tag_checkpoint_snapshot.h"
#include "../../include/tag_checkpoint_transfer.h"
#include "../../include/tag_checkpoint_emitter_bundle.h"
#include "../../include/tag_checkpoint_emitter_resources.h"
#include "../../include/tag_checkpoint_charge_graph.h"
#include "../port_addr.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
extern void TagNet_CheckpointFreshInvalidate(void);
extern int TagNet_CheckpointFreshCandidate(const char *,const char *,unsigned long long,unsigned);
static unsigned char *part[9],*discs;static size_t size[9],discBytes;static unsigned activeTick,map,count;static int bad;
static unsigned rd(const unsigned char *p){return p[0]|(unsigned)p[1]<<8|(unsigned)p[2]<<16|(unsigned)p[3]<<24;}
static void wr(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(i*8);}
int Port_CheckpointCurrentWanted(unsigned tick){const char *s=getenv("BT3_CHECKPOINT_FRESH_TICK");unsigned at=s?(unsigned)strtoul(s,NULL,10):300;const char *period=getenv("BT3_CHECKPOINT_FRESH_INTERVAL");unsigned interval=period?(unsigned)strtoul(period,NULL,10):0;return getenv("BT3_CHECKPOINT_FRESH_OUT") && getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") && !getenv("BT3_CHECKPOINT_DISC_BUILD_IN") && at>=31 && at<=900 && tick<=900 && (interval?(interval>=150 && interval<=900 && interval%30==0 && tick>=at && (tick-at)%interval==0):tick==at);}
void Port_CheckpointUnsupportedManager(unsigned actor,unsigned manager){fprintf(stderr,"checkpoint eligibility: REJECT actor=%u manager=%u live task not covered; previous generation retained\n",actor,manager);}
static int store(unsigned i,const unsigned char *p,size_t n){unsigned char *q;if(i>=9 || !p || !n || n>TC_WIRE_SNAPSHOT_MAX || !(q=malloc(n)))return 0;memcpy(q,p,n);free(part[i]);part[i]=q;size[i]=n;return 1;}
static int graphPayload(unsigned address,unsigned bytes,unsigned stage,unsigned actors,int inspect){TcChargeContext c;unsigned char *p;size_t n;unsigned long long build=TagNet_BuildIdentity();int ok;
 if(bytes!=sizeof(TcChargeGraph) || !actors || actors>15 || (!inspect && (!activeTick || bad || stage!=map || actors!=count)))return 0;
 c=(TcChargeContext){{build,build>>32},stage,actors,{30,0}};p=malloc(TC_CG_MAX);if(!p)return 0;
 ok=TcChargeGraph_Encode(Port_Ptr(address),&c,p,TC_CG_MAX,&n) && (inspect || store(7,p,n));free(p);return ok;
}
static int emitterPayload(unsigned keys,unsigned keyBytes,unsigned bundle,unsigned bundleBytes,unsigned stage,unsigned actors,int inspect){unsigned char *p;size_t n;TcEmitterBundleContext c;unsigned long long build=TagNet_BuildIdentity();int ok;
 if(!actors || actors>15 || (!inspect && (!activeTick || bad || stage!=map || actors!=count)) || keyBytes!=sizeof(TcEmitterResources) || bundleBytes!=sizeof(TcEmitterBundle))return 0;
 p=calloc(32+TC_EMITTER_RESOURCES_PACKET_MAX,1);if(!p)return 0;
 ok=TcEmitterResources_Encode(Port_Ptr(keys),p+32,TC_EMITTER_RESOURCES_PACKET_MAX,&n);
 if(ok){memcpy(p,"TCERTR01",8);wr(p+8,32+n);wr(p+12,((TcEmitterResources *)Port_Ptr(keys))->count);wr(p+16,build);wr(p+20,build>>32);wr(p+24,stage);wr(p+28,actors);ok=inspect || store(5,p,32+n);}free(p);if(!ok)return 0;
 c=(TcEmitterBundleContext){{build,build>>32},stage,actors,{30,0}};p=malloc(TC_EMITTER_BUNDLE_MAX);if(!p)return 0;
 ok=TcEmitterBundle_Encode(Port_Ptr(bundle),&c,p,TC_EMITTER_BUNDLE_MAX,&n) && (inspect || store(6,p,n));free(p);return ok;
}
int Port_CheckpointCurrentGraph(unsigned a,unsigned b,unsigned s,unsigned n){return graphPayload(a,b,s,n,0);}
int Port_CheckpointInspectGraph(unsigned a,unsigned b,unsigned s,unsigned n){return graphPayload(a,b,s,n,1);}
int Port_CheckpointCurrentEmitters(unsigned k,unsigned kb,unsigned b,unsigned bb,unsigned s,unsigned n){return emitterPayload(k,kb,b,bb,s,n,0);}
int Port_CheckpointInspectEmitters(unsigned k,unsigned kb,unsigned b,unsigned bb,unsigned s,unsigned n){return emitterPayload(k,kb,b,bb,s,n,1);}
static void finish(unsigned tick){TcCombinedPart raw[9];TcCombinedContext c={TagNet_BuildIdentity(),map,count,30};unsigned i,present=0;size_t capacity=280,n;unsigned char *p=NULL;char pending[4096];const char *out=getenv("BT3_CHECKPOINT_FRESH_OUT");FILE *f;int ok=0;
 for(i=0;i<9;i++)if(part[i])present|=1u<<i;
 if(bad || !out)goto done;
 for(i=0;i<9;i++){if(!part[i] || size[i]>TC_WIRE_SNAPSHOT_MAX-capacity)goto done;raw[i]=(TcCombinedPart){part[i],size[i]};capacity+=size[i];}
 p=malloc(capacity);if(!p || !TcSnapshot_EncodeCurrent(raw,&c,tick,p,capacity,&n) || n!=capacity || snprintf(pending,sizeof(pending),"%s.part",out)>=(int)sizeof(pending))goto done;
 f=fopen(pending,"wb");if(!f)goto done;ok=fwrite(p,1,n,f)==n;if(fclose(f))ok=0;
 if(ok)ok=TagNet_CheckpointFreshCandidate(pending,out,TcTransfer_Hash(p,n),tick);
 if(ok && getenv("BT3_CHECKPOINT_FRESH_CANCEL_TEST")){TagNet_CheckpointFreshInvalidate();ok=0;}
 done:fprintf(stderr,"checkpoint fresh: %s tick=%u present=%u bad=%d; nine CURRENT sections, no fixture extras reused, candidate only\n",ok?"CANDIDATE":"REJECT",tick,present,bad);free(p);activeTick=0;
}
void TcCurrent_Record(unsigned kind,unsigned tick,const unsigned char *p,size_t n,unsigned stage,unsigned actors){unsigned i,index;
 if(!Port_CheckpointCurrentWanted(tick))return;
 if(kind==1){TagNet_CheckpointFreshInvalidate();for(i=0;i<9;i++){free(part[i]);part[i]=NULL;size[i]=0;}free(discs);discs=NULL;discBytes=0;activeTick=tick;map=stage;count=actors;bad=0;}
 if(activeTick!=tick)return;if(bad){if(kind==7)finish(tick);return;}
 if(kind==1 || kind==2 || kind==3 || kind==4){index=kind==1?4:kind==2?8:kind==3?2:3;if(!store(index,p,n))bad=1;}
 else if(kind==5){if(n<32 || memcmp(p,"TCAV0001",8) || rd(p+16)+rd(p+20)!=n-32 || !store(1,p+32,n-32))bad=1;}
 else if(kind==6){if(n<32 || memcmp(p,"TCTDISC1",8) || rd(p+16)+rd(p+20)!=n-32 || !(discs=malloc(n-32)))bad=1;else{discBytes=n-32;memcpy(discs,p+32,discBytes);}}
 else if(kind==7){unsigned char *q;if(n!=2528 || !discs || !(q=malloc(discBytes+n)))bad=1;else{memcpy(q,discs,discBytes);memcpy(q+discBytes,p,n);if(!store(0,q,discBytes+n))bad=1;free(q);}finish(tick);}
}

void Port_CheckpointEffectInspectReport(unsigned ok,unsigned stage,unsigned emitters){fprintf(stderr,"checkpoint effect inspection: %s stage=%u emitters=%u; stages=0:managers,1:resources,2:links,3:particles,4:RNG,5:graph,6:codecs; no section stores\n",ok?"PASS":"UNSUPPORTED",stage,emitters);}

void Port_CheckpointEmitterOwnership(unsigned actor,unsigned parents,unsigned resources,unsigned handles,unsigned flags){if(getenv("BT3_CHECKPOINT_FRAME_AUDIT"))fprintf(stderr,"checkpoint emitter ownership: actor=%u parents=%u resource_matches=%u handle_matches=%u flags=%u; diagnostic only, no fallback binding\n",actor,parents,resources,handles,flags);}

void Port_CheckpointEmitterCandidate(unsigned actor,unsigned manager,unsigned matches,unsigned part){if(getenv("BT3_CHECKPOINT_FRAME_AUDIT"))fprintf(stderr,"checkpoint emitter candidate: actor=%u manager=%u matches=%u relative_part=%u; attribution only\n",actor,manager,matches,part);}

void Port_CheckpointOrbEmitterCandidate(unsigned actor,unsigned slot,unsigned color){if(getenv("BT3_CHECKPOINT_FRAME_AUDIT"))fprintf(stderr,"checkpoint orb emitter candidate: actor=%u burst=%u color=%u; unique texture/definition match, attribution only\n",actor,slot,color);}

int Port_CheckpointEmitterOriginEnabled(void){return getenv("BT3_CHECKPOINT_FRAME_AUDIT")!=NULL;}
void Port_CheckpointEmitterBirth(unsigned task){if(task && Port_CheckpointEmitterOriginEnabled())fprintf(stderr,"checkpoint emitter birth: task=%08x\n",task);}
void Port_CheckpointEmitterOrigin(unsigned task,unsigned set,unsigned actor,unsigned part,unsigned slot){if(Port_CheckpointEmitterOriginEnabled())fprintf(stderr,"checkpoint emitter origin: task=%08x set=%08x actor=%u part=%u technique_slot=%u\n",task,set,actor,part,slot);}
void Port_CheckpointEmitterUnmapped(unsigned task){if(Port_CheckpointEmitterOriginEnabled())fprintf(stderr,"checkpoint emitter unmapped: task=%08x\n",task);}

void Port_CheckpointEmitterSetLoad(unsigned set,unsigned owner,unsigned given,unsigned base,unsigned common,unsigned entry){if(Port_CheckpointEmitterOriginEnabled())fprintf(stderr,"checkpoint emitter set load: set=%08x owner=%08x given=%08x base=%08x common=%u entry=%u\n",set,owner,given,base,common,entry);}

void Port_CheckpointImpactEmitterKey(unsigned actor,unsigned manager,unsigned part,unsigned h0,unsigned h1){if(Port_CheckpointEmitterOriginEnabled())fprintf(stderr,"checkpoint impact emitter key: actor=%u manager=%u part=%u hash=%08x%08x; resource binding only, parent restoration pending\n",actor,manager,part,h1,h0);}
