#ifndef TAG_CHECKPOINT_ROSTER_H
#define TAG_CHECKPOINT_ROSTER_H
#include "tag_checkpoint_fighter.h"
#include "tag_checkpoint_action.h"
#include "tag_checkpoint_flags.h"
#include "tag_checkpoint_animation.h"
#include "tag_checkpoint_pose.h"
#include "tag_checkpoint_contacts.h"
#include "tag_checkpoint_body.h"
#include "tag_checkpoint_ground.h"
#include "tag_checkpoint_volumes.h"
#include "tag_checkpoint_cut.h"
#include "tag_checkpoint_blink.h"
#include "tag_checkpoint_look.h"
enum {TC_ROSTER_MAX=15,TC_ROSTER_ACTOR_MAX=32+TC_LOOK_BYTES+TC_BLINK_BYTES+TC_CUT_BYTES+TC_VOL_PACKET_MAX+TC_GROUND_BYTES+TC_BODY_BYTES+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_ANIM_PACKET_MAX+TC_POSE_PACKET_MAX,
 TC_ROSTER_PACKET_MAX=32+TC_ROSTER_MAX*TC_ROSTER_ACTOR_MAX+TC_CONTACT_PACKET_MAX};
typedef struct TcRosterActorBinding {TcFighterBinding core;TcAnimBinding animation;TcPoseBinding pose;uint32_t objectAddress;TcGroundBinding ground;TcVolumeBinding volumes;TcBlinkBinding blink;} TcRosterActorBinding;
typedef struct TcRosterBinding {unsigned count;TcRosterActorBinding *actor;TcContactsBinding contacts;} TcRosterBinding;
/* Combines the existing partial numeric actor sections. Matching prepared
   resources, exclusive simulation access and nonoverlapping actor buffers are
   required. This does not capture all fighter/object state or authorize a join. */
int TcRoster_Validate(const unsigned char *,size_t);
int TcRoster_Capture(const TcRosterBinding *,unsigned char *,size_t,size_t *);
int TcRoster_Preflight(const TcRosterBinding *,const unsigned char *,size_t);
/* Every actor/contact section is staged and checked before the first live
   write. No callbacks, allocations or resource loading occur during commit. */
int TcRoster_Apply(const TcRosterBinding *,const unsigned char *,size_t);
#endif
