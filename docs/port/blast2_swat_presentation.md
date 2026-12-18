# Super deflection presentation

## Behavior

The existing Blast 2 deflection option now snaps the defender to the swat contact
pose in the collision frame, without the ordinary 0.15-second entry blend. Only
that animation is held for fifteen native updates (0.5 seconds at 30 Hz). The
old four-update general fighter freeze is removed. Physics, action processing,
other fighters and the projectile continue. An interrupting action clears the hold.
Ordinary ki deflection keeps its original animation entry.

For the same fifteen updates, source-attached emission parts use the defender's
hand and body positions and the outgoing direction. Radiating rays use the body;
hand emissions use the hand. These parts are explicitly killed after the interval.
Projectile parts and linked beam/trail geometry remain with the moving attack.
Shared effect definitions, the original caster identity, damage and stock policy
are not rewritten. A short-lived visual shell allows attachment cleanup if the
projectile hits before the interval ends; it adds no collision records after impact.

This also removes an erroneous beam-node write that overwrote an emission-node
header with a position. The redirected beam's ending timer now starts only once,
rather than restarting on a persistent hit result.

## Verification

Tested Windows executable SHA-256:
`9b1eac3b140e55f98ffe55df077c90ce090460c69ec39a5e4b4163df859b4bc1`.

- Production-code sanitizer tests cover same-frame pose application, fifteen
  animation-only updates, interrupts/reset, untouched freeze timers and another
  fighter's continuing animation. Effect tests cover defender anchors, direction
  forwarding, one restart, timed removal, live projectile/linked geometry routing,
  and unchanged shared definitions and original nodes.
- Native beam and ball tests pass: held swat pose with zero general fighter
  freeze, attack survival beyond the previous cutoff, third-fighter damage,
  unchanged defender HP and exactly one stock spent. Directed ground tests pass
  through native stage collision. These are representative attacks, not every move.
- Paired beam, ball and disabled-option tests pass with opposite guest settings,
  changing delayed inputs and actual rollback on both clients (141/142 rewinds
  at the final reported frame). No desync reported.
- Existing ordinary charge cancels and custom transformation burst/return-to-base
  checks pass. Existing projectile class, collision, stock, direction/RNG and
  startup-cancel policy tests also pass.
- Rendered beam and ball captures show the held defender pose and anchored glow, followed
  by glow removal and the projectile's subsequent third-fighter impact.

Evidence is in ignored `port/build/swat-presentation/` and
`port/build/tag-online/swat-presentation-{beam,ball,disabled}/`.

Dedicated-server experiments are untouched. Before integrating this into the
portable checkpoint branch, encode the swat age and per-fighter hold/pending
state. Local native rollback covers those values in this build.

Saved locally only; this follow-up has not been packaged or published.
