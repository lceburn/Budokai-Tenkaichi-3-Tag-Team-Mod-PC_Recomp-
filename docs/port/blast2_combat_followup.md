# Blast 2 ki payment and swat follow-up

Follow-up to the published Beta 53 combat settings. Dedicated-server work remains paused.

## Requested behavior

- With Guard Cancels Blast 2 Startup enabled, eligible beam/ball Blast 2 techniques retain their ki during startup. The actual effect FIRE event spends their captured native cost once. Canceling or otherwise leaving before FIRE drops the pending cost through normal action cleanup. Initial availability checks, native ability discounts, rush supers, ultimates, and the disabled setting keep their existing behavior.
- Successful paid Blast 2 deflection raises the native ki-deflection reaction, providing the ordinary swat animation through normal action priority. Rejected contacts do not trigger the reaction or spend a stock.
- The redirected effect turns 75 to 105 degrees left or right from its incoming horizontal trajectory, with a small varied upward lift. It uses exactly two simulation RNG draws, as the previous native direction helper did. It cannot deliberately aim straight back toward the attacker. Deflected effects remain harmless and short-lived.

## State and scope

The captured cost uses unused ranged-action work word 5 plus a pending bit in word 0. Those words already belong to the native rollback state and are cleared on action entry. The pending bit, rather than animation progress or repeated FIRE markers, controls the single charge. Toggling the option during an offline wind-up does not duplicate payment. Firing clears the pending bit before spending ki.

Only the five ranged handler families call the new cost entry point. The same handlers' ultimate slots still pay normally. The earlier launch latch continues closing cancellation once the firing animation begins, and actual effect FIRE events commit payment. No refund is issued, avoiding duplicated refunds and gauge clamping errors.

The sideways helper reads the incoming projectile direction, never the camera or local player's view. Near-vertical shots fall back to the defender's facing to choose a horizontal basis. Original ordinary ki deflection remains unchanged. The two existing saved, host-owned checkboxes control these changes; no new setting IDs are introduced.

## Verified validation

- Production policy/cost sanitizer harness passes all normal ranged slot families, ultimate and disabled behavior, wrong-slot launch rejection, pending cost, single payment on repeated FIRE events, and successful-contact-only swat activation.
- Production direction sanitizer harness passes varied incoming headings and elevations, both lateral directions, normalized finite vectors, aliased input/output, vertical/zero-direction fallbacks, and exactly two RNG draws.
- Production beam/ball post-update, duplicate collision suppression, supported task classes, and earlier ordinary-charge/power-down policy sanitizer regressions pass.
- Full Windows rebuild passed. Native and GPU beam/ball fixtures pass forty startup/hold cost checks, ten first-payment checks, ten duplicate-FIRE checks, pre-launch cancellation checks, the actual Guard+Y input path, one-stock cost, unchanged defender health and cleanup, and entry into the native swat animation. Rendered ball contact shows the swat body motion; the redirected effect travels aside. A narrow frame-by-frame beam capture missed contact and is not used as visual evidence.
- Paired enabled ball and disabled beam runs pass delayed input and forced rollback, opposite guest preferences, host-owned rules, the full cost matrix and successful swat markers, without a reported desync.
- Existing ordinary charged-attack cancels and custom transformation knockback/return-to-base regressions pass with both new settings enabled.
- Final tested executable SHA-256: `d16adf0d182f33dc0d7009c477d4a64edce108638f5b927245e6cf20c837f293`.
- The final build passed native enabled/disabled checks, rendered ball checks, both paired rollback runs, and earlier combat regressions. The earlier beam/ball swat captures exercise the same gameplay code before a help-text-only rebuild.
- Manual F1 inspection confirmed both shortened descriptions fit completely. Both checkboxes respond and save their choices in the isolated settings file. Existing setting IDs and defaults are unchanged.
