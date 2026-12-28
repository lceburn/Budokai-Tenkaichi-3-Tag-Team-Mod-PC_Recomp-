#include "../include/tag_checkpoint_capture_schedule.h"
#include <assert.h>
#include <stdio.h>
int main(void){TcCaptureSchedule s={0};
 assert(!TcCaptureSchedule_Due(&s,1,611,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,1,612,100,512,30,0,0));
 assert(!TcCaptureSchedule_Due(&s,1,612,100,512,30,1,1));
 assert(TcCaptureSchedule_Due(&s,1,612,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,1,612,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,1,641,100,512,30,1,0));
 assert(TcCaptureSchedule_Due(&s,1,642,100,512,30,1,0)); /* unsupported attempt retries */
 assert(!TcCaptureSchedule_Due(&s,1,1153,642,512,30,1,0));
 assert(TcCaptureSchedule_Due(&s,1,1154,642,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,1,600,642,512,30,1,0)); /* rewind */
 assert(TcCaptureSchedule_Due(&s,2,612,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(0,2,612,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,0,612,100,512,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,2,UINT64_MAX,100,0,30,1,0));
 assert(!TcCaptureSchedule_Due(&s,2,UINT64_MAX,100,512,513,1,0));
 puts("PASS capture scheduler: interval/retry boundaries, readiness, rollback, epoch reset, malformed configuration");return 0;}
