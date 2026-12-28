#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
extern int Port_CheckpointActionProbe(unsigned,unsigned,unsigned,unsigned,unsigned);
int main(void) {
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_FIGHTER_TEST"));
#endif
    assert(!Port_CheckpointActionProbe(0,3,0,0,1));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_FIGHTER_TEST","1",1));
#endif
    assert(!Port_CheckpointActionProbe(0,3,0,0,0));
    puts("PASS attack diagnostic guards: disabled and absent-fighter paths do not access game memory");
    return 0;
}
