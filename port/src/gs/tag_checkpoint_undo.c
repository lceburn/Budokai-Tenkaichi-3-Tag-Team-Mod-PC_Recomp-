#include "../../include/tag_checkpoint_undo.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
typedef struct Range {unsigned char *at;size_t bytes,offset;} Range;
static Range *range;static unsigned char *saved;static size_t used,limit;static unsigned count,capacity;static int active,failed;
static void clear(void){free(range);free(saved);range=NULL;saved=NULL;used=limit=count=capacity=0;active=failed=0;}
int TcUndo_Active(void){return active;}
size_t TcUndo_Bytes(void){return used;}
unsigned TcUndo_Ranges(void){return count;}
int TcUndo_Begin(size_t bytes,unsigned ranges){
 if(active || !bytes || bytes>48u*1024u*1024u || !ranges || ranges>8192)return 0;
 saved=malloc(bytes);range=calloc(ranges,sizeof(*range));if(!saved || !range){clear();return 0;}
 limit=bytes;capacity=ranges;active=1;return 1;
}
int TcUndo_Remember(void *p,size_t bytes){
 uintptr_t first=(uintptr_t)p,last;unsigned i;
 if(!active)return 1;if(failed)return 0;
 if(!p || !bytes || bytes>UINTPTR_MAX-first)goto reject;last=first+bytes;
 for(i=0;i<count;i++){
  uintptr_t a=(uintptr_t)range[i].at,b=a+range[i].bytes;
  if(first>=a && last<=b)return 1;
  /* A new partly overlapping span could have been changed already. Refuse it
     rather than silently recording a mixed-time baseline. */
  if(first<b && a<last)goto reject;
 }
 if(count==capacity || bytes>limit-used)goto reject;
 range[count++]=(Range){p,bytes,used};memcpy(saved+used,p,bytes);used+=bytes;return 1;
reject:failed=1;return 0;
}
int TcUndo_Commit(void){if(!active || failed)return 0;clear();return 1;}
int TcUndo_Rollback(void){
 unsigned i;int ok=1;if(!active)return 0;
 for(i=count;i;i--)memcpy(range[i-1].at,saved+range[i-1].offset,range[i-1].bytes);
 for(i=0;i<count;i++)if(memcmp(range[i].at,saved+range[i].offset,range[i].bytes))ok=0;
 clear();return ok;
}
