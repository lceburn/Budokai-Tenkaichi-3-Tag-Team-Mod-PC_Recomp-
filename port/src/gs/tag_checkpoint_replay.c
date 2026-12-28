#include "../../include/tag_checkpoint_replay.h"
#include <string.h>
int TcReplay_Init(TcReplay *r,const TcFeedContext *c,const unsigned char *tail,size_t bytes){TcTailContext t;TcFeedContext saved;unsigned count,i;unsigned char request[TC_FEED_REQUEST];
 if(!r || !c || !TcFeed_RequestEncode(c,c->boundary+1,1,request,sizeof(request)))return 0;
 t=(TcTailContext){c->build,c->data,c->epoch,c->boundary,c->snapshot,c->mask};
 if(!TcTail_Inspect(tail,bytes,&t,&count))return 0;
 /* All checks precede writes; validated tail bounds make these appends total. */
 saved=*c;memset(r,0,sizeof(*r));r->context=saved;Lh_Init(&r->history,saved.epoch,saved.boundary+1);
 for(i=0;i<count;i++)Lh_Append(&r->history,saved.epoch,saved.boundary+1+i,tail+TC_TAIL_HEADER+(size_t)i*LH_FRAME_BYTES,LH_FRAME_BYTES);
 r->head=r->history.next;r->oldest=r->history.first;r->ready=1;return 1;
}
int TcReplay_Accept(TcReplay *r,const unsigned char *p,size_t bytes){TcFeedRange a;unsigned char rows[LH_BATCH*LH_FRAME_BYTES];uint64_t keep;unsigned i;
 if(!r || !r->ready || !TcFeed_Read(p,bytes,&r->context,r->history.next,LH_BATCH,rows,sizeof(rows),&a) || a.head<r->head || a.oldest<r->oldest)return 0;
 keep=r->readMax>TC_REPLAY_KEEP-1?r->readMax-(TC_REPLAY_KEEP-1):r->context.boundary+1;
 if(keep<r->context.boundary+1)keep=r->context.boundary+1;
 if(r->history.next+a.count-keep>LH_CAPACITY)return 0;
 for(i=0;i<a.count;i++)Lh_Append(&r->history,r->context.epoch,a.first+i,rows+(size_t)i*LH_FRAME_BYTES,LH_FRAME_BYTES);
 r->head=a.head;r->oldest=a.oldest;r->accepted+=a.count;return 1;
}
int TcReplay_Read(TcReplay *r,uint64_t frame,unsigned char *out,size_t capacity){
 if(!r || !r->ready || !out || capacity<LH_FRAME_BYTES || !Lh_Copy(&r->history,r->context.epoch,frame,1,out,capacity))return 0;
 if(frame>r->readMax)r->readMax=frame;r->reads++;return 1;
}
