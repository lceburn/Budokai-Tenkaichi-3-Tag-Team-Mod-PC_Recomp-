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

The above behavior was published as Beta 56.

## Subsequent cleanup and delayed-release follow-up (local only)

The outgoing attack now stays at the defender's hand for fifteen native updates,
without adding damage/collision records. It then launches in the synchronized
deflection direction. Beam endpoints collapse to the hand during the hold, then
extend forward to their saved finite length as flight resumes; this avoids a
beam head already being far from the defender at release. Balls likewise retain
their velocity but do not advance until release. Other fighters remain live.

Source-attached cleanup now calls each native particle module directly for both
possible handle halves and clears those handles before restarting or finishing
the swat effect. The previous emitter-dispatch cleanup could select just one
half, pass through donor-dependent gates, and leave a killed handle non-null so
the following START reused it. The test now seeds both handles and verifies their
destruction and clearing, including the rays group.

Tested executable SHA-256:
`cdbe6f09e143368250d7322627644f330801ab55c72929ab06a733384bf65e63`.

- Sanitizer tests exercise the production redirected update branches: fifteen
  updates at a moving hand with no hit records, then travel and resumed hits.
  Existing post-update, repeated deflection, class, collision, cost and RNG tests
  pass. The paired-handle cleanup test passes.
- Native beam and ball hold/release tests pass, including hand proximity during
  the hold, movement and empty ray handles afterward, third-fighter damage,
  unchanged defender HP, one-stock cost, and directed ground impacts.
- Zangya/Photon Wave rendered native test passes. Its glow disappears and the
  released attack subsequently hits the third fighter. A rendered Kamehameha
  test also shows hold, release and glow removal. This does not cover every pack.
- Paired beam, ball and disabled-option checks pass with opposite guest settings,
  delayed changing inputs and actual rollback on both clients (140–142 rewinds
  at the final reported frame). No reported desync. Existing charged cancels and
  custom transformation burst/return-to-base regressions pass.

Evidence: ignored `port/build/swat-release-delay/` and
`port/build/tag-online/swat-release-delay-{beam,ball,disabled}/`.
This subsequent follow-up is not packaged or published. Dedicated-server work
remains untouched; the portable format will also need the saved beam length.
