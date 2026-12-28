#ifndef TAG_CHECKPOINT_SNAPSHOT_H
#define TAG_CHECKPOINT_SNAPSHOT_H
#include "tag_checkpoint_battle_archive.h"
/* Trusted-local experimental SINGLE boundary. No future states or validation
   oracles. Current prepared schema is bound to logical tick 30; not a room
   admission protocol. Views contain nine raw, pointer-free component sections. */
/* Version 2 binds the actual prepared source tick to the snapshot hash.
   Component decoder anchors remain local tick 30 during migration. */
unsigned TcSnapshot_SourceTick(const unsigned char *,size_t);
int TcSnapshot_EncodeCurrent(const TcCombinedPart [9],const TcCombinedContext *,unsigned,unsigned char *,size_t,size_t *);
int TcSnapshot_Inspect(const unsigned char *,size_t,const TcCombinedContext *,TcCombinedPart [9]);
int TcSnapshot_Encode(const TcCombinedPart [9],const TcCombinedContext *,unsigned char *,size_t,size_t *);
int TcSnapshot_FromArchive(const unsigned char *,size_t,const TcCombinedContext *,unsigned char *,size_t,size_t *);
/* Temporary adapter for existing initial-restore decoders: repeats the boundary
   locally. The boundary-only runtime MUST NOT use these copies as future
   expectations. Caller owns *archive; views reference that allocation. */
int TcSnapshot_Legacy(const TcCombinedPart [9],const TcCombinedContext *,unsigned char **,size_t *,TcCombinedPart [9]);
#endif
