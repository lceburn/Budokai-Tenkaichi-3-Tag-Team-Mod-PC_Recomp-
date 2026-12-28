#define _POSIX_C_SOURCE 200809L
#include "battle/tag_checkpoint_disc_queue_native.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static EftDiscMgr sourceMgr,targetMgr,beforeMgr;
static EftPTask sourceTasks[TC_DQ_CAPACITY],targetTasks[TC_DQ_CAPACITY];
static EftDisc sourceWork[TC_DQ_CAPACITY],targetWork[TC_DQ_CAPACITY];
static EftPTask *sourceMap[TC_DQ_CAPACITY],*targetMap[TC_DQ_CAPACITY];
static EftDiscRoot sourceRoot={&sourceMgr},targetRoot={&targetMgr};
EftDiscRoot *gEftDisc;
static int fallback;
void Vec4_Copy(void *dst,const void *src){memcpy(dst,src,16);}
/* Observe routing only: this test does not create or advance flight tasks. */
s32 EftDisc_SpawnThrown(EftDiscAtk *arg){(void)arg;fallback++;return 0;}
extern void CheckpointQueue_TestUnlink(int,EftPTask *);
extern int Port_CheckpointDiscQueueCodec(unsigned,unsigned,unsigned);
static TcDiscQueue saved,decoded,before,bad,left,right;
static unsigned char packet[TC_DQ_PACKET_MAX],again[TC_DQ_PACKET_MAX];
static void equalQueues(void) {
    assert(TagCheckpointDiscQueue_Capture(&sourceMgr,sourceMap,TC_DQ_CAPACITY,&left));
    assert(TagCheckpointDiscQueue_Capture(&targetMgr,targetMap,TC_DQ_CAPACITY,&right));
    assert(!memcmp(&left,&right,sizeof(left)));
}
int main(void) {
    unsigned i,j;size_t bytes,againBytes;EftDiscAtk atk;
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_QUEUE_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_DISC_QUEUE_TEST"));
#endif
    assert(!Port_CheckpointDiscQueueCodec(1,1,sizeof(TcDiscQueue)));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_QUEUE_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_DISC_QUEUE_TEST","1",1));
#endif
    assert(!Port_CheckpointDiscQueueCodec(0,0,sizeof(TcDiscQueue)));
    assert(!Port_CheckpointDiscQueueCodec(1,1,0));
    memset(&sourceMgr,0,sizeof(sourceMgr));memset(&targetMgr,0,sizeof(targetMgr));
    assert(TagCheckpointDiscQueue_Capture(&sourceMgr,NULL,0,&saved));assert(!saved.tasks);
    assert(TcDiscQueue_Encode(&saved,packet,sizeof(packet),&bytes));assert(TcDiscQueue_Decode(packet,bytes,&decoded));
    assert(TagCheckpointDiscQueue_Apply(&decoded,&targetMgr,NULL,0));
    memset(&sourceMgr,0x11,offsetof(EftDiscMgr,head));memset(&targetMgr,0x22,offsetof(EftDiscMgr,head));
    for(i=0;i<TC_DQ_CAPACITY;i++) {
        j=(i*7)%TC_DQ_CAPACITY; /* Deliberately different physical receiver slots. */
        sourceMap[i]=&sourceTasks[i];targetMap[i]=&targetTasks[j];
        sourceTasks[i].work=&sourceWork[i];targetTasks[j].work=&targetWork[j];
        sourceWork[i].arg.objId=targetWork[j].arg.objId=(i<4?0:i<6?2:9);
        sourceWork[i].arg.kind=targetWork[j].arg.kind=(i==1?1:0);
        sourceWork[i].flags=targetWork[j].flags=EFT_DISC_ALIVE|EFT_DISC_HELD;
    }
    gEftDisc=&sourceRoot;
    for(i=0;i<8;i++)assert(EftDiscMgr_PushHeld(sourceMap[i],sourceWork[i].arg.objId,i==1?1:0));
    CheckpointQueue_TestUnlink(0,sourceMap[2]); /* Remove a middle node, retain order/cursor. */
    assert(TagCheckpointDiscQueue_Capture(&sourceMgr,sourceMap,TC_DQ_CAPACITY,&saved));
    assert(TcDiscQueue_Encode(&saved,packet,sizeof(packet),&bytes));assert(TcDiscQueue_Decode(packet,bytes,&decoded));
    assert(!memcmp(&saved,&decoded,sizeof(saved)));beforeMgr=targetMgr;
    ((EftDisc *)targetMap[0]->work)->arg.objId=1;
    assert(!TagCheckpointDiscQueue_CanApply(&decoded,&targetMgr,targetMap,TC_DQ_CAPACITY));assert(!memcmp(&targetMgr,&beforeMgr,sizeof(targetMgr)));
    assert(!TagCheckpointDiscQueue_Apply(&decoded,&targetMgr,targetMap,TC_DQ_CAPACITY));assert(!memcmp(&targetMgr,&beforeMgr,sizeof(targetMgr)));
    ((EftDisc *)targetMap[0]->work)->arg.objId=0;
    assert(TagCheckpointDiscQueue_CanApply(&decoded,&targetMgr,targetMap,TC_DQ_CAPACITY));assert(!memcmp(&targetMgr,&beforeMgr,sizeof(targetMgr)));
    assert(TagCheckpointDiscQueue_Apply(&decoded,&targetMgr,targetMap,TC_DQ_CAPACITY));
    assert(!memcmp(&targetMgr,&beforeMgr,offsetof(EftDiscMgr,head))); /* Resource/model prefix remains local. */
    assert(sourceMgr.head[0]!=targetMgr.head[0] && sourceMgr.head[0]->task!=targetMgr.head[0]->task);
    equalQueues();assert(TcDiscQueue_Encode(&right,again,sizeof(again),&againBytes));
    assert(bytes==againBytes && !memcmp(packet,again,bytes));before=decoded;
    for(i=0;i<bytes;i++){assert(!TcDiscQueue_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    beforeMgr=targetMgr;
    bad=saved;bad.node[0].next=0;assert(!TcDiscQueue_Validate(&bad));
    assert(!TagCheckpointDiscQueue_Apply(&bad,&targetMgr,targetMap,TC_DQ_CAPACITY));
    bad=saved;bad.head[0]=bad.tail[0]=TC_DQ_NONE;assert(!TcDiscQueue_Validate(&bad));
    assert(!TagCheckpointDiscQueue_Apply(&bad,&targetMgr,targetMap,TC_DQ_CAPACITY));
    bad=saved;bad.node[3].task=bad.node[0].task;assert(!TcDiscQueue_Validate(&bad));
    assert(!TagCheckpointDiscQueue_Apply(&bad,&targetMgr,targetMap,TC_DQ_CAPACITY));
    {EftPTask *p=targetMap[1];targetMap[1]=targetMap[0];assert(!TagCheckpointDiscQueue_Apply(&saved,&targetMgr,targetMap,TC_DQ_CAPACITY));targetMap[1]=p;}
    assert(!memcmp(&targetMgr,&beforeMgr,sizeof(targetMgr)));
    /* Continue the actual native release algorithms on both managers. First
       release uses task 0, second skips thrown task 0 and automatic task 1,
       then releases task 3. No fallback constructor should be invoked. */
    memset(&atk,0,sizeof(atk));atk.objId=0;atk.pos.z=1;atk.life=90;atk.speed=2;atk.turn=0.1f;
    for(i=0;i<2;i++) {
        gEftDisc=&sourceRoot;assert(EftDisc_Throw(&atk));gEftDisc=&targetRoot;assert(EftDisc_Throw(&atk));equalQueues();
        j=i?3:0;assert(sourceWork[j].flags&EFT_DISC_FLYING);
        assert(((EftDisc *)targetMap[j]->work)->flags==sourceWork[j].flags);
        assert(!memcmp(&((EftDisc *)targetMap[j]->work)->atk,&sourceWork[j].atk,sizeof(atk)));
    }
    assert(!fallback);
    gEftDisc=&sourceRoot;assert(EftDiscMgr_PopHeld(0));CheckpointQueue_TestUnlink(9,sourceMap[7]);
    gEftDisc=&targetRoot;assert(EftDiscMgr_PopHeld(0));CheckpointQueue_TestUnlink(9,targetMap[7]);equalQueues();
    gEftDisc=&sourceRoot;assert(EftDiscMgr_PushHeld(sourceMap[8],9,0));
    gEftDisc=&targetRoot;assert(EftDiscMgr_PushHeld(targetMap[8],9,0));equalQueues();
    assert(sourceMgr.cursor==9 && targetMgr.cursor==9);
    /* Full native capacity, cursor wrap and exhaustion must reconstruct too. */
    memset(&sourceMgr,0,sizeof(sourceMgr));memset(&targetMgr,0,sizeof(targetMgr));gEftDisc=&sourceRoot;
    for(i=0;i<TC_DQ_CAPACITY;i++)assert(EftDiscMgr_PushHeld(sourceMap[i],sourceWork[i].arg.objId,0));
    assert(!EftDiscMgr_PushHeld(sourceMap[0],0,0));assert(sourceMgr.cursor==0);
    assert(TagCheckpointDiscQueue_Capture(&sourceMgr,sourceMap,TC_DQ_CAPACITY,&saved));
    assert(TcDiscQueue_Encode(&saved,packet,sizeof(packet),&bytes));assert(TcDiscQueue_Decode(packet,bytes,&decoded));
    assert(TagCheckpointDiscQueue_Apply(&decoded,&targetMgr,targetMap,TC_DQ_CAPACITY));equalQueues();
    puts("PASS held-projectile queue: local pointer/task rebinding, native release order/skip behavior and out-of-order cleanup continue identically; malformed graphs fail atomically; flight/task construction not tested");
    return 0;
}
