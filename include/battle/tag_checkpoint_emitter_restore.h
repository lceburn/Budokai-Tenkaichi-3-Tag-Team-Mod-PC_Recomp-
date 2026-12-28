#ifndef TAG_CHECKPOINT_EMITTER_RESTORE_H
#define TAG_CHECKPOINT_EMITTER_RESTORE_H
#include "battle/tag_checkpoint_emitter_native.h"
#include "battle/tag_checkpoint_particles_native.h"
#include "battle/eft_ae.h"
/* Trusted LOCAL callbacks; none of these addresses appear in a checkpoint. */
typedef struct TcEmitterRngOps {
    void *user;
    int (*validate)(void *,const unsigned char *);
    int (*capture)(void *,unsigned char *);
    /* Must restore a captured valid packet exactly; no partial failure. */
    int (*restore)(void *,const unsigned char *);
    /* Optional local diagnostic: preflight rejection or post-rollback failure. */
    void (*failure)(void *,unsigned,unsigned);
} TcEmitterRngOps;
/* Partial cold factory for an empty, prepared 60-emitter/500-particle pool.
   Active order follows the descriptions; source free-list/task-header history,
   parent handles, sprites and admission are outside this component. Success
   writes only count output entries. Failure preserves output and local pools.
   failAfter is explicit fixture injection (-1 normal), never peer input. */
int TagCheckpointEmitterRestore(const TcEmitter *,const TcEmitterResourceContext *,unsigned,const TcParticles *,const unsigned char *,const TcEmitterRngOps *,BtlTask **,int);
#endif
