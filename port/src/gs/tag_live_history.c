#include "../../include/tag_live_history.h"
#include <string.h>
int Lh_Init(LhHistory *history,uint64_t epoch,uint64_t first) {
    if(!history || !epoch || first==UINT64_MAX)return 0;
    history->epoch=epoch;history->first=history->next=first;return 1;
}
int Lh_Append(LhHistory *history,uint64_t epoch,uint64_t frame,const unsigned char *input,size_t bytes) {
    if(!history || !epoch || history->epoch!=epoch || !input || bytes!=LH_FRAME_BYTES ||
       frame!=history->next || frame==UINT64_MAX)return 0;
    memcpy(history->input[frame%LH_CAPACITY],input,LH_FRAME_BYTES);
    history->next=frame+1;
    if(history->next-history->first>LH_CAPACITY)history->first=history->next-LH_CAPACITY;
    return 1;
}
int Lh_Copy(const LhHistory *history,uint64_t epoch,uint64_t first,unsigned count,
            unsigned char *out,size_t capacity) {
    unsigned i;
    if(!history || !epoch || history->epoch!=epoch || !out || !count || count>LH_BATCH ||
       capacity<(size_t)count*LH_FRAME_BYTES || first<history->first || first>=history->next ||
       (uint64_t)count>history->next-first)return 0;
    for(i=0;i<count;i++)memcpy(out+(size_t)i*LH_FRAME_BYTES,
                              history->input[(first+i)%LH_CAPACITY],LH_FRAME_BYTES);
    return 1;
}
