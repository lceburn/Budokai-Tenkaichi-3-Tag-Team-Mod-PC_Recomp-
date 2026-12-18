# Live Blast 2 deflection follow-up

## Behavior

The existing host-owned Blast 2 deflection checkbox now redirects a live attack,
rather than creating a harmless visual that expires after twelve updates.
Original damage definitions, stage contact, impacts and collision passes remain
in use. Collision allegiance follows the swatter, protecting that fighter and
respecting ordinary team rules. The original source slot is not rewritten.
Rush supers, ultimates, regular ki deflection and the one-stock cost are unchanged.

The successful native swat schedules four local hit-stop updates after one entry
update, allowing the swat animation to enter first. It does not stop the shot or
other fighters. Longer existing stops are preserved. The timers already belong to
native rollback state.

## Implementation boundaries

- Beam and ball tasks retain the deflector in formerly reserved work words;
  the temporary task-byte handoff is consumed before damage resumes. That byte
  is the native multi-hit counter and must not retain an ownership ID.
- The beam is finite and anchored forward from the contact point, then travels
  along its new trajectory. The ball publishes its normal swept collision shape.
- Both re-arm collision/impact feedback after all same-frame collision passes.
  Ground and character contacts use the normal technique impact definitions.
- Redirected shots ignore the original caster's later attack-phase/abort events
  and steering handles. Their effect requests likewise stop following later
  caster animations. Native scene/resource reset and unload cleanup remains.
- Side directions retain exactly two simulation RNG draws. The old lift sign
  was downward in this engine (+Y down); it now gives the intended small upward
  lift. A reflected beam's tail no longer starts behind contact inside the floor.
- No server experiment was merged. The future portable checkpoint must encode
  these deflector work words when this feature is brought into that checkout.

## Verified locally

Windows executable SHA-256:
`2333ac47b38b89ca9cd09a882d4bf18fa055927e51488436ad66ea1d226e6778`.

- Sanitizer tests: production beam/ball post-update, repeated swats, collision
  re-arming, unchanged source data, native character/ground impact selection,
  supported classes, sideways RNG/direction, exact stock policy, and swat timers.
- Native beam and ball continue beyond the former twelve-update cutoff, damage
  a third enemy, keep the deflector unharmed, spend one stock, and enter the swat.
- Directed native ground tests for both types reach actual stage collision and
  finish the redirected attack. This is not a claim of testing every building or
  every attack; those share the existing stage/impact path.
- Paired beam, ball and disabled runs passed with opposite guest preferences,
  delayed changing inputs and actual rollbacks on both clients. No reported desync.
- Existing ordinary charged cancels and custom transformation burst/power-down
  regressions pass. Rendered ball contact shows the swat, outgoing effect, and
  subsequent third-fighter impact.

Evidence is in ignored `port/build/super-live/` and
`port/build/tag-online/super-live-rollback-{beam,ball,disabled}/`.
The first native run failed because the redirected beam immediately struck the
floor; its trace led to the lift/anchor correction. A first paired run had the
host options disabled and was rejected by the fixture; subsequent runs explicitly
set host options and checked that opposite guest preferences could not override them.
An initial delayed run had no actual rollbacks; changing input runs supplied the
rollback evidence above. The first render capture ended before contact and was
replaced by a capture of the correct interval.

Published as Beta 55. The subsequent animation and source-effect presentation
changes are documented separately in `blast2_swat_presentation.md`.
