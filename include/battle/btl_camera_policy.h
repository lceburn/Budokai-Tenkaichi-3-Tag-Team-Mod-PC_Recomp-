#ifndef BATTLE_CAMERA_POLICY_H
#define BATTLE_CAMERA_POLICY_H
#include "types.h"
/* Presentation policy: native actions, cut timers and cinematic pause rules
 * still run. Never use these filtered helpers for combat decisions. */
s32 Battle_CameraBlock(s32 objId);
s32 Battle_CameraViewActor(s32 actor);
s32 Battle_CameraHasAuthored(s32 objId);
#endif
