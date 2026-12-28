#ifndef TAG_CHECKPOINT_CAPTURE_SCHEDULE_H
#define TAG_CHECKPOINT_CAPTURE_SCHEDULE_H
#include <stdint.h>
typedef struct TcCaptureSchedule {uint64_t epoch,lastAttempt;int attempted;} TcCaptureSchedule;
/* Input frames, never wall-clock time. Call only at a native post-update point.
   Readiness means the previous candidate is fully published, not merely saved. */
static inline int TcCaptureSchedule_Due(TcCaptureSchedule *s,uint64_t epoch,uint64_t now,uint64_t published,uint64_t interval,uint64_t retry,int ready,int resim){
 if(!s || !epoch || !interval || !retry || retry>interval)return 0;
 if(s->epoch!=epoch){s->epoch=epoch;s->lastAttempt=0;s->attempted=0;}
 if(resim || !ready || now<=published || now-published<interval || (s->attempted && (now<=s->lastAttempt || now-s->lastAttempt<retry)))return 0;
 s->lastAttempt=now;s->attempted=1;return 1;
}
#endif
