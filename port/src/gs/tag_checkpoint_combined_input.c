#include "../../include/tag_checkpoint_combined.h"
#include "../../include/tag_checkpoint_battle_archive.h"
#include "../../include/tag_checkpoint_snapshot.h"
#include "../../include/tag_checkpoint_live_capture.h"
#include "../../include/tag_checkpoint_undo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
extern int TagNet_CheckpointAwaitSnapshot(const char *);
extern int TagNet_CheckpointReceived(const unsigned char **,size_t *);
static unsigned char *archive;static size_t archiveBytes;static TcCombinedPart sections[TC_BATTLE_ARCHIVE_SECTIONS];static TcCombinedContext context;static int ready,battle,boundary;static unsigned sourceTick=30;
static unsigned wholeSourceTick;
int Port_CheckpointSetWholeSourceTick(unsigned tick){if(!getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN") || tick<31 || tick>(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?UINT32_MAX-4096:getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")?1200:900) || !TcUndo_Active() || !TcUndo_Remember(&wholeSourceTick,sizeof(wholeSourceTick)))return 0;wholeSourceTick=tick;return 1;}
unsigned Port_CheckpointSourceTick(void){return wholeSourceTick?wholeSourceTick:ready && boundary?sourceTick:30;}
int Port_CheckpointBoundaryOnly(void){return ready && boundary;}
int Port_CheckpointCombinedContext(unsigned stage,unsigned actors){
 const char *path=getenv("BT3_CHECKPOINT_COMBINED_IN");FILE *f;long n;
 if(!path)return 1;
 if(ready)return boundary==(getenv("BT3_CHECKPOINT_BOUNDARY_ONLY")!=NULL) && battle==(getenv("BT3_CHECKPOINT_BATTLE_ARCHIVE")!=NULL) && context.build==TagNet_BuildIdentity() && context.stage==stage && context.actors==actors && context.tick==30;
 context=(TcCombinedContext){TagNet_BuildIdentity(),stage,actors,30};
 if(!TagNet_CheckpointAwaitSnapshot(path))return 0;
 if(getenv("BT3_CHECKPOINT_OBSERVER_APPLY")){
  const unsigned char *received;size_t bytes;
  if(!TagNet_CheckpointReceived(&received,&bytes) || bytes>TC_COMBINED_MAX)return 0;
  archive=malloc(bytes?bytes:1);if(!archive)return 0;memcpy(archive,received,bytes);archiveBytes=bytes;
  fprintf(stderr,"checkpoint observer: SNAPSHOT MEMORY bytes=%u; no checkpoint file read\n",(unsigned)bytes);
 }else{
 f=fopen(path,"rb");if(!f)return 0;
 if(fseek(f,0,SEEK_END) || (n=ftell(f))<0 || n>TC_COMBINED_MAX || fseek(f,0,SEEK_SET)){fclose(f);return 0;}
 archive=malloc(n?n:1);if(!archive){fclose(f);return 0;}archiveBytes=n;
 if(fread(archive,1,archiveBytes,f)!=archiveBytes || fgetc(f)!=EOF){fclose(f);free(archive);archive=NULL;return 0;}
 if(fclose(f)){free(archive);archive=NULL;return 0;}
 }
 battle=getenv("BT3_CHECKPOINT_BATTLE_ARCHIVE")!=NULL;
 boundary=getenv("BT3_CHECKPOINT_BOUNDARY_ONLY")!=NULL;
 if(boundary){
  TcCombinedPart raw[9];unsigned char *local=NULL;size_t localBytes=0,wireBytes=archiveBytes;
  if(!battle || !TcSnapshot_Inspect(archive,archiveBytes,&context,raw) || !TcSnapshot_Legacy(raw,&context,&local,&localBytes,sections)){fprintf(stderr,"checkpoint boundary: REJECT before section exposure\n");free(archive);archive=NULL;return 0;}
  sourceTick=TcSnapshot_SourceTick(archive,archiveBytes);if(!sourceTick || (sourceTick>30 && !getenv("BT3_CHECKPOINT_LATER_RESTORE"))){free(archive);archive=NULL;free(local);return 0;}
  {uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<archiveBytes;i++){h^=archive[i];h*=UINT64_C(1099511628211);}Port_CheckpointLiveInputHash(h);}
  free(archive);archive=local;archiveBytes=localBytes;
  fprintf(stderr,"checkpoint boundary: imported bytes=%u tick=30; no future samples or late RNG oracle\n",(unsigned)wireBytes);
 }else{
 if(!(battle?TcBattleArchive_Inspect(archive,archiveBytes,&context,sections):TcCombined_Inspect(archive,archiveBytes,&context,sections))){
  fprintf(stderr,"checkpoint combined: REJECT before section exposure; battle=%d\n",battle);free(archive);archive=NULL;return 0;
 }
 }
 ready=1;fprintf(stderr,battle?"checkpoint combined: all nine schemas and cross-section bindings preflighted; bytes=%u actors=%u stage=%u\n":"checkpoint combined: all five trace schemas and records preflighted; bytes=%u actors=%u stage=%u\n",(unsigned)archiveBytes,actors,stage);return 1;
}
int Port_CheckpointCombinedSection(unsigned kind,const unsigned char **data,size_t *bytes){
 if(!ready || !getenv("BT3_CHECKPOINT_COMBINED_IN") || !kind || kind>TC_BATTLE_ARCHIVE_SECTIONS || !sections[kind-1].data || !data || !bytes)return 0;
 *data=sections[kind-1].data;*bytes=sections[kind-1].bytes;return 1;
}
