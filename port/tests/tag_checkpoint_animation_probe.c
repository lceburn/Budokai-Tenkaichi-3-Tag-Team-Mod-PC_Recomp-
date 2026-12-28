#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
extern int Port_CheckpointAnimationProbe(unsigned,unsigned,unsigned,unsigned);
int PortGame_AnimationCapacity(void){assert(0);return 0;}
int main(void) {
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_FIGHTER_TEST"));
#endif
    assert(!Port_CheckpointAnimationProbe(0,3,0,1)); /* disabled: no memory access */
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_FIGHTER_TEST","1",1));
#endif
    assert(!Port_CheckpointAnimationProbe(0,3,0,0)); /* absent object: no dereference */
    puts("PASS animation diagnostic guards: disabled and absent-object paths do not access game memory");
    return 0;
}
