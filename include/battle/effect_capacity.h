#ifndef BATTLE_EFFECT_CAPACITY_H
#define BATTLE_EFFECT_CAPACITY_H
/* Visual task capacity only. Projectile counts and hit simulation are unchanged. */
#ifdef PORT
#define EFT_SHARED_VISUAL_TASKS 60
#else
#define EFT_SHARED_VISUAL_TASKS 40
#endif
/* Retain the original 12.5 ribbon nodes per task, including allocation/search. */
#define EFT_SHARED_RIBBON_NODES (EFT_SHARED_VISUAL_TASKS * 25 / 2)
#endif
