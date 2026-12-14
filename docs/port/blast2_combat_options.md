# Optional Blast 2 startup cancel and deflection

Dedicated-server work remains paused in its separate checkout. This change builds on Beta 52.

## Behavior

Two saved checkboxes under F1 > Mod Settings > Combat, both off by default:

- **Guard Cancels Blast 2 Startup**: guard cancels a ranged Blast 2 during its startup or hold animation. Once its native FIRE event occurs, cancellation stays closed even if the attack returns to a charge loop. Rush supers, combo finishers and ultimates are excluded. Spent ki is not refunded. Ordinary charged-attack cancellation remains a separate setting.
- **Deflect Blast 2 Beams and Balls**: hold guard and press Triangle/Y to enter the existing counter stance. A front-facing supported Blast 2 contact spends exactly one blast stock. The projectile visibly travels away using its original effect, then expires without further damage or homing. No stock is spent on rejected contacts. Rush supers and ultimates are excluded.

Online, the host owns both gameplay rules. Existing settings and IDs remain stable.

## Implementation

Ranged native actions 0x106..0x114 use slot triples; the third member of each triple is an ultimate and remains excluded. Actions 0x115..0x11A are combo energy finishers, not selectable Blast 2 techniques. A bit in native per-action work closes cancellation after launch and participates in normal action cleanup and rollback. The real effect FIRE event marks only the current matching fighter and slot.

Guard + Triangle/Y enters action 0x67 / motion 0xF7. Automatic ki reflection (0x3C / 0xFD) is a different action and is not accepted. Paid deflection accepts actual live EftBlast/EftBlastObj task callbacks of Blast 2 slots 2/3, requires a living defender, sufficient stock and a frontal contact. It stores the actual defender in the existing task feedback byte. Further collision records are suppressed before post-update, preventing duplicate damage or cost. Post-update redirects the original effect from the contact point using native ki-deflection direction logic; shared resource/source ownership is unchanged.

## Verified evidence

Current Windows executable SHA-256: `dc9ea98f2161bb153da152f17cf3a4e86f3ebd17e60a88cc19995f45e61236d8`.

- ASan/UBSan policy checks: startup/hold/launch boundaries, excluded actions and slots, actual launch ownership, defaults and host ownership, exact stock spending, wrong stance, back contacts, dead/zero-health defenders and insufficient stock.
- ASan/UBSan production beam and ball post-update checks: actual defender, contact clipping, outgoing velocity and single feedback consumption. Collision/task tests cover duplicate suppression and unsupported tasks.
- Native Windows matrix: all ten ranged slot handlers, with startup/hold enabled, disabled and post-launch latch cases.
- `native-real-stance-ball` and `native-real-stance-off`: native Guard+Y input enters the correct stance; enabled contact preserves health and spends one stock; disabled contact damages normally and spends none.
- `rendered-real-stance-beam` and `rendered-real-stance-ball`: GPU runs pass; contact screenshots show the outgoing attack changing direction. Both immediate contact and twenty subsequent cleanup ticks preserve health and spend one stock.
- `super-combat-enabled-online-final`: paired beam fixture passes delayed input and forced rollback, without a reported desync.
- `super-combat-ball-online-final`: paired energy-ball fixture passes delayed input/rollback; guest starts with opposite local preferences and follows the host rules. Native counter input, complete cancel matrix, one-stock cost, no damage and cleanup markers pass on both clients.
- `super-combat-disabled-online-final`: paired disabled fixture passes with opposite guest preferences. Normal damage and zero deflection cost remain intact.
- `existing-guard` and `existing-burst`: native regressions pass with both new options enabled, including custom form swap, early knockback, one burst and no power-down burst.
- Manual F1 verification passed after restoring the helper's missing temporary directories: both checkboxes and tooltips display under Mod Settings > Combat, defaults are off, each toggle writes the correct saved key, and both enabled choices reload visibly after restarting the isolated game. Switching both off again also saves the correct values. No installed player settings were used.

Earlier automatic-reflection fixtures were the wrong input route and are not release evidence. The corrected fixtures assert the actual Guard+Y selector and entered action/motion. Earlier unexplained chip-damage hypotheses were not established and are not treated as production causes.

Live visual evidence covers stock Kamehameha and Maximum Flasher; other supported projectile packs have production continuation tests but have not all been individually rendered. Tests use isolated settings/saves. No player library is modified. Signed package/upgrade checks are separate release gates; no public release has been made for these options yet.
