#ifndef TAG_CHECKPOINT_WHOLE_NATIVE_H
#define TAG_CHECKPOINT_WHOLE_NATIVE_H
#include "tag_checkpoint_effect_plan.h"
#include "tag_checkpoint_disc_set.h"
#include "tag_checkpoint_task_pool.h"
#include "tag_checkpoint_control.h"
/* Trusted local bridge only. First round-trip supports ordinary shots and impact effects,
   without charge parents or sprite/billboard impact children. Resources must match. The probe always rolls back. */
typedef struct TcWholeNative {
 TcChargeGraph graph;TcEmitterBundle emitters;TcImpactPool impacts;
 TcDiscSet discs;TcTaskPool pool;TcControl control;unsigned char rng[2528];
} TcWholeNative;
#endif
