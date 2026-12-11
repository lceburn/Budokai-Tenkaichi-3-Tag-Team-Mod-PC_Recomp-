# Creator and combat follow-up

Dedicated-server work is paused. Training changes were explicitly removed from
this update's scope. No launcher release has been published for this work.

## Completed locally

- Build retention: retain three successful native save backups; protect failed
  jobs; remove released native preview and successful edit/create staging files.
- Portrait routing: both character selectors use the visual donor, independently
  of Stats. Default uses Body; an explicit Portrait choice uses that donor.
  Custom `chip.bin` artwork retains precedence. A missing large portrait now
  falls back to the same visual donor. Older imports without body/portrait
  metadata retain their previous gameplay-donor fallback.

The focused Windows portrait probe covers Default, explicit Portrait and resetting
to Default, with Stats unchanged. All 29 existing synthetic routing tests pass
under Linux ASan/UBSan. The Windows game build links and passes a rendered stock
offline fight plus the existing paired four-fighter case 99 with forced delay and
rollback. These are regression checks, not a screenshot verification of every
custom character-select mode.

## Alternate head donor outfits implemented locally

Whole Head, Head, Hair and Face now expose donor outfits with L1/R1 in their
picker. Match body is the unchanged default; explicit outfits one through four
are limited by the selected donor's available costume count. Whole Head updates
all three parts. Clothing remains owned by Body and the existing body-part
choices. The existing `, costume N` recipe representation is reused, so normal
recipe sharing and finished-file fallback remain available.

Native loading resolves the explicit donor outfit independently of the output
body outfit. Head parts merge only when donor AND chosen outfit match. Seam
identity also distinguishes outfits of the same donor. Missing damaged donor
models fall back to the selected intact outfit instead of silently switching to
its first head. The old inherited loading and seam identity paths remain intact.
The editor's write validator was also updated; the first real menu run caught
that extra rejection after direct generation already worked.

`warrior_head_costumes.cpp` checks parsing, unchanged inherited resolution,
explicit resolution across body costumes, a missing-damaged-model fixture, full
Videl generation and mixed head/hair outfits from the same donor. Four generated
body models remain, two visibly different from the inherited selection; moves,
effects, stats and portrait resources remain identical. Kefla's tested outfits
have identical head surfaces, which is valid: outfits need not have different
heads. The reusable `warrior_head_compatibility.cpp` baseline audit also passes
72 composition-only combinations across three bodies, three donors, two costumes
and four part masks.

The Windows game build passes all twelve runtime costume/damage cases for
inherited, fixed and mixed heads. A real pad-input menu run selects Videl outfit
two, displays a native preview matching the generated model byte for byte, then
discards and removes that preview without modifying saved characters. A second
run exercises Save All, verifies the saved recipe/model, preserves the other test
characters and removes preview/staging work. The preview was visually inspected.
A paired online fight exchanges different alternate-head characters using recipe
rebuilds (361-byte recipes versus roughly 5 MB packages), exercises rollback and
preserves both saved libraries. A final combined-build custom power-up/power-down
online regression also passes. All test libraries are disposable copies.

Evidence is under ignored `port/build/creator-followup/`: `head-costumes-videl-
result.txt`, `head-rendered-result.txt`, `head-ui-runtime-checked/result.json`,
`head-ui-save-checked/result.json`, `head-outfits-online-result.txt` and
`final-form-regression-result.txt`. Tests use the launcher's native-head/hands/body
capability flags. The original reported unknown head/hair/face texture failures
are still unconfirmed; specific failing combinations remain pending. These
checks do not prove every donor combination renders correctly. No release yet.

## Return-to-base links implemented locally

Vanilla Goku (End) Super Saiyan records confirm that returning to base uses cost
zero, sequence 1 and kind 1; ordinary custom links previously forced sequence 0 /
kind 2. Forms now has a Square toggle between Transform and Return to base. The
latter has zero stock cost and uses the native reverse sequence. Existing recipe
links remain unchanged unless explicitly edited.

The form-record sanitizer tests pass, including invalid/nonzero-cost reverse
rejection and unchanged ordinary links. The Windows build and rendered custom
round trip pass through the actual model loader, including the reverse action and
unchanged health. A paired online custom-sharing run with changing inputs and
forced delay passes the round trip on both clients, exercises rollback, and
preserves both saved libraries byte for byte. Evidence is under the ignored
`port/build/creator-followup/` directory (`form-records.txt`, `return-base-runtime`
and `return-base-online-checked-result.txt`). The first online wrapper used the
wrong expected success-label prefix and therefore failed its final string check;
its gameplay log passed. The corrected complete rerun passed. No release published.

## Combat options implemented locally

Two independent saved F1 Combat toggles are implemented, off by default and
synchronized from the host online:

- **Transformation Knockback** adds the native full-power-style bubble when an
  upward transformation completes. The short hit window is native rollback state,
  resets with the fighter and ends when another action starts. Return-to-base,
  defusion and fusion sequences are excluded; vanilla L2 full-power is unchanged.
  Each enemy receives its own range and stage-obstruction checks, independent of
  the locked target. Allies and distant targets are excluded.
- **Guard Cancels Charged Attacks** cancels before release for standing, regular-dash and super-dash
  melee/smash attacks, and existing charged ki-blast actions where supported.
  Supers, ultimates, fully charged strikes already released and other rush attacks
  are excluded. It reads the mapped guard command, uses native guard/turn actions
  and the existing action cleanup, and preserves forced damage/death priority.

Native dispatcher tests pass for 25 charge variants, each testing disabled,
wind-up cancellation, hold cancellation and release exclusion. Charged ki effect
slots clear after cancellation. The real custom-character power-up/down round
trip verifies nearby non-target knockback and ally/distant-target exclusion.
Sanitizer tests cover defaults, host ownership and excluded action ranges. The
Windows photo-mode test passes camera cycling, retained framing and button
passthrough. Paired Windows tests with changing inputs and forced delay pass
the full guard matrix and custom power-up/down with and without shared cameras;
saved custom libraries remain byte-identical. Disabled-state paired checks,
the simultaneous beam/clash regression with both options enabled, and the final
GPU-rendered power-up/down run also pass, with no reported desync. The new
`transformBurstTicks` counter is captured by normal rollback; a future merge
into the paused server experiment must also encode it in portable checkpoints.

Reproduce offline with `port/tests/tag_combat_runtime.py guard|burst --data
<private-copy> --output <ignored-output>`; burst needs a saved warrior with an
upward first link and a return-to-base first link on its target. Socket cases
14/15 select the corresponding fixtures. Allow 3600 network frames for the full
guard matrix (the first shorter run ended before reaching the final cases).
No launcher release has been published for these options.

Final evidence is under ignored `port/build/creator-followup/`: the
`guard-final-checked`, `burst-wall-checked` and `burst-rendered-final` results,
`guard-online-complete-result.txt`, `guard-off-online-result.txt`,
`burst-online-result.txt`, `burst-shared-online-result.txt`,
`burst-off-online-result.txt` and `combat-beam-result.txt`. Earlier failed
development fixtures and the shortened online run are not counted as passes.

## Transformation burst timing follow-up (local, not released)

The optional transformation burst now queues on the new form's closing animation,
then emits once the native model-change handshake has completed. It no longer
waits for idle. Only that loaded upward transformation's closing startup freeze is
released so nearby opponents can react during the animation. The existing
Transformation Knockback checkbox controls this behavior; disabled behavior,
power-down/defusion exclusions, resource loading stops, camera selection and
unrelated attacks' pause rules remain in place. Native partner/giant sequences
which keep their reload request active longer retain a pending burst until it is
safe, rather than bypassing the loader. This does not implement mid-combo
transformation admission, preloading, or fully pause-free transformations.

The burst phase and ticks live in native rollback state and reset with each
fighter. The experimental portable server checkpoint will need to encode both
arrays explicitly when this change is eventually merged there; server work stays
paused in its separate checkout.

Verified locally with the Windows native game: custom power-up/down, shared and
unshared transformation cameras, disabled option, all standing/combo/dash/ki guard
cancels, and a rendered closing-animation capture. New checks require the actual
recipient's knockback before the transformer returns to idle, a safely completed
reload, exactly one burst, and no power-down burst. Paired custom-sharing clients
passed enabled and disabled runs with delayed inputs and rollback, without a
reported desync or saved-library modification. Concurrent Kaioken rush, Spirit
Bomb, Dragon Fist and shared ultimate/transformation regressions passed. A
sanitizer harness exercises the production ordinary-duel freeze body and burst
eligibility, including other starters, real impact freeze timers and loading stops.
Evidence: `port/build/transform-burst-timing/` and
`port/build/tag-online/transform-burst-earlier-custom/` / `transform-burst-disabled/`.
The launcher remains on Beta 51; this follow-up is not packaged or published yet.

## ReShade compatibility investigation

### Standing/combo smash-cancel follow-up

Player testing found that Beta 50 missed standing and in-combo charged smashes.
The six native standing actions select animations in a rotated order; the cancel
predicate incorrectly assumed ascending triples. The old fixture forced the same
incorrect expected animation and therefore masked the defect. The mapping is now
explicit. The revised fixture admits actual Square-hold commands through the
native attack selector from idle and a running rush combo, checks the native
entry animation before testing cancellation, and retains release exclusion.

All six variants and the existing full dash/ki matrix pass offline and on both
peers with delayed inputs/rollback, with the option enabled and disabled. The
rendered transformation-burst/power-down regression also passes. Evidence is in
ignored `port/build/standing-cancel-release/`, including `fix-validation.json`.
The follow-up is prepared for the next signed launcher update.

This is a local ReShade/add-on compatibility request, not native DLSS integration.
The online identity hashes compiled sources/build rules and gameplay data, not
installed graphics DLLs. The renderer uses SDL GPU (normally D3D12 on Windows).
A visual-only injector therefore need not produce a compatibility mismatch, but
actual injection and a mixed-client multiplayer run remain untested. Frame-time
cost, depth-dependent effects and add-ons affecting timing need separate checks.
No ReShade files were installed and no engine graphics dependency was replaced.
