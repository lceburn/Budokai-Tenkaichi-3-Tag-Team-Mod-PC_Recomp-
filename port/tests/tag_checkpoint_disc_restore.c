#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_disc_set.h"
#include "../include/tag_checkpoint_task_pool.h"
#include "../include/tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static TcDiscSet state;static TcTaskPool pool;static unsigned char rng[TC_RNG_BYTES];
extern int Port_CheckpointDiscRestorePreflight(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
#define ADDR(x) ((unsigned)(uintptr_t)(x))
static int check(unsigned owners,unsigned a,unsigned b){return Port_CheckpointDiscRestorePreflight(ADDR(&state),sizeof(state),ADDR(&pool),sizeof(pool),ADDR(rng),owners,a,b);}
static uint32_t bits(float f){uint32_t n;memcpy(&n,&f,4);return n;}
int main(void) {
    unsigned i;TcRng r={0};
    assert((uintptr_t)&state<=UINT32_MAX);
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_BUILD_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_DISC_BUILD_TEST","1",1));
#endif
    r.index=624;r.vu0=0x3f800001;r.scene=10;assert(TcRng_Encode(&r,rng,sizeof(rng)));
    pool.count=150;for(i=0;i<150;i++)pool.order[i]=i;
    state.queue.owners=15;state.queue.capacity=150;
    for(i=0;i<15;i++)state.queue.head[i]=state.queue.tail[i]=TC_DQ_NONE;
    for(i=0;i<150;i++)state.queue.node[i].task=state.queue.node[i].next=TC_DQ_NONE;
    assert(check(4,0,0)); /* Empty description needs no textures or bindings. */
    state.count=state.queue.tasks=pool.active=2;
    for(i=0;i<2;i++) {
        TcDisc *s=&state.shot[i];s->actor=i;s->kind=i?3:1;s->resource=i?0x23b:0x239;
        s->arg[2]=bits(1);s->arg[8]=bits(1);s->arg[9]=bits(2);s->arg[10]=bits(3);s->arg[12]=bits(0.7f);
        s->arg[17]=(i<<16)|(s->kind<<24);s->dynamic[31]=1|0x20;
    }
    assert(check(2,1,1));
    state.shot[1].resource=0x239;assert(!check(2,1,1));state.shot[1].resource=0x23b;
    assert(!check(1,1,1) && !check(2,1,0));
    state.shot[1].arg[17]|=1;assert(!check(2,1,1));state.shot[1].arg[17]&=~1u;
    state.shot[1].arg[10]=0;assert(!check(2,1,1));state.shot[1].arg[10]=bits(3);
    state.shot[1].arg[2]=0;assert(!check(2,1,1));state.shot[1].arg[2]=bits(1);
    state.shot[1].task[0]=1;assert(!check(2,1,1));state.shot[1].task[0]=0;
    pool.order[0]=2;pool.order[2]=0;assert(!check(2,1,1));pool.order[0]=0;pool.order[2]=2;
    assert(check(2,1,1));rng[12]=rng[13]=0xff;assert(!check(2,1,1));
    puts("PASS construction preflight: empty, kind-specific resource/texture bindings, roster, constructor values, pool membership and RNG validated before native allocation");return 0;
}
