#ifndef TAG_CHECKPOINT_BATTLE_ARCHIVE_H
#define TAG_CHECKPOINT_BATTLE_ARCHIVE_H
#include "tag_checkpoint_combined.h"
enum {TC_BATTLE_ARCHIVE_INPUTS=5,TC_BATTLE_ARCHIVE_SECTIONS=9};
enum {TC_BATTLE_EMITTER_KEYS=6,TC_BATTLE_EMITTER_BUNDLE=7,TC_BATTLE_CHARGE_GRAPH=8,TC_BATTLE_CONTROL=9};
/* Complete INPUT validation for the supported prepared fixture, not a complete
   arbitrary battle schema or an atomic native apply/room admission protocol.
   Five enclosing parts contain the core, three effects and logical controls. */
int TcBattleArchive_Inspect(const unsigned char *,size_t,const TcCombinedContext *,TcCombinedPart [9]);
int TcBattleArchive_Encode(const TcCombinedPart [5],const TcCombinedContext *,unsigned char *,size_t,size_t *);
#endif
