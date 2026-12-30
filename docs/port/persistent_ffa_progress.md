# Persistent FFA experiment: development status

This checkout is isolated from the published launcher build. There is no
playable dedicated-server mode yet.

## Ordinary online inspection at the end of the battle update

An opt-in `BT3_CHECKPOINT_FRAME_AUDIT=1` diagnostic now calls independent
read-only readers after `BtlScene_SetSingleView` at the end of `Battle_Update`.
This is after fighters, effect post-update, loaders, stage, cameras, object and
visibility updates. The earlier effect-tree inventory hook is mid-update and
cannot by itself establish this boundary. The new hook does not yet establish
an authoritative confirmed-frame transfer clock or include later outer-loop,
draw or networking work in a complete checkpoint.

`TagCheckpointBoundaryAudit` reads active fighter/form bindings, ordinary-disc
bindings/held queues/pool order, and stage objects/navigation/debris. Stage
inspection now shares the read-only stage reader without recording any
continuation sections. It also queries the partial known-global-task gate.
Readability bits are 1=fighter bindings, 2=disc bindings, 4=stage codec capture,
8=no known blocked global class, 16=fighter payload capture/preflight, and
32=disc payload encode/decode, and 64=effect graph/resource/bundle serialization.
PASS requires all seven bits. A portable
checkpoint is still incomplete. Bit 8 is only the existing partial blocklist.
All reports carry `coverage_complete=0` and explicitly say no publication.
The shared global gate can log rejection; this is not a snapshot attempt.

The host-only sampling policy requires online phase 4, skips rollback passes,
samples by elapsed frame distance (including odd update frames), caps at 64
samples per round and resets per round. It is disabled by default. The new
native object has zero-byte `.data`/`.bss`; counters/scratch remain host-side.
MT words/index and scene RNG are checked unchanged around the audit. This is
not a check of every RNG domain or every byte of game memory.

The ordinary online beam/clash test `update-end-audit-ten` passes with diagnostics
ONLY on the host and absent on the guest: 10 fighters, 2 input-producing clients,
delayed inputs and rollback, 41 samples over frames 0..2401. All binding/stage
checks and sampled RNG checks pass. 13 samples have mask 7 (known global effects
present), 28 have mask 15. No active ordinary discs were sampled in this beam
fixture; active ordinary-disc coverage remains in the prepared collector tests.
This is not an unscripted internet match or ten independent human clients.

Audit coordination, sampling and stage-inspection ASan/UBSan tests pass: disabled
no-op, reader failure reporting, known unsupported classes, RNG mutation
detection, phase/rollback guards, round reset/budget and hook ordering. The real
stage codec fixture confirms inspection produces no continuation records.
All 50 checkpoint Python tests and the Windows build pass.

`update-end-audit-regression` also passes the prepared ten-fighter periodic
restore/later-observer test: later tick 510 restore, matching through 1200,
continued input consumption, clean detach, continuing source players, <=600
cached rows. No source history or admission behavior is changed. Source digest:
`00dd268b67fdda6e721a71467c2c65fe88a345a65026fe409746d8659a80bd1e`.
Evidence: `port/build/checkpoint-probe/update-end-audit-validation.json`, normal
audit summary/log there, and the prepared `observer-verification.json` report.

Next gates are full fighter/projectile payload validation at this boundary,
complete global/persistent-manager coverage, and consistent confirmed-frame
capture before ordinary-match transfer/restore followed by fresh combat. This
audit produces no wire snapshot, creates no fixture attacks and admits no
players. Normal-match joining and a playable server remain unfinished. Launcher
and published release remain unchanged.

## Independent read-only stage binding and observation

`TcStageObjects_BindLocal` is now separate from fixture scheduling and accepts
caller-owned part-binding scratch. It reads existing stage objects, definitions,
model references, navigation and active debris links without reset, destruction,
physics constructors or writes to game state. Its binding output stays unchanged
on rejection; caller scratch is disposable and may be partially filled.
Legacy prepared steps delegate to this same reader using their original scratch.
Local addresses remain trusted process-local inputs, never network-supplied data.

`TagCheckpointStage_Observe` calls an independent host-side observation path.
That path captures both debris physics and object/navigation state before
recording either section. Invalid stage/debris input produces no records. This
does not add transactional file I/O to the existing diagnostic record writer.
The native reader's object has zero-byte `.data`/`.bss`; larger part/packet
scratch is on the host/GS side outside native rollback snapshots, and requires
exclusive simulation-thread access like the existing checkpoint readers.

Prepared combined continuation now uses this observation path when both stage
sections are enabled. Scripted damage, debris creation/release and cleanup
checks remain in fixture preparation/event code. Optional partial fixtures retain
their previous paths. This change enables no new normal-match capture hook.

The real local-address binding and stage/debris codecs pass ASan/UBSan checks
using a low-address fixture: independent caller scratch, shared model references,
unchanged game data, insufficient scratch, object/resource/navigation mismatch,
cyclic debris links, atomic binding rejection and no recording on invalid
object/debris captures. All 50 checkpoint Python tests pass. Windows build passes.

Both paired delayed-input/rollback regressions pass:
- `stage-collector-damage`: four fighters, damaged objects, later observer
  restored from tick 510 and matching through tick 900.
- `stage-collector-falling`: ten fighters, real falling debris, later observer
  restored from tick 510 and matching through tick 1200.

Both original/later observers continue consuming inputs beyond comparison,
detach cleanly, and source players continue with at most 600 cached rows.
These are prepared stock fixtures, not normal-match admission, internet latency
measurements, or an indefinitely running server. Source build digest:
`b4939eca6c52d266095406489f079dd5314f2ee2b6c479636d1a01437e2537c0`.
Evidence: `port/build/checkpoint-probe/stage-read-only-validation.json`, the two
`*-result.txt` logs there, and their `port/build/tag-online/*/observer-verification.json` reports.

Next, connect the independent readers at a completed battle frame boundary and
finish global task/persistent-manager eligibility before enabling ordinary-match
capture. Restoration followed by fresh combat and actual player admission still
need proof. Released systems and launcher remain unchanged.

## Read-only ordinary-projectile bindings, queues and pool order

`TagCheckpointDiscs_Describe` now collects active ordinary-disc local bindings,
held-shot queues and complete active/free pool ordering independently of fixture
creation or advancement. It first uses the production flat-pool validator, then
the production held-queue validator, and publishes all outputs only after both
pass. Scratch is stack-local; the new Windows object has zero-byte `.data` and
`.bss`. It does not allocate, create, advance, release or restore attacks.

An optional stable logical map preserves the existing prepared fixture IDs.
With NULL it uses local physical-slot IDs. These local bindings are not portable
wire addresses; a future fresh-capture consumer must maintain/normalize the
associated shot-ID mapping. This collector does not itself serialize flight or
certify resource/whole-battle completeness. Prepared continuation now calls it
instead of manually walking the active list and independently collecting queues.

The production collector, queue and pool algorithms pass ASan/UBSan fixtures for
empty, mixed and full 150-slot pools, physical versus stable logical ordering,
held queues, unchanged native data and atomic rejection of malformed links,
classes, work bindings, queue owners/cycles, cursor and duplicate mappings.
The standalone harness uses host pointer views and an owner-only work fixture;
the container lacks the 32-bit sanitizer C runtime. It is not a full native
flight/layout test. Windows production compilation and the in-game regression
cover the actual native views. All 50 checkpoint Python tests pass as well.

`disc-collector-periodic` passes the ten-fighter prepared source/observer test
with delay and rollback. The later observer restores tick 510; both observers
match through tick 1200, continue consuming confirmed inputs, and detach cleanly
while source players continue. Source input cache remains bounded at 600 rows.
Source build digest:
`aa6877c709e23f10b44aa9b2b86f35929bbc36239e555327d50975679a99f884`.
Evidence: `port/build/tag-online/disc-collector-periodic-7/observer-verification.json`
and `port/build/checkpoint-probe/disc-collector-periodic-result.txt`.

Normal-match checkpoint capture and player admission are still disabled.
Next prerequisites include separating stage collection from fixture mutations,
finishing global/persistent-manager coverage, and selecting the completed frame
boundary before testing ordinary-match restore followed by fresh combat.
No launcher build is changed or published.

## Read-only active fighter descriptor collector

`TagCheckpointRoster_Describe` now collects the active fighter/form, costume,
member index and local fighter/gauge/model bindings separately from fixture
preparation. It performs no placements, action requests, layer allocation,
collision-volume setup or capture/apply. Descriptor scratch is stack-local;
output descriptors and count are published only after all actors validate.
The existing prepared roster path now calls the same collector. Local bindings
remain addresses for this process, not portable wire data.

The extracted production collector passes ASan/UBSan cases for 10 and 15
fighters, active linked-form selection, unchanged actor state, invalid roster
and member bounds, missing fighter/gauge/model and rejection without partial
output (including a failure at the last actor). All 50 checkpoint Python tests
pass and the Windows executable links successfully.

`roster-collector-periodic` passes the ten-fighter prepared source/observer
regression with delayed inputs and rollback. The later observer restores tick
510, both observers match through tick 1200, confirmed input consumption resumes
beyond comparison, the source cache stays at 600 rows and detach checks pass.
Source build digest:
`36c9b18d9dba124d2acf76b9685898111bc3665c97c4188addbb99fd7b724941`.
Evidence: `port/build/tag-online/roster-collector-periodic-7/observer-verification.json`
and `port/build/checkpoint-probe/roster-collector-periodic-result.txt`.

This extracts one read-only prerequisite. It does not enable normal-match
capture, complete effect coverage or player admission. Remaining work includes
separating projectile/stage collectors from their fixture setup, selecting the
completed simulation boundary, auditing persistent manager/allocation state,
and testing restoration followed by fresh combat. Launcher/released code stays
unchanged.

## Ordinary-battle global task inventory and partial rejection gate

An opt-in diagnostic now walks the central effect-scene task tree during ordinary
`BtlScene_PostUpdate`, including global and per-character branches. It is independent
of checkpoint fixture tick preparation. `BT3_CHECKPOINT_TASK_INVENTORY=1` enables
bounded samples on the normal simulation path. It skips rollback passes, samples
by elapsed frames (including odd update frame numbers), resets its budget per
round and reports local class/parent/layer counts. It does not serialize task
memory or create normal-battle checkpoints.

Native traversal scratch lives on the stack. The tested object has zero-byte
`.data` and `.bss` sections, so diagnostic counters/pointers do not enter the
engine's native game-state snapshot. Aggregation is on the GS/host side. Limits
are 512 lists, 8,192 live tasks, depth 16, 512 class groups and 64 samples per
round. Parent/list/index/link/tail consistency and repeated lists are checked.
Main RNG words/index and the scene RNG are checked unchanged around traversal.
Inventories are local diagnostics. Their samples may include predicted frames
and are not portable checkpoint input or authoritative coverage certificates.

The ordinary online beam/clash fixture (`tag_online_runtime.py --case 4`) stayed
synchronized with inventory enabled ONLY on the host and disabled on the guest.
Initial four- and ten-fighter scans observed 71 task classes. The final ten-fighter
`global-task-inventory-ten` run collected 41 samples, at most
166 lists and 286 live tasks. Its matching
link map resolves every class. 13 samples contain
known unsupported global tasks, with up to 36 such
tasks at once. These are two input producers with a directed attack fixture,
not ten human clients or unscripted internet play.

The scan identifies global technique timelines (`gEftTechEvtTaskClass`), rays,
beam groups, ribbons, links, flashes, struggle/clash sparks and other active
classes absent from the character-manager-only rejection gate. Fresh prepared
capture now calls `TagCheckpointGlobalTasksEligible` before collecting effects.
That function rejects 13 observed unsupported classes, even if their tasks have
no visible children. Its TRUE result means only that no KNOWN blocked class was
found. Other task families and persistent manager state still require audit.
Both logs and reports explicitly carry `coverage_complete=0`.

`global-task-gate-periodic` passes on the final build. Unsupported capture is
rejected, quiet states publish generations 2..6, and a new ten-fighter observer
restores generation 4 / tick 510 and matches through tick 1200. Both observers
continue consuming inputs and detach cleanly, with the original players
continuing. No normal battle capture or player admission is enabled by this work.

All 50 checkpoint/report Python tests and the production traversal/cadence
ASan/UBSan tests pass. The latter cover non-mutation, malformed hierarchy rejection,
invisible global beam owners, odd-frame cadence, rollback skipping and round
reset/budget behavior. The Windows build passes. Verified source digest
`07b9d0b8797ae02cdeefa0ba8949b3286a5d19ff4d6b6f89da05ce6d6ed7da4a`, identity `79b3d5882bb36214`, executable SHA-256 `767d433b658ed3d274e89ee4110d34b954da25d1c29aaad25378435f7c0202d0`.
Evidence is `port/build/checkpoint-probe/global-task-inventory-validation.json`.

`port/tests/tag_checkpoint_inventory_report.py LOG MAP OUTPUT` resolves a local
inventory with the SAME executable's link map and rejects incomplete samples.
An unresolved symbol is reported explicitly. It is never presumed safe to omit.

Before normal-match capture, complete the class/state coverage registry and
separate the existing read-only component collectors from fixture preparation
(which currently places fighters, requests actions and creates synthetic objects).
Then test capture/restore followed by fresh combat, because quiet continuation
alone cannot prove future allocation order or every manager's runtime state.
Broader character/attack coverage, latency/long-session work, custom admission,
active players and server UI remain pending. The launcher is unchanged.

## Periodic prepared capture and newer-generation observer catch-up

The prepared stock-room test now attempts captures repeatedly, retains the last
published generation after an unsupported attempt, and can restore a newer
periodic generation into a newly started native observer. This remains isolated
experimental code. Normal battle integration and player admission are unfinished.

`BT3_CHECKPOINT_FRESH_INTERVAL` enables the prepared schedule. The current test
uses 150 logical ticks between attempts, allowing the existing 256-row confirmed
tail to finish first. Single-capture behavior remains available. New captures
reset their candidate/tail publication state only after the prior attempt settles.
Windows snapshot/tail files use replacement-safe renaming. Published generations
retain private payloads and connection references, so a failed attempt or later
publication cannot replace an existing observer's snapshot/feed context.

Fresh graph capture now refuses active per-character managers other than the
supported charging manager, even when an unsupported owner has no visible child.
This is a conservative CHARACTER-task gate. It does not yet inventory every
global effect/task family and cannot establish arbitrary battle completeness.

Both final scenarios reject the live manager-2 ki blast at tick 60, then publish
generations 2..6 from ticks 210, 360, 510, 660 and 810. The original observer stays
on generation 1. A new observer waits for generation 4, receives the tick-510
snapshot over room TCP and replays actual confirmed inputs. Later generations
continue publishing while that connection remains pinned to generation 4.
Final host/guest snapshot bytes and their confirmed tails match, and the last
snapshot's core equals independently recorded CURRENT source observations.

| Final scenario | Later observer comparisons | Original observer comparisons | Verified source lag |
| --- | --- | --- | --- |
| `checkpoint-periodic-four-final` | 14 state/effect samples, tick 510..900 | 87 state / 88 effect samples | 37 rows |
| `checkpoint-periodic-ten-final` | 24 state/effect samples, tick 510..1200 | 97 state / 98 effect samples | 52 rows |

All state samples compare seven supported canonical groups. The ten-fighter case
uses Free Camera, falling stage objects and delayed inputs with source rollback.
Both observers continue consuming after independent verification, retain no more
than 600 input rows, detach cleanly and leave the original players continuing.
These tests use two network input producers controlling four or ten fighters.
They do not exercise ten separate human connections.

Checkpoint observers now use the existing spectator presentation-skip dispatch
while behind. Their role is outside the player-seat range, so the previous
player-only catch-up logic excluded them. Confirmed replay is still the only
input source. The local rendering flag is explicitly cleared once the gap is
small. Sanitizer tests exercise the production policy, hysteresis, source-boundary
initial gap, rendering resume, error resets and preserved legacy spectator path.
GPU rendering has not received a visual check in this milestone.

The earlier ten-fighter tick-900 runs FAILED freshness and are retained as failed
evidence. Offline comparison of the first late case matched all 14 later state
and effect samples. An earlier-generation timing retry also failed. The original
harness still injected a complete stage-6 restore rollback/retry on arrival.
Timing scenarios now explicitly request `--observer-restore-fault 0`, retaining
atomic undo without artificial failure. Dedicated stage-7/8 failure tests remain
available. Observation can extend through tick 1200 so a late receiver can keep
catching up and have its newer state verified. The 120-row freshness gate, 600-row
cache limit, schema checks and completeness checks are unchanged. The longer
scenario requires 600 further replay rows after its verified endpoint. A first
long run passed native verification but failed an obsolete tick-900 wrapper
assertion. Only the FINAL named runs above count as full passes.

The final Windows build passes, along with 47 checkpoint Python tests, production
eligibility/presentation ASan/UBSan checks and ordinary paired online beam/clash
regression. Build source `e57044221ab0efe41fca0081c3fd8a89ec3f4cf6ca8885f49cdeb6bde68a5163`, identity
`10cd6fe786ca93fc`, executable SHA-256 `7b254ff399db9f13fc61f21b1f2fc70607f1dd7ef5e8a680b3505b0e0f67ab12`.
Evidence is `port/build/checkpoint-probe/periodic-capture-validation.json` plus
the named runs under `port/build/tag-online/`.

Important remaining work includes a complete global task inventory, common
attack coverage, capture/restore integration into normal battles, long-session
clock/expiry refresh, measured join latency, active-player and custom-character
admission, then the server menu/console, bots, respawns and scoring. Prepared
capture remains bounded to source ticks 31..900, while observation may reach
1200. This milestone does not provide indefinitely running periodic capture or
a playable dedicated-server release. Beta 54 and the launcher remain unchanged.

## Restore transaction through input binding and source-clock setup

The receiver now keeps its undo transaction open through input binding and,
for later checkpoints, source-clock setup and the first restored observation.
Commit happens after these operations succeed. Receiver-local replay context,
packet bytes, cache, counters, file pointer/path/offset and clock offset are
included in the undo ranges. Rollback closes a newly opened replay file before
restoring the prior pointer. These host addresses are never serialized.

The native failure harness supports injection stage 7 after binding and stage 8
after later clock setup. `--later-battle-undo` targets the newer observer while
the original observer retains its earlier stage-6 rollback test.

- `checkpoint-binding-rollback` passes with four fighters. The new observer
  binds, rolls back, binds again, then sets its clock and commits. Its undo
  verification covers 964 ranges / 1,634,144 bytes.
- `checkpoint-clock-rollback` passes with ten fighters, Free Camera and rollback.
  The source clock is applied before the injected failure, rolled back, then
  correctly applied again during retry. Verification covers 1,528 ranges /
  2,861,480 bytes. Both cases independently match later state/effects through
  tick 900, continue to consumed delta 2,340 with at most 600 cached rows, detach
  cleanly and leave the original players continuing.
- The Windows build, all 46 checkpoint Python tests and ordinary paired online
  beam/clash regression pass. Evidence is
  `port/build/checkpoint-probe/binding-rollback-validation.json`.

These tests exercise TCP input binding and source-clock failure. File replay
cleanup is implemented but its newly-opened-file failure path has not had a
dedicated runtime test. Periodic capture, comprehensive live-task eligibility
checking and active-player admission remain pending. The published launcher
has not changed.

## Release integration after the methodology review

The isolated server branch now incorporates released source `5bf56cf0` (Beta 54).
Recipe transfer with fallback, creator fixes and released combat options are
present alongside checkpoint transport. Conflicts were reviewed together. The
combined experimental protocol is 13 because its packet layout includes both
recipe and checkpoint messages. Existing published executables remain separate.

The complete Windows build passes. All 46 checkpoint unit tests and production
Blast 2 combat checks pass. `checkpoint-release-integrated-active` passes later
tick-35 restoration, independent state/effect comparison through tick 900 and
continued replay with clean detach. Ordinary paired online regression also passes.
Evidence is `port/build/checkpoint-probe/release-integration-validation.json`.
These runs do not yet cover custom-character joining or checkpoints taken during
the newly released combat actions with their settings enabled.

The next development work follows the review's buffered-join direction. Rollback protection now includes input binding and clock setup, as verified
above. Next inventory
all live task families before accepting a candidate, including unsupported tasks
with no visible child. Periodic capture can retain the last validated candidate,
retry unsupported states and delay a newcomer if that candidate's input history
expires. Measure checkpoint age during sustained combat before relying on this
approach for admission. The manager-2 ki-blast owner remains unsupported, so
common projectile coverage may still be needed to avoid excessive waiting.
Periodic capture and active-player admission have not been implemented by this
integration. Earlier test milestones below retain their original build identities.

Earlier empty-pool milestone: later prepared checkpoints restore with EMPTY effect pools,
including a ten-fighter room with Free Camera and rollback. The original active
checkpoint case still passes. Diagnostics also identified the tick-60 sprite's
resource set as standard ki-blast manager 2, which still has an active parent;
that state remains deliberately unsupported. This is prepared observer replay,
not a playable dedicated server, arbitrary checkpoint support or player admission.

## Later empty-pool receiving restoration and sprite attribution

The live emitter wrapper now accepts an empty bundle and restores its allocator
cursor and RNG without calling constructors. The graph wrapper likewise permits
a genuinely empty graph. Existing typed validation and all-or-nothing apply stay
in force. The directed tick-30 attack assertions are now restricted to that
original fixture; later idle snapshots still undergo complete roster validation,
resource binding, apply and recapture checks.

Verified build: source `a87aa3e802d4be5a68f80517b75c76e483d87b2ff25433997f0a3fbd28289b9b`, identity
`31f6209b34359e70`, executable SHA-256 `87b7df6d1dfbf8a8cc9c9f1d03dc48083c680a905abcb2c2a2f71ba3e11aebe4`.

- Four fighters: `checkpoint-empty-receive-four-v2` restored tick 300 / network
  frame 2,865 (445,040 bytes), with 21 matching later state/effect samples through
  tick 900. This first pass used the preceding `e914c62f58ad9834` build; the final
  build adds read-only attribution and stricter graph failure-result checks.
- Ten fighters: `checkpoint-empty-receive-ten-v2` restored tick 300 / frame 2,893
  (819,398 bytes), with 21 matching later samples of all seven supported groups
  and effect inventories. The original observer matched 87 state / 88 effect
  samples. Both observers continued to consumed delta 2,340, caches stayed at
  600 rows, and the players continued after detach. The independent comparison
  finished at source lag 90 rows, below the unchanged 120-row gate.
- `checkpoint-active-receive-four-regression` repeats the tick-35 active case
  on the final build: all 83 later state/effect samples match through tick 900,
  followed by continued input consumption and clean detach.
- Windows and Linux ASan/UBSan units exercise empty-pool success, late failure
  rollback, preserved allocator/RNG state and the next real particle allocation.
  Graph units cover the typed resource-only owner extension, unknown/mismatched
  feature rejection and full format capacity. The native graph failure test
  constructs a real child even for a one-leaf graph before testing rollback;
  a negative undo-verification result can no longer count as success.
- All 46 checkpoint Python tests and ordinary paired online beam/clash regression
  pass. The published release checkout remains unchanged.

The initial ten-fighter attempt matched state and effects but FAILED freshness;
it is not passing evidence. The comparison was unnecessarily parsing the same
completed source trace four times. It now parses that source once per verification
and fully parses each receiver. Completeness, mismatch checks, freshness and
failure cleanup gates remain unchanged. The v2 run above is the passing result.

`checkpoint-detached-attribution` finds one exact pack/texture match for the
tick-60 sprite in manager 2, with an active native `EftKiBlast` parent. Manager 3
(the charge glow) has no match. Read-only attribution checks known generic
manager classes before inspecting their resource layout; special ki/shock
managers are not cast to that layout. Capture remains rejected: no candidate
snapshot is confirmed or published, and the original pair and existing observer
still match through tick 900 and continue afterward. Resource identity alone is
not a complete restore of this owner and its child handles. The existing directed
`EftDisc` projectile coverage does not prove this `EftKiBlast` task is portable.
Next work must capture/restore that owner's movement, attack/ending state,
resource binding, allocation order and live child links together, then compare
continued movement/hits and cleanup. No sprite or parent is silently substituted.

Evidence: `port/build/checkpoint-probe/empty-restoration-validation.json` and
the named runs under `port/build/tag-online/`. Still pending: general attack
coverage, periodic capture, expired-stream rebootstrap, player admission and the
server UI, console, bots, respawns/scoring and custom-character integration.
Recent released combat changes still need integration/regression in this server
branch before a playable package. Beta 54 is unchanged.

## Later active checkpoint receiving restoration

Snapshot version 2 records the actual prepared capture tick in the checked
envelope. The whole snapshot hash, which also binds the initial input tail and
connection feed, includes that tick. Version-1 initial snapshots remain valid.
The migration component decoders still use a local tick-30 anchor; their
repeated boundary records contain no future states. A newer input requires an
explicit later-restore opt-in before any sections are exposed. After complete
transactional apply and input binding, the directed receiver clock advances
from its local anchor onto the captured source timeline. Only subsequent real
confirmed source inputs drive the replay.

Verified final build: source digest
`3de5cdee501099be71332fb82cdd7eff51cc1073f1f5359c97a906189828da82`,
identity `e90a1029da757ccb`, executable SHA-256
`f534b5044ea760e15fe83d09a7289d7b79d26737c5cf32cccb76af647a03574a`.

- `checkpoint-later-receive-four-v2`: original snapshot at native tick 30 /
  network frame 2,325, later active snapshot at tick 35 / frame 2,335
  (446,928 bytes). The second observer consumes only its own received snapshot,
  tail and live TCP input feed. It matches 83 canonical samples of all seven
  supported groups and 83 effect inventories from tick 35 through 900.
- `checkpoint-later-receive-ten`: ten fighters, seven ordinary shots, an active
  charge and dash-smash companion, falling stage, Free Camera and source
  rollback. Initial boundary 2,353, later boundary 2,363 (823,326 bytes).
  All 83 later battle/effect comparisons pass too.
- Both observers end catch-up at the SAME real source input frame (4,066 for
  four fighters; 4,094 for ten), although their initial boundaries differ.
  The independent comparison completes with source lag 66 / 83 input rows.
  Each then consumes through delta 2,340 from its own boundary with a cache
  capped at 600 rows. The original players continue 600 confirmed frames after
  both observers detach. The first observer's 87 canonical / 88 effect samples
  remain matching throughout.
- Native production-codec and input-bridge ASan/UBSan tests pass with source
  ticks 35 and 900, malformed versions/ticks/reserved fields, preserved version-1
  decoding, and rejection without section exposure when later restore is off.
  All 45 Python checkpoint/comparison tests pass, including strict completeness
  checks and deliberately changed later state/effect data. Normal paired online
  beam/clash play with all experimental checkpoint switches off passes.

The first later-restore run failed at tick 39. Offline comparison showed all
83 fighter/control/aura/projectile/RNG/effect samples matched, but the directed
source fixture explicitly released its synthetic debris and damaged an object
at tick 39. The later receiver had skipped those test events. Replaying the SAME
scheduled test actions on the source timeline fixed that mismatch; no recorded
future state was copied. Test cleanup now withholds the release/VERIFIED signal
after a failed independent comparison. Only the final v2 run above is passing
evidence.

Limits of that earlier active milestone: it proved the prepared tick-35
checkpoint, not arbitrary battle capture. Empty-pool receiving coverage has since
passed as documented above; the manager-2 sprite/owner and other attacks remain
unsupported. Capture/publication
is not periodic yet, same-process expired-stream refresh/rebootstrap is absent,
and no input-producing player is admitted. The server menu, console, bots,
respawns/scoring and custom-character rejoin integration remain pending.
The recent released combat changes still require integration/regression checks
in this isolated server branch before a playable package. Beta 54 is unchanged.

## Atomic newer-checkpoint publication and two observer generations

The opt-in `BT3_CHECKPOINT_FRESH_PUBLISH` path waits for confirmed current-state
capture plus its confirmed input tail. It allocates a private generation, checks
epoch/mask/retention, snapshot identity, both typed schemas and transfer bounds,
then switches the latest reference only after every check passes. It never
reinitializes the continuing input history. Allocation, file, context or validation
failure frees only the private candidate and retains the previous generation.
Existing transfers and input feeds keep their own pinned generation metadata.

The local diagnostic watermark keeps the ORIGINAL observer's context; it is not
the transport context for the later arrival. Separate private feed audit files
allow independent byte checks of the two concurrent contexts.

Verified Windows build: source digest `8dea71397b4a506a8c292ae9c5f192bf7087e751a6b9426209b5b49bfacac40a`,
identity `3b0ec3506362431e`, executable SHA-256
`6073143c26316b201c901474048e70d24c7ce9827b82cb94f90fc743744c6360`.

- `checkpoint-fresh-publish-four-v2`: the first observer restores/replays frame
  2,325 (442,712 bytes); a second observer receives the genuinely newer frame
  2,865 / native tick 300 checkpoint (445,040 bytes) and its matching 256-row
  initial tail. It then receives 1,024 more inputs in its own context.
- `checkpoint-fresh-publish-ten`: ten fighters, seven shots, falling stage and
  Free Camera. First boundary 2,353 (819,102 bytes), new boundary 2,893 / tick
  300 (819,398 bytes). The same independent new-checkpoint/tail/feed checks pass.
- In both runs the first observer stays on generation 1 while latest is 2,
  matches 87 canonical samples and 88 effect inventories through tick 900,
  then consumes through delta 2,340 with at most 600 retained inputs. Original
  clients continue another 600 confirmed frames after both spectators detach.
- `checkpoint-fresh-publish-reject-v2`: corrupting the PRIVATE snapshot copy
  rejects publication, with no generation-2 publish. The old transfer/feed and
  independently verified native replay continue, and original players continue.
- All 43 Python checkpoint protocol tests pass. A normal paired beam/clash run
  with the experiment disabled passes too.

The first two-observer attempt did not pass: the transport-only spectator was
held at local frame zero but inherited a 32-frame feed delay. The test now sets
its feed delay to zero, and the corrected run above passes. This was a test
setup correction; no production simulation behavior was changed for it.

Remaining gates: restore the genuinely later checkpoint into a receiving battle
(including empty effect pools and unsupported parentless sprites), bind the
receiving simulation clock, and prove synchronization after catch-up. Then wire
refresh/reconnection and player admission into a usable server flow. Current
capture/publication remains one prepared candidate, not periodic arbitrary-play
capture. The server checkout predates the released combat changes; integrate and
regression-test the release branch before any playable server package. Beta 54
and the release checkout are untouched by this server milestone.

## Current-state candidate capture (not activation/rejoin)

The opt-in current-capture path collects CURRENT roster, control, rigid debris,
stage/nav, aura/glow, ordinary-shot pool/queues and RNG data at one sampled native
boundary. A read-only native traversal separately captures current emitter keys,
emitter runtime/particle pool and charge parent/sprite graph. Existing resource
probes previously performed local mutation/restore tests; the new capture path
uses a separate read-only lookup instead. It calls no constructors and reads no
old fixture sidecars. The surrounding native continuation check compares RNG
before/after the entire capture, and the existing spectator must continue to
match the original clients.

All nine sections are preflighted with their cross-section bindings and matching
RNG, encoded into a PRIVATE candidate, then queued with the ACTUAL network frame,
round, input mask and hash. Confirmation waits for checked/confirmed inputs past
that frame. Recapture cancels a same-frame pending candidate; rollback across its
frame also invalidates it, and round/mask changes reject it. Confirmation writes
a file and metadata only. It does not reset the round history or replace the
sender generation. The legacy envelope still says logical tick 30 as its LOCAL
reconstruction anchor; the new metadata records the real later source boundary.

The first tick-300 attempt exposed a format assumption requiring a charge parent
at all times. Empty graphs now encode/decode with zero parents/children/emitters;
orphan child/emitter counts still reject, with unchanged decode outputs.
Address/undefined-behavior sanitizer tests cover empty and active/full-capacity
graphs. This is not yet a receiving-side empty-pool restore implementation.

Initial evidence before the final staging-safety build:

- `checkpoint-current-capture-emptygraph`: native tick 300 / network frame 2,865;
  445,040-byte candidate, different from the original 442,712-byte snapshot.
  Both original clients produce identical confirmed bytes. Each current core
  section matches the independent tick-300 observations; all nine schemas and
  current extra-section bindings preflight. The old spectator still matches
  87 canonical samples and 88 effect inventories through tick 900 and continues.
- `checkpoint-current-capture-charge`: active charge capture at native tick 35 /
  network frame 2,335; 446,928-byte confirmed candidate, source pair identical and
  current core observations matching, old spectator unaffected.
- `checkpoint-current-capture-active`: the original expectation of a successful
  tick-60 capture FAILS. Audit shows zero charge parents but a still-live sprite
  with two layers. The graph cannot represent that parentless ownership; the
  candidate is REJECTED with no confirmed output while the old source/observer
  still match and continue. This state remains unsupported, not fixed.

Final confirmation/rollback safety build evidence:

- Source digest `2cb0583672ca6daeed7741bc4900f05cf25dd79bb4869d0801229aba7ad24a73`,
  build identity `480167ffbebd3f28`, data identity `83e3cf7eb247e7d9`.
- `checkpoint-current-final-ten`: ten fighters, tick 300 / network frame 2,893,
  819,398-byte current candidate; original source checkpoint 819,102 bytes.
- `checkpoint-current-final-active`: four fighters, active tick 35 / frame 2,335,
  446,928-byte current candidate; original checkpoint 442,712 bytes.
- Both positive runs produce identical confirmed candidate bytes on the original
  clients; current core observations and all nine-section preflight checks pass.
- `checkpoint-current-final-orphan`: tick-60 unsupported parentless sprite
  rejects with no confirmed candidate or metadata.
- `checkpoint-current-final-cancel`: all nine sections are present and valid,
  then the explicit pending-candidate cancellation runs before confirmation.
  Neither final/metadata nor temporary candidate files remain on either source.
  The test runner labels both negative cases "unsupported rejection"; this
  second case specifically exercises cancellation of a supported candidate.
- All four runs independently compare 87 canonical samples and 88 effect
  inventories through native tick 900, then require 600 more consumed input
  frames with a cache of at most 600 rows. Original players continue after
  spectator detachment. There is no fresh-candidate receiver restoration here.
- `checkpoint-current-final-off`: fresh capture disabled; existing TCP observer
  reconstruction still matches 77 canonical / 78 effect samples through tick
  600, consumes its full 1,024-row feed, and source players continue after exit.
- All 43 checkpoint Python protocol tests pass. The charge-graph C codec passes
  address/undefined-behavior sanitizers, including empty graphs, active/full
  capacity graphs, and malformed decode rejection without partial writes.

The final fixture uses `--fresh-capture-tick` (sampled ticks 31..90, subsequent
multiples of 30, or the configured end), and provides explicit negative modes
for unsupported capture and cancellation before confirmation. This is still
hooked into the prepared native observation driver, not arbitrary normal-game
capture scheduling. Parentless effect representation, serving a fresh candidate
with a new tail without resetting history, fresh receiving restore/rebootstrap,
and a usable join flow remain release gates.

## Later-candidate confirmed-input tail (not wire publication)

The opt-in `BT3_CHECKPOINT_FRESH_TAIL` path waits for a confirmed newer snapshot,
then selects 256 REAL confirmed rows immediately following its actual network
boundary from the continuing `checkpointHistory` ring. It binds those rows to
the newer snapshot hash, build/data, epoch and player mask. It never calls
`Lh_Init`, changes the initial tail context, or publishes a new wire generation.
The guest retains its bounded history for this opt-in test too. Missing/expired
rows, changed context or file errors reject this secondary tail only. The
ordinary sender and existing spectators keep their previous generation.

`checkpoint-current-tail-active` passed on source digest
`7599d18265390d9e4767de424f8a6522d28484419754743cfb3f3ca4088ac5ac`,
build identity `0d7a78c05f457796`. Four fighters capture at native tick 35 /
network frame 2,335. Both sources produce identical 446,928-byte snapshots and
46,176-byte tails, with 256 rows matching the ORIGINAL generation's actual
confirmed input bytes. The independent inspector rejects this new tail with
the old snapshot. The guest log also records rollback from 2,331 invalidating
the pending frame-2,335 snapshot, followed by recapture and safe confirmation.
The original source pair and spectator match 87 canonical samples / 88 effect
inventories through tick 900, then continue for 600 more consumed input frames
within the 600-row cache.

`checkpoint-current-tail-ten` also passes: ten fighters, native tick 300 /
network frame 2,893, identical 819,398-byte snapshots and 46,176-byte tails.
At tail publication the continuing history has oldest frame 2,550 and head
3,150, proving the original boundary (2,353) has rolled out while the NEW
boundary remains usable. Every selected row matches the original-generation
confirmed inputs, old-snapshot binding rejects, and all 87 canonical / 88
effect comparisons plus 600 more consumed input frames pass. The guest again
invalidates on rollback (from 2,892 across captured frame 2,893), recaptures,
then confirms. The new file pair still is NOT sent to or restored by a joiner.

`checkpoint-current-tail-off` passes on this same build with fresh capture/tail
disabled: 77 canonical / 78 effect samples match through tick 600, the original
1,024-row TCP replay completes, and source players continue after detachment.
The 43 Python checkpoint protocol tests also pass on this change.

This gives a candidate snapshot/tail pair, not atomic wire publication or a
receiver restoring a newer boundary. Those are separate remaining gates.

## Immutable sender generations and connection-pinned feeds

The sender now owns immutable generation objects rather than reading a mutable
shared manifest throughout every transfer. The latest published object holds one
reference; each in-flight transfer retains the object it began with. Chunk sizes,
serials, payload pointers and end/ACK validation all use that retained generation.
After ACK, the transfer releases the payload reference but keeps a VALUE COPY of
its verified metadata for future input-feed requests. Feed validation/encoding
now uses that connection's metadata rather than the latest global manifest.
Disconnect/epoch cleanup releases any outstanding transfer reference and clears
the copied context. The latest payload and active transfers are bounded by the
existing peer count and transfer byte caps; completed followers do not keep old
payload blobs alive. This is reference ownership, not an unbounded backup list.

Initial candidate preparation reads/validates into a private object, then swaps
the published latest reference. Allocation/hash/schema failure leaves the prior
published generation untouched. Input collection is not reset by the diagnostic
version switch below. Actual repeated live capture/publication is still absent.

Private `--generation-rotate` publishes version 2 after the observer has received
the first 12,288 bytes of version 1. The newer object describes the SAME captured
world but contains only 128 rows selected from the REAL confirmed tail, compared
with the original 256. Its framing/hash/schemas are validated. Unused allocation
space has a fixed test pattern, so accidental payload aliasing cannot pass the
older transfer's hash checks. The test explicitly does NOT update the capture's
boundary/age, and therefore proves no fresh-checkpoint availability.

Verified strict four-fighter run (`checkpoint-generation-payload-four`):

- Version 2 becomes latest during version-1 transfer; the observer still receives
  the original 442,712-byte snapshot and 46,176-byte/256-row tail byte for byte.
- It ACKs its original version, and feed requests continue under version 1 while
  the global latest is version 2. No input seat or producer mask changes.
- All 87 canonical samples and 88 effect inventories match through native tick
  900. Source head moves 4,080 -> 4,128 during independent comparison; final lag
  62 rows. Native replay then consumes delta 2,340, with 2,084 streamed rows
  accepted and 600 retained; both original clients advance another 600 confirmed
  frames after observer departure.

Strict ten-fighter run (`checkpoint-generation-payload-ten`) passes the same
256-versus-128-row payload separation and old-version feed checks. All 87 canonical
samples and 88 effect inventories match through tick 900; source head advances
4,108 -> 4,176 during comparison (82-row final lag). Continued native consumption
reaches delta 2,340 with 2,084 streamed rows accepted and 600 retained. Both original
clients continue 600 confirmed frames after observer departure.

The native follow fixture adds `--generation-rotate`; no flag changes ordinary
Host/Join. `checkpoint-generation-default-regression` passes with rotation OFF:
77 canonical samples / 78 effect inventories through tick 600, exactly 1,024
later input rows delivered, and continued source play after departure. The
current Windows build and all 43 checkpoint Python tests pass. Tested source:
`4e1f9690bd9ca50b00f001319d87fa8d11fc3bcc93c8c648a78dfdbab6702870`. Next is NEW current-world capture and candidate-tail
publication without reinitializing continuing round history, followed by expired
observer rebootstrap. Later arrivals selecting version 2, arbitrary capture phases,
unsupported effects, actual reconnection and a usable demo are not yet proven by
this single-observer version-switch test.

## Interruption recovery and expired-history isolation

The Windows fixture suspends ONLY the observer native process using
`NtSuspendProcess`, while the host and original guest keep running. It resumes
that SAME process, not a replacement world or a manufactured replay artifact.
A short interruption keeps the TCP connection and retained input history usable;
normal demand-driven replay must catch up and match the source again.

Longer gaps can exceed the receiver deadline and the source's retained history.
The follow-only failure path now explicitly discards the replay cache, disables
its binding, sends a leave notice, closes only that observer socket and reports
`REFRESH REQUIRED`. It does not replay an old tail or automatically reconnect to
the same stale snapshot. Source membership/input mask stays unchanged. This is
safe refusal of an unavailable stream, NOT successful checkpoint refresh.

Verified Windows results on source digest
`b2006819fbba038ffa11bfad9a66e66cf5272e1cecbf2d13e456b225e81f5798`:

- `checkpoint-observer-short-gap`: 1.5-second observer suspension; source head
  2,978 -> 3,067 (89 inputs). After resuming, all 87 canonical samples and 88
  effect inventories match through native tick 900; verification lag 65 rows.
  The observer subsequently consumes delta 2,340, accepted streamed rows 2,084,
  with 600 rows retained. Both original players continue after departure.
- `checkpoint-observer-short-gap-ten`: same suspension with ten fighters,
  seven shots, falling stage and Free Camera; source head 3,310 -> 3,402 (92
  inputs). All 87/88 samples match through tick 900, verification lag 82 rows;
  continuation reaches delta 2,340 with 2,084 accepted rows and 600 retained.
- `checkpoint-observer-expired-gap`: 12-second observer suspension; source head
  2,968 -> 3,690 (722 inputs), retained oldest=3,090, beyond ALL input rows that
  existed before suspension. On resuming, its local stream deadline rejects
  the connection with feed_state=-1, clears the cache and disconnects. This
  exercises timeout after retention expiry, not receipt of TC_FEED_STALE.
  Both original clients advance another 600 confirmed frames AND complete
  matching tick-900 gameplay/effect captures. No fresh receiver restore is
  claimed for this negative case.
- `checkpoint-recovery-disabled-regression`: follow/recovery OFF; the old
  tick-600 endpoint matches 77 canonical samples and 78 effect inventories,
  transfers exactly 1,024 later input rows and leaves both source clients running.
- Windows build and 43 checkpoint Python tests pass. Full saved native logs
  for both short-gap cases and the expiry case contain no assertion failures
  or desync reports, including the interval after the explicit discard.

Use the native follow fixture with `--observer-interrupt 1.5`; the negative case
adds `--observer-interrupt 12 --observer-expire`. The negative fixture still rejects native assertion failures on ALL clients.
It does not compare receiver world state after the explicit discard, since that
world has intentionally ceased to be a valid live replica.
Rendered exit/back-to-menu, actual socket-loss/reconnection, and internet packet
faults are not proven by process-suspension tests.

### What blocks actual refresh

The current-state candidate path above now captures all nine supported sections
at later prepared sample boundaries. It is separate from the original tick-30
capture and does not reuse the original effect extras. It remains incomplete:

1. Capture scheduling is still the prepared observation driver, and parentless
   sprites/billboards cannot yet be represented. The native charge parent can
   terminate while a sprite remains alive: `EftBlastCharge_Term` calls
   `EftEmit_TermState`, whose native implementation releases nothing. Capturing
   only children reachable from live charge parents therefore misses valid
   surviving effects. The tick-60 negative fixture demonstrates this gap.
2. The newer confirmed-input tail above now preserves the continuing ring,
   including rollover. The first-capture `TailCandidate` path still initializes
   that ring, so it must NOT be reused for refresh. The newer snapshot/tail pair
   must next be validated and atomically installed as a new immutable sender
   generation, without changing existing connections' pinned feed contexts.
3. A joining receiver must restore the genuinely newer state, including empty
   pools and its own local clock/resource bindings, and demonstrate synchronized
   continuation. Existing tests still receive the ORIGINAL prepared checkpoint.

Fresh candidate capture is progress toward refresh, not proof of delivery or
rebootstrap. Dedicated-server UI, arbitrary fight coverage, custom joins and
player admission remain unfinished.

## Continuing the restored observer

Private `--observer-follow` requires the existing observer bootstrap/apply path.
It removes the fixed 1,024-row delivery stop for THAT observer only. Requests
remain at most 16 rows and use the same epoch/serial/hash/context checks and
600-row `TcReplay` cache, including protection for unconsumed and retained rows.
The cache is not enlarged, and no room input or result barrier includes this
connection. Valid replies renew a bounded stream deadline; missing inputs still
hold only the receiver and reject on its existing local timeout. Counter overflow
is rejected. This is not yet a long-session clock-rollover solution.

The prepared fixture now compares 87 canonical samples (seven groups) and 88
effect inventories through native tick 900 instead of 600. After the diagnostic
hold is released, follow mode DOES NOT set the old replay-finished flag. Native
input consumption continues from the TCP cache. The fixture requires consumed
delta >= 2,340, at least 600 MORE network inputs after the verified tick-900
endpoint (delta 1,740), accepted streamed rows > 2,080, and cache occupancy <=600.
Only then does the harness disconnect the observer and require both original
players to advance another 600 confirmed frames.

Diagnostic packet audits remain disk outputs. Continuous mode may be terminated
with one outstanding response, so validation requires received bytes to be an
exact prefix of source audit bytes with at most ONE maximum packet outstanding;
all received records still undergo normal typed/context/hash validation. The
fixed-delivery tests retain exact source/receiver audit equality. These debug
artifacts are not a bounded production logging policy.

Verified four-fighter result (`checkpoint-observer-follow-four-run`): state and
effects match through tick 900, applied next=4,066. Source head advances
4,080 -> 4,131 during independent comparison (65-row final lag). After release,
the receiver consumes delta 2,340 with 2,084 streamed rows accepted and precisely
600 retained rows. Source/receiver packet audits verify 2,086 received rows.
Both original clients continue after observer departure. Windows build and all
43 checkpoint Python tests pass.

Ten-fighter result (`checkpoint-observer-follow-ten`): all 87 canonical samples
and 88 effect inventories match through tick 900. Applied next=4,094; source head
moves 4,108 -> 4,177 during comparison (83-row final lag). After release, native
consumption reaches delta 2,340 with 2,084 streamed rows accepted and cache rows
still exactly 600. Transfer audit checks 2,093 received rows. Original producers
continue at least 600 confirmed frames after observer departure. This fixture
uses seven shots, Free Camera, dash-smash and falling stage objects.

Regression `checkpoint-follow-disabled-endpoint` passes with follow OFF: the
old tick-600 hold still matches 77 canonical samples and 78 effect inventories,
receives exactly the configured 1,024 streamed rows, and leaves the source running
after departure. The tested source digest is
`c83a838ff46721715980bb80b8a964d856f13b04ba7c08eeb452061640263765`.

Add `--observer-follow` to the native TCP fixture below and select
`--continue-until 900`. This is finite, prepared simulation-continuation evidence:
state is independently compared THROUGH tick 900; the later 600 input reads
prove continued native consumption, not another whole-world comparison. Rendered
interaction, long soaks, real network interruption/refresh, arbitrary checkpoint
capture, custom characters and player admission remain unproven.

## Native TCP reconstruction in the source room

The private `--observer-bootstrap --observer-apply` fixture extends the checked,
quarantined source-room connection below. After native resources load and the
initial checkpoint/tail arrive, the receiver copies the VERIFIED wire memory
into its private checkpoint archive. The snapshot and tail sentinel paths do
not exist and are never read in this mode. Diagnostic wire dumps remain outputs,
not the transport bridge. The original source room has two producers; the third
process remains observer role 10 and never participates as an input producer or
readiness/result voter (deliberate forbidden-command probes are rejected).

The receiver first runs a LOCAL neutral warmup to initialize the prepared battle
at its existing reconstruction boundary. It does not replay the source's 617-tick
history. At relative tick 30, the current local native restore pipeline resolves
resources, reconstructs the nine supported sections and binds the received
256-row confirmed tail by build/data/epoch/serial/boundary/hash/mask. The observer
uses a separate local replay clock: no ordinary room input barrier, predictions,
rollback saves or input transmission. The first attempted run caught the old
input-marker assertion firing during neutral warmup. That assertion now starts
only after TCP replay binds; both real producer markers are still checked.

Validated subsequent TCP packets feed the existing 600-row `TcReplay` cache
DIRECTLY. Requests pause before they could overwrite unconsumed or retained
rollback rows. A missing input holds ONLY the receiver while pumping the source
connection, with a bounded local deadline. Expired/malformed data rejects replay;
it never switches to unverified live inputs. The received head is tracked using
local receipt time, not a cross-machine performance counter.

At native tick 600, 1,140 network rows beyond the checkpoint have been used by
the actual native input path, including rows beyond the initial tail. The receiver
requires a fresh source head within the 120-row lead bound, then holds its own
world. A separate coordinator checks both original clients and the new receiver:
77 canonical samples of seven groups and 78 effect inventories. It waits beyond
the source rollback margin, checks lag again AFTER comparison, then releases the
DIAGNOSTIC hold. Only diagnostics use same-host files (source head marker,
observations and release signal); native snapshot and input data come from TCP.
This is not a network admission or cross-machine witness protocol.

After verification the fixture holds the receiver at its endpoint, completes the
1,024-row transfer audit, tests all four forbidden commands again and terminates
that observer process. BOTH original players must continue another 600 confirmed
frames. This endpoint fixture does not silently continue with idle controls and
does not claim a continuous spectator view.

Verified so far:

- Windows build and 43 checkpoint Python tests pass.
- Four fighters / one shot / Game Camera / dash-smash / damaged stage, with
  delayed source inputs and rollback: incoming snapshot 442,712 bytes. Native
  replay reaches next=3,466 and initially reports zero-frame input lag. During
  independent comparison source head moves 3,480 -> 3,516; all gameplay/effect
  samples match and the held endpoint is 50 rows behind afterward. Both input
  markers pass after replay binding. The source subsequently confirms another
  600 frames after observer departure. Restore undo/retry checks also pass.

- Ten fighters / seven shots / Free Camera / dash-smash / falling stage:
  snapshot 819,102 bytes, native next=3,494. The TCP cache initially has head=3,505
  (11-row lag); source head moves 3,510 -> 3,562 DURING the independent comparison.
  All 77 canonical samples and 78 effect inventories match, ending at 68 rows
  behind. Input markers and native undo/retry pass, all four forbidden commands
  are blocked, and both original clients advance at least 600 confirmed frames
  after the observer process terminates.

Reproduce using the bootstrap command below with `--observer-apply` added.
The old transport-only bootstrap passes unchanged on this build (held at local
frame zero, checked transfer, forbidden commands blocked and source advancement
after departure). The feature-disabled prepared restore/rollback path also passes:
84 canonical samples and 87 effect inventories through tick 900 match between
source and receiver clients. No launcher files are published from this branch.

Evidence labels under `port/build/checkpoint-probe` and `port/build/tag-online`:
`checkpoint-observer-apply-markers` (four fighters),
`checkpoint-observer-apply-ten` (ten fighters),
`checkpoint-observer-prefetch-regression`, and
`checkpoint-observer-disabled-regression`. Each native TCP run saves an
`observer-verification.json` and per-client comparison reports. Tested Windows
source digest: `0df9243cfc4c9f40ef1eed1843ae000c57a1fd0991a41e5f7402088869f1f8ec`. Continuous read-only viewing,
source-generated network witnesses, arbitrary capture/refresh, broader move/effect
coverage and custom joins remain future gates before player admission or release.

## Direct source-room bootstrap (transport-only)

The private `--observer-bootstrap` fixture adds a third native process AFTER the
original two input producers enter the prepared battle history. An experimental
HELLO flavor is accepted only with BOTH build-test flags and the host observer
gate, during a running non-party stock-fighter match. Existing version, platform,
build and data identity checks still apply. Custom resource catalogs and party
rooms are explicitly unsupported at this stage. Ordinary player/observer HELLO
requests retain their existing behavior.

The accepted connection has observer role 10, no producer/fighter seat and no
change to the immutable source input mask (3 in these two-producer fixtures).
It receives the source configuration and round, loads native battle resources,
then holds inside `TagNet_Loaded` without GO, RNG seeding, simulation ticks or
checkpoint application. Its loop pumps the EXISTING source TCP connection and
receives a schema/hash-checked boundary, initial 256 confirmed rows and 1,024
subsequent rolling rows. Artifact files are diagnostic outputs on each process;
there is no interprocess file bridge or second receiver room in this fixture.
The source never waits for the bootstrap connection's load, inputs or result.

The host restricts bootstrap traffic to ping/pong, departure/loading notices and
checkpoint/feed requests or acknowledgements. Ordinary input/digest/clock
broadcasts are not sent to this connection. It is excluded from custom catalog
membership and result waits, and is closed on round transition. The native test
sends four forbidden commands (input, role change, result, configuration edit),
requires rejection with role/mask intact, terminates the observer process (an
abrupt TCP disconnect), then requires
BOTH original players to advance another 600 confirmed frames. Source gameplay
samples must continue matching between host and guest. Round-transition cleanup
is implemented but not exercised by this prepared long-running fixture.

Verified so far in this milestone:

- Windows build and all 43 checkpoint Python tests pass.
- Four fighters / one shot / Game Camera / dash-smash / damaged stage, with
  delayed input and rollback: snapshot 442,712 bytes and initial tail 46,176
  bytes match both original clients byte for byte. The new connection receives
  all 1,024 rolling rows while its local simulation frame remains zero. Four
  forbidden commands are blocked at source frame 3,612, input mask stays 3,
  and departure is observed at frame 3,620. Both original clients continue
  at least 600 confirmed frames afterward; canonical source samples match.

- Ten fighters / seven shots / Free Camera / dash-smash / falling stage:
  snapshot 819,102 bytes and tail 46,176 bytes match source bytes. All 1,024
  rolling rows arrive, four forbidden commands are blocked at frame 3,642,
  and departure at frame 3,650 leaves both original players running for at least
  600 more confirmed frames. Both source pairs match 77 canonical samples and
  78 read-only effect inventories through native tick 600.

Reproduction (Windows native executable and prepared data required):

```text
python port/tests/tag_checkpoint_disc_build_processes.py --observer-bootstrap --boundary-only --live-tail --wire-delivery --moving-feed --apply-feed --data port/build/checkpoint-probe/editor-data --lag --preroll 2 --aura-restore --stage-rigid --roster --source-ki-charge --particle-pool --emitter-resources --emitter-runtime --emitter-bundle --emitter-live --effect-audit --charge-graph --combined --battle-archive --companion-attack --continue-until 600 --companion-action dash-smash --counts 1 --fighters 4 --view game --stage-objects damage --history-frames 617 --receiver-history-frames 0 --battle-undo 6 --label checkpoint-bootstrap --base-port 19121
```

Use counts 7, fighters 10, view free and stage-objects falling for the larger
fixture. Add `--observer-bootstrap-reject` to leave the host gate OFF and require
safe rejection instead of prefetch.

- Disabled host gate: a third process is refused before native loading. The
  original players continue another 600 confirmed frames AND finish the full
  600-tick capture; their gameplay and effect inventories match. The first
  negative-test coordinator stopped too early for that latter comparison;
  its corrected rerun passes without a game-code change.
- Bootstrap entirely OFF: the previous prepared restore/rollback regression
  still matches 84 canonical samples and 87 effect inventories through tick 900
  on both source and receiver clients. This remains the earlier prepared
  restore test, separate from the new transport-only observer.

The prefetch-only stage does not apply the received checkpoint. The separate
native TCP fixture ABOVE now proves prepared reconstruction and independent
comparison; continuous read-only viewing remains unfinished. Player admission, arbitrary
snapshot phases/refresh, custom joins, menu/console, bots, respawns and scores
remain later work. This is NOT a playable dedicated server or a launcher release.

## Concurrent prewarm, replay and near-head verification

The new opt-in `--concurrent` fixture launches the source room and fresh receiver
room together: four native processes total, with TWO input producers per room.
Source runs with ordinary real-time pacing and delayed inputs/rollback. Receivers
run without pacing or artificial lag so they can catch up; earlier sequential
modes continue to cover receiver rollback. The current fixture fixes source
history at 617 native ticks, receiver history at zero, first epoch/transfer serial
at one, and the prepared capture at relative tick 30. It is not arbitrary capture.

After local battle resources load, each receiver waits at its own initial frame
for the snapshot/tail and a fresh source marker. Its room keeps pumping network
traffic and its local simulation stays held; the SOURCE DOES NOT WAIT for that
receiver. The normal snapshot/tail schemas, build/data identity and source hash
are still checked before use. Bootstrap rejects a checkpoint already outside the
600-frame initial-age limit. It does not generate a refreshed checkpoint yet.

A bounded append reader now tolerates missing/partial feed records while the
relay is writing them. It retries without consuming a partial prefix or changing
the replay cursor, pumps only the receiver room, and fails after a bounded local
wait. Actual streamed input still feeds the native `TagNet_Input` path and the
existing 600-frame cache. Successful runs prove actual record-wait loops occurred;
they did not replay a completely finished artifact.

The 128-byte `TcLiveProbe` marker binds build/data/epoch/serial/snapshot/boundary,
input mask, a per-run nonce, sequence, retained window and source frame. It checks
integrity, window bounds and a fresh performance counter in the SAME HOST counter
domain (one-second maximum age). This is explicitly NOT a cross-machine clock or
network admission protocol. A first overlap attempt caught a Windows sharing
race: replacing an open marker could cause read permission errors. The writer
now uses Windows replace-existing semantics and defers transient sharing errors
to a later source tick; the reader retries transient OS errors. Neither waits for
another process while holding the source simulation.

At native tick 600 each receiver proves streamed controls were used, verifies
that its next input lies within the 120-frame source lead bound, then holds its
own world at that endpoint. The external coordinator waits for the source's
confirmed head to pass the endpoint plus the rollback stability margin, compares
all observed canonical/effect state while both room coordinators remain alive,
and rechecks the lead bound afterward. It then releases the receivers and checks
that the original source continues advancing. No input seat is granted and no
source-room membership or input mask changes.

Verified Windows results:

- Four fighters / one shot / damaged stage / Game Camera / dash-smash:
  both receivers hold at next=3,466 with source head=3,468 (2-frame lag).
  Source head moves 3,480 -> 3,499 DURING independent comparison; verification
  completes at 33 input frames behind. It subsequently reaches 3,608.
- Ten fighters / seven shots / falling stage / Free Camera / dash-smash:
  both hold at next=3,494, source head=3,496 (2-frame lag). Source advances
  3,510 -> 3,538 during comparison; verification completes 44 frames behind.
  Source subsequently reaches 3,638.

In both cases, 1,140 replayed network input frames produce exact matches across
77 observations of seven canonical groups and 78 effect inventories through tick
600, for both source/receiver roles. Runtime source audit bytes equal received
bytes and the usual post-run validations also pass. Source delayed-input
rollbacks and initial restore undo/retry remain exercised. No desync is reported.
This establishes the controlled simultaneous simulation/verification milestone,
not a general server join or an online digest exchange over the source socket.

Receiver prewarm waits of about 44-46 seconds are DELIBERATE waiting for paced
source startup and its long prepared history before the fixed capture. They are
NOT asset-loading timings or product join latency. Frame leads above are test
input-frame counts, not public-internet latency measurements. Headless same-host
resource contention, controlled pacing and stock fighters limit these results.

The sequential native replay regression still matches through tick 600 (77
canonical / 78 effect samples); the feature-disabled regression matches through
900 (84 / 87), including rollback. The marker codec passes Linux ASan/UBSan and
native Windows tests for context/nonce binding, bounds, corruption, truncation,
stale/future counters and foreign counter frequency. All 43 Python checkpoint
tests pass, including correct-checksum invalid marker metadata and the Windows
sharing-error retry regression.

Evidence: `port/build/checkpoint-probe/concurrent-validation.json`,
`checkpoint-concurrent-four-final-result.txt`,
`checkpoint-concurrent-ten-final-result.txt`,
`checkpoint-concurrent-static-regression-result.txt`,
`checkpoint-concurrent-disabled-regression-result.txt` and the corresponding
`port/build/tag-online` logs. Each overlap run also saves
`concurrent-verification.json` at the moment of live comparison. The runtime
harness has a private finish-file signal so the coordinator, rather than a fixed
frame deadline, determines when the continuing source/receiver processes stop.

Next gate: replace the file bridge and second room with a verified read-only
bootstrap on the SOURCE ROOM connection, keep following confirmed inputs after
verification, then wire spectator admission and future scheduled player admission.
The current ordinary HELLO still rejects mid-match non-practice joins. Runtime
checkpoint refresh, arbitrary capture phases/attack coverage, membership events,
custom-resource readiness, released combat-feature integration, server lifecycle,
UI/console, bots, respawns and scoring remain pending. Nothing is published and
normal Host/Join has no new join behavior.

## Previous milestone: native application of recorded inputs

Previously the moving-feed guest audited received inputs without applying them.
`TcReplay` now validates the initial input tail into a receiver-owned 600-frame
cache, accepts sequential checked feed batches on demand, and supplies exact
source-frame rows to the real `TagNet_Input` path. It binds build/data/epoch,
transfer serial, snapshot, boundary and input mask. It retains a 32-frame rollback
floor and rejects batches that would evict unconsumed input. Old cache reads,
corruption, wrong context and duplicate/out-of-order batches fail without changing
cache state/output. A context can also safely be reused when reinitializing it.

The private `BT3_CHECKPOINT_APPLY_FEED` adapter reads validated batch records from
`BT3_CHECKPOINT_REPLAY_FEED`, with the expected transfer serial supplied by the test
harness. It maps source frame offsets to the fresh receiver's local boundary and
serves ALL pad rows through native controls. It never imports future gameplay
states or a late RNG oracle. The cache is loaded only as simulation/rollback asks
for newer input; it does not load the whole stream into an unbounded array.
The two 32-bit native clocks are checked for sufficient remaining range, and the
artifact file closes after rollback can no longer reenter its replay window.

This remains an ARTIFACT REPLAY fixture. The source completes capture/network
transfer before fresh receiver processes start. The feed was actually delivered
over room TCP and independently audited, but applying it here reads a complete
local artifact, not a live socket. The serial comes from test configuration, not
a newly implemented receiver bootstrap. Missing/invalid input sets a sticky test
failure (neutral input is supplied by the test adapter) and cannot pass final
verification. There is no live local-wait/refresh/cancel scheduler yet.

For this mode, input replay finishes at the configured continuation endpoint,
not the older tick-120 endpoint. The native probe calls the verification hook at
that endpoint and reports failure if input application failed. Existing modes
still finish at tick 120 as before.

Verified final Windows cases (two processes per source/receiver room):

- Four fighters, one shot, damaged stage, Game Camera, dash-smash; source history
  617 native ticks, receiver history 0.
- Ten fighters, seven shots, falling stage, Free Camera, dash-smash; source history
  0, receiver history 617.

Both receivers apply 1,140 network input frames through native tick 600: 256 from
the initial tail and 884 that require the later feed. Both source/receiver roles
match all 77 observations of seven canonical gameplay groups and 78 effect
inventories, including delayed inputs, forced rollback and undo/retry. No desync
is reported. Both source audit streams equal the received streams byte for byte.
Native runtime logs prove streamed reads occurred; the cache wrapped and evicted
the earlier initial-tail prefix while preserving recent rollback inputs.

Each receiver accepted 889 feed rows by the verified endpoint, including five
prefetched rows beyond its actual 884-frame requirement. The four-fighter cache
window is [2,871,3,471); ten-fighter window is [1,665,2,265). Both are exactly 600
frames. Four-fighter speculative queries reached delta 1,144 in one role while
the independently verified endpoint remained delta 1,140. Read-call counters
include repeated player/rollback queries and are NOT counts of unique frames.

Portable replay-cache tests pass Linux ASan/UBSan and native Windows: initial-tail
validation, demand-driven replay over repeated ring wraps, unique frame payloads,
recent rollback reads, protection of unconsumed inputs, duplicate/corrupt data,
expired reads, context reuse and unchanged output on rejection. The existing 40
Python checkpoint tests pass. The independent feed auditor now computes the
immutable snapshot checksum once instead of once per packet; validation is the
same.

The old initial-tail-only TCP/restore regression also passes through tick 120,
with 61 canonical and 62 effect comparisons on both clients. The feature-disabled
regression passes through tick 900 with 84 canonical and 87 effect comparisons,
including rollback.

Evidence: `port/build/checkpoint-probe/native-feed-validation.json`,
`checkpoint-apply-feed-four-result.txt`, `checkpoint-apply-feed-ten-result.txt`,
`checkpoint-native-feed-tail-regression-result.txt`,
`checkpoint-native-feed-disabled-regression-result.txt` and their matching
`port/build/tag-online` logs/artifacts. The committed process harness adds
`--apply-feed --moving-feed --wire-delivery --live-tail --boundary-only` with
`--continue-until 600` to exercise this native application path.

Next gate: prewarm an INDEPENDENT receiver while the source remains live, deliver
and restore a sufficiently recent checkpoint, feed the simulation while the
source advances, compare verified gameplay state online and only then admit it.
Current room loading/HELLO still follows the ordinary room flow. Arbitrary capture
phases, runtime checkpoint refresh, membership events, resource admission,
published combat-feature integration and the actual dedicated-server features
remain pending. This milestone does not establish join latency or a smooth
public-internet join, and nothing is published.

## Previous milestone: rolling confirmed-input delivery

The prior transfer froze at its first 256 confirmed rows. With
`BT3_CHECKPOINT_FEED_SEND`, the source now continues appending confirmed inputs to
the existing fixed 600-frame `LhHistory` ring after publishing that immutable tail.
The earlier path still stops recording at 256 when the new flag is absent.
Capture and ordinary input production/prediction are unchanged.

The portable `tag_checkpoint_feed` codec provides bounded requests and batches of
at most 16 frames (ten 18-byte pad rows per frame). Each data packet binds build,
data identity, room epoch, checkpoint transfer serial, snapshot checksum, boundary,
input mask, first frame and window metadata. The head is EXCLUSIVE; the oldest
frame is the earliest usable input for that checkpoint. Requests and statuses
also bind epoch/serial/snapshot/position. Corrupt, wrong-context, duplicate,
noncontiguous, oversized or impossible-window data is rejected before changing
output buffers or cursor state.

The opt-in room consumer starts immediately after the transferred initial tail,
uses one request in flight, and checks monotonically advancing window metadata.
The sender rate-limits data, yields at 32 KiB queued, and returns checked WAIT or
BUSY statuses without advancing the cursor. STALE returns the current window;
the consumer stops with NEEDS NEW CHECKPOINT, accepts no expired rows, and does
not stop or rewind the source. A changed room epoch/input mask fails closed.
That earlier mode is a bounded transport-follow test: it applies no received
feed rows to native gameplay. The new native application mode above extends it
with a SEPARATE receiver phase; neither mode admits a new player/spectator seat.

A retry regression found that the original codec rejected a newer checkpoint if
shared history still included pre-checkpoint rows. Encoding now clips the usable
oldest frame to max(history.first, boundary+1), retaining valid shared history.
The failing test now passes with a new serial/snapshot binding, and old-context
data is rejected. This proves CODEC reuse, not runtime generation, delivery or
application of a refreshed checkpoint. That refresh handshake remains unbuilt.

Verified final Windows cases (two connected processes per room):

- Four fighters, one shot, damaged stage, Game Camera, dash-smash: 1,024 streamed
  frames, 167 data packets, 203,692 audit bytes. The advertised head advances by
  878 frames during delivery; the consumer reaches 153 distinct advertised heads.
  It finishes at next=3,606 with oldest=3,010 and head=3,610.
- Ten fighters, seven shots, falling stage, Free Camera, dash-smash: 1,024 frames,
  208 packets, 208,448 audit bytes. Head advances by 860 frames, with 195 distinct
  caught heads. It finishes at next=head=2,400 and oldest=1,800.

Source audit bytes equal received audit bytes exactly. Independent Python checks
validate all packet metadata/checksums, contiguous ranges and ring-window movement.
Both source rooms keep advancing after following completes. The separate fresh
receiver phase still consumes ONLY the INITIAL 256-frame tail, with 180 inputs
used through logical tick 120; all 61 canonical and 62 effect comparisons pass
with delayed inputs, rollback and undo/retry. It does NOT apply the new 1,024-frame
stream. No desync is reported in these supported stock fixtures.

The expired-consumer run deliberately waits 700 network frames after delivery.
Its request at 2,582 is older than the retained window [2,808,3,408). Source frame
3,416 returns STALE; the consumer writes no accepted stream rows and the source
continues beyond that point. The separate restoration regression still passes.

The final feature-disabled regression also passes through native tick 900, with
84 canonical and 87 effect comparisons matching on both clients under rollback.

Linux ASan/UBSan and native Windows codec tests pass: repeated producer/consumer
ring wrap, all ten input rows, correct-checksum malformed metadata, atomic
rejection, WAIT/BUSY/STALE classification, frame overflow, binding and newer
checkpoint/shared-history reuse. The existing 40 Python checkpoint tests pass.

Evidence: `port/build/checkpoint-probe/moving-feed-validation.json`,
`checkpoint-feed-four-final-result.txt`, `checkpoint-feed-ten-final-result.txt`,
`checkpoint-feed-expired-final-result.txt`,
`checkpoint-feed-disabled-regression-result.txt` and matching `port/build/tag-online`
logs/artifacts. The committed process harness adds `--moving-feed` and
`--feed-expiry` to its `--wire-delivery --live-tail --boundary-only` test path.
Guest/source audit files are test artifacts; synchronous audit IO still needs
removal or asynchronous handling before production performance claims.

Next gate: an independent receiver must preload verified resources, load a
checkpoint, cache and APPLY this rolling stream, and verify its gameplay state
against the still-running source before admission. Runtime checkpoint refresh,
arbitrary capture phases, membership/input-mask events, saved combat-feature
integration, UI/server lifecycle, bots, respawns and scoring remain pending.
The current ordinary room handshake still refuses mid-match non-practice joins;
none of that behavior was changed by this input-feed milestone.

## TCP delivery followed by fresh-process restoration

The opt-in `BT3_CHECKPOINT_WIRE_SEND` host and
`BT3_CHECKPOINT_WIRE_RECEIVE=<artifact prefix>` guest use new appended room message
IDs. Both require the existing disc-build and boundary-only experiment flags.
Normal room inputs, membership, cameras, custom transfers and seat ownership are
not changed. The receiver is an ALREADY CONNECTED room peer during delivery; it
does not apply the received state. The source room completes before the separate
fresh-receiver restoration phase starts.

`tag_checkpoint_transfer` encodes a fixed 96-byte manifest binding build, data,
room epoch, transfer serial, boundary network frame, input mask, byte lengths and
snapshot/tail hashes. Payload chunks are ordered, at most 3 KiB each, with exact
serial/kind/offset/length checks. Limits are 8 MiB per snapshot and the existing
600-frame tail capacity. The receiver uses private caller-owned buffers and
rejects stale serials, wrong context, gaps, duplicates, truncation, oversized
claims and corrupt data. Rejected messages do not modify receiver metadata or
payload buffers. A completed transfer still requires the existing nine-section
snapshot preflight and input-tail preflight before publication and ACK. The
checksum is an integrity check, not cryptographic authentication.

The room hook sends at most four chunks per 16 ms per requested peer and yields
when that peer already has over 32 KiB queued, leaving substantial room for input
traffic. Source payloads are immutable after preparation. Receive buffers and
per-peer transfer progress are discarded on disconnect or room-epoch change;
old artifacts cannot cross the epoch check. Preparation and transfer have
separate bounded timeouts. Readiness requests retry if they arrived before the
host entered the running phase. Nothing waits for an ACK in the simulation.
The first paired run caught an incorrectly early timeout during the long source
history; the corrected build passes both cases below.

Verified Windows cases (TWO connected processes per room, not ten clients):

- Four fighters, one shot, damaged stage, Game Camera, dash-smash:
  442,712-byte snapshot plus 46,176-byte / 256-frame confirmed tail. Source
  advanced from frame 2,587 at tail publication to 2,714 at ACK.
- Ten fighters, seven shots, falling stage, Free Camera, dash-smash:
  819,102-byte snapshot plus the same-size tail. Source advanced from frame
  1,380 at tail publication to 1,534 at ACK.

In both cases the network-received bytes equal both independently captured source
peers' bytes exactly. Fresh receivers read `wire.boundary` and `wire.inputs`, not
the source files. Both source/receiver roles match all 61 canonical gameplay and
62 effect-inventory observations through logical tick 120, with 180 recorded
network input frames, actual button changes, forced delay/rollback and undo/retry.
No desync was reported. Transfer-through-ACK measurements were 995 ms and 2,039 ms
on this machine over loopback; these exclude preparation and are NOT join latency
or public-internet results.

The feature-disabled strict regression also passes through tick 900 on this build,
matching 84 canonical and 87 effect samples on both clients with rollback.

The portable transfer test passes Linux ASan/UBSan and native Windows, including
maximum capacity, abort/retry, stale/repeated packets and malformed metadata with
a VALID recomputed checksum. All 40 existing Python checkpoint tests pass.

Evidence: `port/build/checkpoint-probe/wire-delivery-validation.json`,
`checkpoint-wire-four-result.txt`, `checkpoint-wire-ten-result.txt`,
`checkpoint-wire-disabled-regression-result.txt` and corresponding
`port/build/tag-online/checkpoint-wire-*` source/receiver logs and artifacts.
The committed `tag_checkpoint_disc_build_processes.py --wire-delivery --live-tail
--boundary-only ...` mode performs the TCP delivery / byte equality / fresh restore
chain; it retains the existing fixture requirements.

Still unproven: an independent joiner loading and catching up against a MOVING
source, live resource/seat admission, arbitrary capture phases, moving/expiring
tail offers and membership events. The extra schema validation/file publication
still runs synchronously; capture/preflight cost must be reduced or immutable
serialization moved off-thread before a smooth-join claim. Released combat
features still need their documented integration/checkpoint coverage below.
There is no playable server menu, console, bot administration, scoring or respawn
system yet. The launcher is unchanged.

## Capture during play and confirmed input-tail replay

Five core component callbacks copy their raw boundary state at prepared logical
tick 30. The four emitter/control components have already written their matching
boundary files, which are loaded immediately. `TcSnapshot_Encode` produces a
candidate at that point, before future comparison samples exist. The later full
oracle extraction must match the live-captured bytes exactly on both source peers.

The optional network hook binds the candidate to its actual network frame and
room epoch, and only publishes after `checked` and `confirmed` have passed that
frame with no active resimulation. Capture can be replaced during earlier
rollbacks; a published candidate cannot be silently changed. The source continues
advancing after snapshot and input-tail publication; there is no wait for a joiner.
The prototype still captures only at the prepared logical boundary, not arbitrary
running-world phases.

`TCLTAIL1` records contiguous CONFIRMED inputs starting at boundary network frame
+1. It binds build/data/epoch/snapshot checksum/frame/mask, fixes the ten-row,
18-byte pad layout, checks payload integrity and range arithmetic, and rejects
missing or expired data. The existing 600-frame history bound and 16-frame copy
batches remain bounded; tests publish 256 frames (46,176 bytes including header).
Unused producer rows are neutral, not copied from uninitialized ring slots.
Membership/roster events are not part of this input-tail format yet.

The opt-in receiver validates the tail against its loaded snapshot and expected
source metadata, then maps source-frame offsets to its own checkpoint frame.
Recorded rows feed the real `TagNet_Input` path. The test source injects L3 and
right-stick commands through ordinary room input packets after the boundary;
these commands must be confirmed before recording. Receivers assert that the
recorded gameplay bytes differ from their locally generated test inputs. Replay
mapping remains available over the rollback window; maximum speculative queries
are reported separately from the verified replay endpoint.

This is a TEST input shim within the paired room harness, not the final joiner
transport or admission flow. The source phase runs to completion before the fresh
receiver phase is launched. Thus capture/recording while playing is proven, but
simultaneous download/catch-up against a moving live host is not. There is no new
server menu, seat admission, bot control, scoring or respawn implementation here.

Verified final Windows cases (two processes per room, not ten clients):

- Four fighters / one shot / dash wind-up / damaged stage / Game Camera;
  source history 617, receiver 0. Source network boundary 2325 maps to local 1091.
- Ten fighters / seven shots / dash wind-up / falling stage / Free Camera;
  source history 0, receiver 617. Source network boundary 1091 maps to local 2325.

Both live-capture/input-tail cases match all 61 canonical comparisons and 62
effect samples through logical tick 120: 180 replayed network frames (90 native
simulation ticks). Source/recipient role comparisons, delayed inputs, rollback,
real recorded button differences, undo/retry and natural stage cleanup pass.
The feature-disabled strict multi-frame regression still passes through 900 with
84 canonical and 87 effect samples. The input-tail codec passes Linux ASan/UBSan
and native Windows tests; all 40 checkpoint Python tests pass.

Measured synchronous capture/serialization cost on this dev machine is about
28.6-29.5 ms for four fighters and 62.0-62.4 ms for ten. These are prototype capture
costs, NOT join latency or a smoothness claim. Repeated legacy-schema validation
and serialization/file publication still run on the simulation thread. Reducing
that cost or moving immutable serialization off-thread is a release gate.

Evidence: `port/build/checkpoint-probe/live-tail-validation.json`,
`checkpoint-live-tail-commands-result.txt`, `checkpoint-live-tail-ten-result.txt`,
`checkpoint-live-tail-disabled-regression-result.txt` and their tag-online run
folders. The validation JSON records the exact executable/source identities,
publication-before-future-sample checks, replay endpoint and capture timings.

Next: a prewarmed receiver, arbitrary supported capture boundary, trusted live
frame/epoch coordination, actual snapshot/tail transport, retained-history retry,
same-frame verification against the moving source, and delayed player/spectator
admission using the existing policy. Unsupported active subsystems/events must be
rejected or deferred rather than dropped. Keep the capture performance work and
published combat-feature integration gates explicit. The launcher is unchanged.

## Single-boundary input and independent early continuation

Earlier milestone: direct capture and confirmed file-tail replay were added above.
The network transport/admission limitations in this section still apply.

`TCBND001` carries nine raw component sections from ONE supported prepared
boundary: ordinary shots/queue/task pool/RNG, aura/glow/effect histories, rigid
bodies, stage objects, fighter roster, emitter keys, emitter runtime bundle,
charged parent/child graph, and controls. It contains no later snapshots and no
expected tick-120 RNG. The context is currently restricted to prepared logical
tick 30; this is not yet a general room epoch/frame or network admission format.

The C encoder accepts raw boundary sections. The source test harness still writes
its full oracle trace and then extracts the first state for this experiment; a
live capture coordinator has not been connected. Python packaging matches the
C encoder byte for byte on the saved four- and ten-fighter fixtures. Unit tests
change every later sample and the late RNG while keeping the boundary unchanged;
the resulting boundary payload remains identical.

A temporary local adapter supplies existing initial-restore decoders with local
copies of the same boundary. These copies are not incoming future expectations.
The importer requires explicit boundary mode and the new magic, validates all nine
schemas and cross-section identities before exposure, and refuses missing-section
sidecar fallback. Later observations are labelled OBSERVED and never compared
against the repeated boundary. Legacy multi-frame mode retains its strict future
oracles. This scaffolding is not a final wire/runtime allocation design.

Independent canonical observations now begin at tick 31 in boundary mode: every
tick through 90, then every 30 ticks and the endpoint. The early window observes
90 ticks of continuation from the restored tick 30 through endpoint 120; it does
not measure real join latency. Scoped observation calls are separated from native
apply/fixture calls so recording does not reapply a checkpoint or repeat stage
mutations. RNG before/after each observation must remain identical.

Verified final Windows paired cases:

- Four fighters / one ordinary shot / dash-smash wind-up; Game Camera, damaged
  stage objects, source history 617 / receiver 0. Boundary-only input is 442,712
  bytes. All 61 canonical comparisons and 62 effect samples match through 120.
- Ten fighters / seven shots / dash-smash wind-up; Free Camera, falling objects,
  source history 0 / receiver 617. Boundary-only input is 819,102 bytes. All 87
  canonical comparisons and 88 effect samples match through 900.
- Legacy strict multi-frame regression: four fighters / one shot / standing-smash
  release, through 900. All 84 canonical and 87 effect samples still match.

All cases include two connected processes (not ten independent clients), delayed
inputs/rollback and injected undo/retry. The receiver's source-observation files
are absent from its configured input paths; post-run comparison happens outside
the game. These are deterministic prepared continuation tests. They do not yet
transfer recorded input history from a still-running host or fast-forward a joiner
against that moving live frame.

Linux ASan/UBSan tests pass for encoding/decoding, wrong-format opt-in, malformed
checksummed late components, context/section binding, unchanged rejected views,
initial-decoder adaptation and no file fallback. All 37 checkpoint Python tests
pass. Evidence: `port/build/checkpoint-probe/boundary-snapshot-validation.json`,
`checkpoint-boundary-first-result.txt`, `checkpoint-boundary-ten-tail-result.txt`,
`checkpoint-boundary-legacy-regression-result.txt` and their tag-online directories.
The tested executable/source identities are recorded in the validation JSON.

Next: capture the boundary while the host continues; record and transfer only the
confirmed input tail, replay it within the retained-history bound, compare against
the live host at the same frame, then connect the existing join-ticket/asset/epoch
policy and delayed player/spectator admission. Unsupported active subsystems must
be detected and rejected/deferred, not silently omitted. The launcher is unchanged.

## Body-glow reconstruction and effect-dispatch history

The dash failure below is resolved for the tested profiles. The first integrated
attempt reconstructed the source's progressed glow at the boundary, but the
recipient restarted it on the next update. `BtlChar_IsFxBitNew` reads the current
and previous effect request arrays, which were absent from the earlier fighter
state. Restoring both nine-byte arrays at native offsets 0x1262/0x126B preserves
the real rising/falling edges; no normal effect requests are suppressed.

`TagCheckpointGlow_Tick` now captures native task metadata, active/free task slot
order, emitter progress, quad free/active lists and numeric particle state. The
recipient constructs tasks using its own class/resources at the source's logical
slots, restores numeric state and effect histories, and preserves the saved RNG
around constructors. Local task links, callbacks, texture handles and resource
pointers are never loaded from the packet. The enclosing undo journal includes
the glow manager, task table/list/work, particle pool and effect request arrays.
Unused particle numeric slots are cleared to their source-initial state while
receiver padding and memory outside the prepared pool stay unchanged.

The checked aura trace is now `TCAJ0002`, combining `TCAU0001` numeric aura records
with `TCGF0002` glow/task/effect-history frames. Every record is validated before
section exposure. A malformed slot in the last glow sample is rejected even after
recomputing the section checksum. Continuation uses a `TCAV0001` envelope so both
aura and glow/history bytes participate in the canonical comparison; legacy aura
observation streams remain readable. These are experimental fixture formats, not
a new normal-room protocol.

Final Windows paired runs use the exact build recorded in
`port/build/checkpoint-probe/glow-final-tested-build.json`:

- Four fighters, one ordinary shot, standing-smash release; Game Camera,
  damaged stage objects, source history 617 / recipient 0.
- Ten fighters, seven ordinary shots, dash-smash wind-up; Free Camera,
  falling stage objects, source history 0 / recipient 617.

Both pass all 84 canonical observations through tick 900 and 87 effect-inventory
samples, source/recipient role comparisons, delayed inputs/rollback, and injected
failure after glow/aura apply followed by verified undo/retry. Ten fighters means
two connected processes controlling ten fighters. The earlier four-fighter dash
case also passes through tick 120 (`checkpoint-glow-edges-result.txt`).

The numeric/frame and combined archive tests pass Linux ASan/UBSan. The actual
successful battle archive passes corruption, cross-section and file-bridge
rejection tests under sanitizers. Windows component tests and all 33 checkpoint
Python tests pass. Final evidence is in `glow-restoration-validation.json`,
`checkpoint-glow-final-standing-result.txt`, `checkpoint-glow-final-ten-result.txt`
and their `port/build/tag-online/` run directories. No launcher changes or upload.

Next: separate a single boundary snapshot from the multi-frame validation oracle,
then exercise short input catch-up using the supported state. Inventory and reject
unsupported active subsystems before admission; arbitrary attacks/effects, full
battle coverage and real player/spectator joining are not proven by these tests.
The published guard cancels and transformation knockback still require deliberate
integration and checkpoint coverage before a server release (see below).

## Broader attack coverage exposes missing body-glow restoration

Historical investigation: the missing implementation described in this section
is superseded by the completed reconstruction milestone above.

The companion fixture now accepts melee (action 112), standing smash (75), and
dash smash (85), and verifies the actual saved action/motion. The standing test
captures motion 76 (release), not the held-charge state. It passes all 84 canonical
and 87 effect observations through tick 900 with four fighters, damaged stage
objects, a 617/0 source/receiver age difference, network rollback and undo/retry.
A ten-fighter melee control also passes. These are two connected processes, not
ten independent clients.

Dash smash captures motion 95 (wind-up) and fails the next aura comparison in both
four- and ten-fighter cases. Archive preflight/apply and injected undo/retry pass;
that does not establish correct continuation. In the four-fighter trace the first
mismatch includes a random flame flip. The speed-trail/streak pool is empty on
both sides at ticks 30 and 31, ruling it out as the immediate cause in this case.

Cross-age RNG diagnostics explicitly align source frame 2327 with receiver 1093
(the same logical continuation tick). The receiver performs glow particle-spawn
calls absent from the source at that point; the source performed those calls
earlier. `EftGlow` has separate emitter progress, orientation history, quad pool
and free/active lists, none of which the existing aura section captures. Restarting
the glow or resetting the random seed is insufficient. The direct paired inventory confirms this: source actor 2 has step 2 and 67
live quads at ticks 30/31; receiver has no glow task/quads at restore, then step 1
and 19 quads at tick 31. Both connected clients report the same difference. The
diagnostic run reproduces the expected restore failure; it is not a passing run.
Evidence: `glow-audit-result.txt`, `glow-audit-tested-build.json` and
`port/build/tag-online/checkpoint-glow-audit-1-{export,import}/`.

A new standalone `TCGL0001` body-glow numeric component now captures emitter
progress/orientation, allocation cursor, free/active chains and allocated quad
state. Links use bounded pool-slot IDs; local texture handles, resource/profile
tables, task pointers/callbacks and native padding never come from the packet.
Apply requires equivalent locally constructed tasks/resources and rejects all
invalid input before writing. Task construction/order, undo registration and
inclusion in the enclosing battle archive are not implemented yet.

The component test passes under Linux address/undefined-behavior sanitizers and
as a native Windows executable. It covers 1/4/10/15 actor bindings, full pools,
empty/absent tasks, different native addresses, resource/padding preservation,
cycles/duplicate links, invalid owners/config rows/texture indices, nonfinite
values, reserved bytes, task-count mismatch and truncation. These are component
tests, not native effect-update continuation or a fixed dash restore.

Reproduce with `gcc -std=c99 -Wall -Wextra -Werror
-fsanitize=address,undefined -g port/src/gs/tag_checkpoint_glow.c
port/tests/tag_checkpoint_glow.c -o /tmp/checkpoint-glow-test`, then run the
executable. The Windows test uses the same sources with MinGW. Next integrate
local task construction, restore ordering and atomic undo, then rerun the failing
dash case without weakening its aura/RNG checks.

Evidence: `port/build/checkpoint-probe/companion-standing-result.txt`,
`companion-baseline-ten-result.txt`, `companion-dash-result.txt`,
`companion-dash-small-result.txt`, `speed-audit-result.txt`, `dash-rng-result.txt`,
and `dash-first-continuation-analysis.json`. The diagnostic tool supports explicit
source/receiver frames, rejects missing/incomplete histories, and still reports
random-value differences even when caller sequences match. Its 16 unit tests pass; all 32 checkpoint Python tests pass.
The native changes so far are opt-in fixture/diagnostic changes, not a gameplay fix.

Before any server release, integrate the published combat changes deliberately:
standing/combo guard cancels and safe post-swap transformation knockback. The
latter adds `transformBurstTicks` and `transformBurstPhase` state requiring explicit
checkpoint/rollback coverage. Current server tests do not prove those newer
features; the launcher release remains separate and unchanged.

## Expanded stage/view coverage and automatic effect inventory comparison

Two additional paired Windows source/receiver tests pass using the verified
`23094a41b67cb256` executable from the CPU-policy milestone:

- Four fighters / seven ordinary shots, Free Camera, damaged map objects,
  source lead-in 1,200 and receiver 0; injected failure after aura apply (6).
- Ten fighters / zero ordinary shots at capture, Game Camera, destroyed map
  objects, source lead-in 0 and receiver 1,200; injected failure after roster
  apply (3). This still includes the real charging effect and companion melee.

Both tests require exact seven-group continuation at all 84 scheduled points
through tick 900, forced network delay/rollback, local undo/retry, and comparison
within each pair and across source/receiver roles. Ten fighters still means two
connected processes controlling ten fighters, not ten physical clients.

`tag_checkpoint_effect_audits.py` now checks the read-only parent/sprite/layer
inventories automatically alongside continuation. It validates bounded records,
schema, sample cadence and declared parent/sprite/layer counts, selects the latest
complete replay, rejects missing samples and count-incomplete replays, and reports
the first different tick/record/value. It compares phase-1 observations only; the
receiver's intentionally empty pre-apply inventory is not expected to match.
All four role comparisons match at 30/31/32 and the 84 continuation points (87
samples total) in both new cases and the three prior CPU-policy cases. Five new
Python rejection/comparison tests and the six existing continuation tests pass.
The paired harness invokes this comparison for future effect-audited tail runs.

No native simulation or restore code changed in this milestone. Evidence is in
`port/build/checkpoint-probe/broader-continuation-validation.json`,
`broader-damage-free-result.txt`, `broader-broken-ten-result.txt`, and the ignored
`checkpoint-broader-*` run directories. These cases expand stage/view/history
coverage, not the supported attack families. Next broaden attack/effect coverage
before attempting real buffered catch-up and admission. The launcher is unchanged.

## Longer continuation and private CPU targeting state

The new read-only continuation harness exposed a late omission that the previous
tick-120 endpoint could not show. Before the CPU-state fix, each source/recipient
socket pair stayed internally synchronized, but cross-process source/recipient
comparison first differed at sampled tick 600 (the preceding sampled tick 570
matched). Actor 2 selected target 1 on the older source and target 3 on the fresh
recipient. Facing/look/pose and aura values then differed. The recorded ordinary
RNG, rigid bodies, map objects and projectiles still matched through tick 900.

`TagCpu_Update` owns a separate gameplay clock and xorshift sequence plus per-actor
ready/changed/evaluate/reconsider/previous state and per-actor/candidate threat
stamp/damage. These were outside the prior control section. The fix extends that
section to `TCCTRL02`, explicitly describing these integer lanes. Decoder checks
nonzero private RNG, a bounded clock, decision deadline/index ranges and bounded
threat stamps/damage; inactive entries remain zero. The existing native policy,
scoring and camera algorithms are unchanged. This is the custom retargeting policy,
not a claim to capture all original combat-AI internals.

The owner module exposes guarded capture, validation/undo-registration and apply
phases to the trusted local fixture. Native counter/RNG variables and decision/
threat arrays join the same receiver-local undo journal before any live writes.
They apply only after all member/target identities and registrations validate.
Late-failure undo/retry therefore covers the added private policy state as well.
The outer archive remains `TCBTTL02` with nine checked logical sections; its control
section has a new inner version. Old inner control records are rejected rather than
silently initializing missing CPU history.

`--continue-until 900` retains the original restore/reference checks through tick
120, then observes the supported canonical state at every tick 121..180 and every
30 ticks afterward through 900: 84 sample points, with the endpoint 870 simulation
frames after apply. The seven exact binary groups are fighters, controls (including
CPU policy), rigid debris, map objects, aura, live ordinary projectile sets/held
queues/task-pool order and the complete existing RNG packet. Projectile pool IDs
use the same receiver-local logical map established by restore, not physical
addresses. Every observation checks unchanged RNG before/after capture. The existing
read-only effect inventory also runs at these points.

`TCTAIL01` is an observation stream only, never a game/room restore input. Records
bind build, map, actor count, relative tick and typed section. Payload/file bounds
are four MiB per group and ninety-six MiB per stream. Each record is flushed; the
comparison tool handles complete rollback replays by selecting the latest complete
observation for each tick. It rejects missing groups, truncated/incomplete replays,
wrong types, changed contexts and missing scheduled ticks. A capture marker alone
is not a passing comparison. The paired harness compares source host/guest,
recipient host/guest and each role across source/recipient, byte for byte.

All final Windows cases use mixed charging/melee, existing late-failure undo/retry,
simulated delay and rollback:

- Four fighters / one shot, source idle lead-in 617 and recipient 0: all 84 points
  match through 900. The private CPU clock advances 779 ticks across the observed
  tail; eight private RNG states and actor-2 targets 1/3 are observed and matched.
- Ten prepared fighters / seven shots in Overview, source 617 and recipient 0:
  all 84 points match, with nineteen private RNG states and target changes. This
  is two connected processes with ten fighters, not ten physical connections.
- Four fighters / one shot, source 0 and recipient 617: the reverse-age case also
  matches all 84 points, with nine private RNG states.

Independent effect inventories match at the initial 30/31/32 and all tail samples.
The earlier RNG call traces/values/ending states also match when comparing the
appropriate different absolute source/recipient frames. Native beam/clash checks
88/89/90/99 and the legacy five-section constructor-rollback path pass with the
new continuation mode disabled. The first longer test stopped before tick 900
because its display-frame budget was too short; the harness budget was corrected
for simulation ticks and the final full tests rerun without relaxing requirements.

The expanded control codec passes Windows and Linux ASan/UBSan tests at full
fifteen-actor format capacity, including nonzero synthetic threat histories and
invalid clock/deadline/damage/index rejection. These directed live fights do not
prove nonzero damage-threat restoration in general combat. Archive preflight tests
still reject inconsistent late control/member data before section exposure; encoded
C/Python archives and control packets match byte for byte across platforms. The
continuation sink passes Windows/sanitizer tests, and six analyzer tests cover
ordering, cadence, replay replacement, missing/incomplete data and exact differences.

Private evidence under `port/build/checkpoint-probe/` includes
`continuation-cpu-validation.json`, `continuation-cpu-tested-build.json`,
`continuation-cpu-tested.exe.map` and `battle-continuation-*-result.txt`. The failing
pre-CPU capture/map/build are retained as `continuation-before-cpu-*` plus the
`checkpoint-continuation-base-1` traces and mismatch report. Tail files stay ignored
under `port/build/tag-online/`; no native addresses or opaque memory are imported.

This proves longer sampled continuation of the supported prepared profile. It is
not continuous cross-process equality between every sample, arbitrary combat/history,
a long-session soak or a live join. Broader attack/effect, original AI, resource and
battle-clock coverage, bounded catch-up and room admission remain required before a
playable dedicated-server release. The launcher remains unchanged.

## Earlier member and target-control restoration

`tag_checkpoint_control` adds a bounded numeric `TCCTRL01` section. Each actor row
binds actor/chara/costume/active-member identity and carries that member's +0xA0
neutral-exit counter, selected target, lock-off state, target/unlock button holds,
stick latch/neutral/pending-direction/R3 guard, press attacker and buffered tap
target/lifetime. The audited native neutral handler uses the member counter to
decide whether to advance its idle timeout; opponent/facing helpers use target
selection. This fixes the previously missing inputs rather than suppressing
comparison failures or altering action/camera behavior.

Codec checks include row ordering, actor and member identities, bounded target
indices/sentinels, Boolean states, native held-button saturation, valid pending
stick directions and finite latch lifetimes. Unused rows are zero. Build, stage,
actor count and prepared tick-30 context, length, reserved fields and checksum
must validate before decode output changes. Windows and Linux ASan/UBSan tests
cover full fifteen-actor codec capacity, bounds, truncated/corrupt/wrong-context
input and unchanged rejected outputs; encoded bytes match across platforms.
Fifteen is codec capacity, not a claim about supported room size.

The unified outer archive is now `TCBTTL02`: five enclosing parts and nine logical
sections, with a 184-byte header. Control identities are cross-checked against the
initial roster before any section becomes available. An individually valid last
control section with a different member identity rejects in the actual loader
without exposing any section; a valid retry works. Missing sections cannot fall
back to files in this mode. The earlier five-section core/legacy fixture remains
separate and passing. The prototype's earlier outer version is not accepted as
version two; these are trusted local fixtures, not a released room protocol.

Native control apply first checks every loaded actor/member identity and every
range registration, then writes the explicit counter and targeting arrays. It
requires the existing opt-in checkpoint fixture. Complete local fighter buffers
and the eleven target-control arrays join the same receiver-local undo journal
before changes. Late injected failure therefore restores these fields along with
the preceding supported groups, then retry reapplies the source. Player ownership,
spectator views and local view configuration are not imported.

Verified two-client Windows cases, all with forced delay/rollback and late-failure
undo/retry, on the exact saved final build:

- Four fighters / one shot: source idle lead-in 617, receiver lead-in 0; initial
  actual boundary ticks 647 and 30 respectively. The previous next-frame failure
  no longer occurs. Full supported fighter/world/projectile comparisons and the
  unchanged late RNG packet pass through relative tick 120.
- Ten prepared fighters / seven shots in Overview: source lead-in 617, receiver 0;
  the same continuation and cleanup checks pass. This is two connected processes
  controlling ten fighters, not ten physical connections.
- Four fighters / one shot: source lead-in 0, receiver 617. This also exercises
  restoring counter zero over an older recipient's counter one and its subsequent
  native evolution; the final control-state fingerprint matches.

Initial canonical native control recapture matches exactly. Read-only full-control
fingerprints match source/receiver at ticks 30 and 120; member/target audit rows
match after apply. Independent effect audits match at 30/31/32. RNG call sites,
values and ending states match after comparing the appropriate different absolute
source/receiver diagnostic frames. Source host/guest control and complete archive
bytes match. Control payloads are 320 bytes for four fighters and 704 for ten;
these are fixture sizes, not measured join bandwidth/timing.

Archive rejection tests pass under sanitizers and Windows; C/Python archives are
byte-identical. The corrected final build passes normal native beam/clash checks
88/89/90/99 and the legacy five-section/Free-view constructor rollback fixture.
Private evidence is in `port/build/checkpoint-probe/battle-control-validation.json`,
`battle-control-tested-build.json`, `battle-control-tested.exe.map`, codec outputs
and `battle-control-*-result.txt` logs. The sanitizer caught a four-byte writer-loop
edit during development; it was corrected and all final archive checks rerun.

This closes the specific counter/target divergence for these prepared profiles.
Idle lead-ins and directed melee/charging are not arbitrary combat history. Other
attack/effect families, further logical state and arbitrary battle clocks/resources
still need coverage before bounded catch-up and live admission. No dedicated
server UI or launcher release is included.

## Earlier different-age investigation (resolved above for the prepared profiles)

The fixture can now run actor 2 in native melee action 0x70 while actor 0 charges
in action 0xAF. Source records are checked against an idle recipient, so the
additional melee state is exercised rather than merely requested. This passes
continuation/late RNG through fixture tick 120, with late-failure undo/retry and
forced delay/rollback on both clients. This is a melee wind-up/continuation test,
not general rush, hit-effect, beam or ultimate coverage.

`--history-frames N` adds 0..3600 idle simulation frames before the existing
directed fixture. `--receiver-history-frames N` independently sets the recipient
lead-in. Archive-relative tick 30 remains unchanged; the actual boundary tick is
logged. A 617-frame lead-in captures at battle tick 647. Matching 617/617 source
and receiver histories pass; the final diagnostic build also passes independent
effect audits at 30/31/32 and traced RNG values/callers/ending states. These are
idle lead-ins followed by directed combat, not minutes of arbitrary combat history.

With source lead-in 617 and receiver lead-in 0, both clients match the supported
initial apply, commit, then fail at tick 31 / roster step 1, packet byte 32275.
The first difference is actor 1 action scratch[2] (native +0x3d8): expected 0,
actual 1. Actor 3 also differs in that counter, gameplay camera yaw, flags and look
state. The read-only audit shows two concrete omissions after apply:

- Every active member has +0xA0 = 1 on the source but 0 on the recipient. Native
  `BtlAct_NeutralHandler` gates its timeout on this counter; `BtlAct_Action43`
  increments it. The current gauge/core/action schemas do not restore it.
- Actor 3 has selected target 2 on the source but target 0 on the recipient.
  The `tag_team.c` target array is outside the current checkpoint. Opponent/facing
  helpers use that target, making this an independent missing logical-state input.

This confirms omitted state; it does not establish those are the only remaining
omissions or prove that adding them alone fixes the full continuation. Next work
must explicitly encode/bind/apply relevant member and target-selection runtime,
include it in preflight/undo, and rerun the different-age test without weakening
comparisons. No game behavior was changed to hide the mismatch.

`tag_checkpoint_roster_diff.py` is a read-only analyzer for trusted local fixture
outputs. It identifies changed typed sections and scratch/yaw fields and compares
source/recipient runtime audit rows. It explicitly labels reports as analysis,
not a passing restore. Five tests cover matching packets, field attribution,
truncation/unknown-section rejection and missing/different audit rows.

Private evidence is under `port/build/checkpoint-probe/`:
`battle-history-validation.json`, `battle-history-gap-analysis.json`,
`battle-history-audit-tested-build.json`, `battle-history-audit-tested.exe.map`,
`battle-history-tested-build.json` and the `battle-history-*-result.txt` logs.
At that investigation milestone, the diagnostic build's matching-history and
normal native multiplayer checks passed while the different-age case remained red.
The control-restoration milestone above records its later prepared-profile fix.

## Receiver-local undo across supported apply groups

`tag_checkpoint_undo` is a bounded, process-local memory journal. Pointers and saved
native bytes never enter the archive or cross the network. It requires exclusive
simulation access and stable allocations until commit/abort. The diagnostic uses
a 16 MiB / 8,192-range ceiling. Each registered range is
saved before its first change. Duplicate/contained registration retains the original
baseline; partial overlap, invalid spans or exhausted capacity poison commit and
require rollback. Abort restores ranges in reverse order and verifies all registered
bytes. Commit discards backups. Neither operation changes the checkpoint schema.

The prepared boundary registers shot maps, task/work pools and managers; emitter
and particle pools; charge-parent, sprite and billboard lists; sprite slots, character
effect slots and local resource-key pointers; fighter/gauge/object/motion/node/contact
buffers; ground/attack volumes; rigid debris; map objects/definitions/parts/nodes and
navigation; and aura manager/work/flame/spark pools. The native boundary separately
captures and restores the existing complete RNG packet. It commits only after all
supported initial apply and comparison checks pass. Any reported failure while the
journal is active takes the abort path.

`--battle-undo N` (requiring the unified archive) deliberately aborts once after
1 effects, 2 shots, 3 roster, 4 rigid bodies, 5 map objects or 6 aura. No simulation
tick runs between abort and the retry. Existing resource and constructor-failure
checks inside the effect graph remain active. Both Windows clients pass all six
four-fighter cases with one shot and forced delay/rollback. The final-group abort
restores 926 registered ranges / 1,352,156 bytes. Ten fighters with seven shots in
Overview restore 1,490 ranges / 2,494,028 bytes. Both retry successfully and pass the
supported continuation, late RNG and natural cleanup checks through tick 120.
Independent source/receiver effect audits match at ticks 30/31/32; traced RNG callers,
values and ending states match in every run on both clients.

The journal unit passes Windows and Linux ASan/UBSan tests for retained original
baselines, reverse rollback, byte/range exhaustion, poisoned commit, partial-overlap
and invalid-span rejection, commit and reuse. Archive rejection/round-trip tests
also pass after integration. Private exact-build records, logs and independent
comparisons are `port/build/checkpoint-probe/battle-undo-tested-build.json`,
`battle-undo-tested.exe.map`, `battle-undo-validation.json` and
`battle-undo-*-result.txt`.

This closes failure recovery for the registered supported fixture boundary; it
does not prove every possible native side effect or arbitrary-history battle.
Next validation must broaden attack/effect histories and receiving configurations
before wiring checkpoints into buffered admission. Normal Host/Join and the launcher
remain separate from this opt-in fixture.

## Earlier unified supported-battle input archive

`TCBTTL01` encloses the existing five-section core archive, emitter resource keys,
emitter/particle runtime bundle and charged parent/sprite/billboard graph. Its bounded
header binds build, stage, actor count and the prepared tick-30 boundary. All nested
schemas, records, checksums and lengths validate before eight section views become
available. Cross-section checks bind effects to roster identities, resource keys to
emitter records, parent handles to their owning emitters, and the initial RNG states
together. No native addresses are transferred.

The actual file bridge rejects a malformed late graph without exposing any section,
permits a subsequent valid retry, and cannot fall back to separate files in this mode.
Tests also reject individually valid but inconsistent roster/effect identities and
initial RNG states, with unchanged rejected output views. ASan/UBSan and Windows
codec tests pass; Python, Linux C and Windows C archives match byte for byte.

`--battle-archive` requires the supported charged-effect fixture and combined core.
Both fresh-process receiver input bases deliberately have all eight sidecar paths
absent. Four-fighter/one-shot Game and ten-fighter/seven-shot Overview runs pass;
the source host/guest archives match (2,547,208 and 5,356,444 bytes respectively).
Source/receiver effect audits match at ticks 30, 31 and 32, and traced RNG calls,
values and ending states agree on both clients. The existing supported continuation
checks pass through tick 120. These are local test archives, not measured join
payloads or demonstrated live admission. The old five-section-plus-effect-sidecar
path and normal multiplayer beam/clash behavior remain covered separately.

Private reproducibility evidence for the earlier input milestone is under
`port/build/checkpoint-probe/`: `battle-archive-validation.json`,
`battle-archive-tested.exe.map`, unit packet outputs and the four
`battle-archive-*-result.txt` logs. Input validation alone does not establish native
failure recovery; the later receiver-local undo milestone above adds that coverage
for the registered prepared fixture.

## Charged parent, animated sprite and billboard reconstruction

`tag_checkpoint_charge_graph` describes explicit numeric parent/node/emitter-set
state, sprite object/layer state and billboard numeric runtime. Logical selectors
connect each parent handle to an already reconstructed general emitter or one
of the new children. No native pointers, callbacks, task indices, unclassified
task lanes or texture/cache bindings are imported. Receiver resources are
resolved from the matching actor's loaded set and checked against immutable
local definition/key fingerprints. Sprite layer definitions and task serial IDs
remain local; the constructor supplies them. Unused native fields are preserved
or unsupported nonzero values reject.

The bounded little-endian `TCCHRG01` file binds the build, stage, actor count and
fixture boundary. Outer checksum, typed finite fields, graph closure, exclusive
handle ownership, reserved fields and all nested records validate before exposing
a decoded graph. Format capacity is fifteen parents, thirty-two animated sprites
and sixty billboards; these are codec capacity tests, not concurrent in-game
capacity claims. Linux ASan/UBSan and Windows tests cover round trips, the full
format capacity, every truncated length, trailing/corrupt data, wrong context,
invalid references, invalid late records with recomputed checksum, insufficient
output capacity and unchanged rejected-decode outputs. Linux/Windows packets
match byte for byte.

`--charge-graph` enables only the trusted local directed fixture, requiring live
emitter restoration and the read-only graph audit. Source capture checks the
actual task lists, exact local resource bindings and every child handle. The
source host/guest graphs match byte for byte: 6,388 bytes for one parent, one
five-layer sprite, two billboards and links to two external general emitters.
It is a separate checked effect sidecar, not a live-network packet or a measured
join payload.

Receiving preflight checks all resource identities, emitter-to-parent part
bindings, empty target pools, free slots and local sprite allocation capacity.
Real native constructors create parents/children. Numeric apply then reconnects
all handles and the fighter's kind-1 slot; recapture must exactly match the
source graph. Constructor RNG consumption is undone by restoring the checked
checkpoint RNG. Failure backups are receiver-local only: tasks, work blocks,
list/free state, sprite slots, local sprite-key bindings and RNG are restored.
The fixture rejects a wrong child resource and forces a failure after creating
the first actual sprite before successfully retrying; explicit rollback checks
pass on both clients. Arbitrary nonempty-pool replacement is not implemented.

Final evidence on the checked Windows executable:

- `checkpoint-charge-final-game-1` and `checkpoint-charge-final-game-7`: both
  roles restore from idle/displaced recipients, with identical post-apply audit
  snapshots at ticks 30/31/32 and matching RNG callers, values and ending states.
- `checkpoint-charge-final-ten-7`: the same proof with ten actors and Overview,
  supported actor/world/shot comparisons, late RNG at tick 120, stage cleanup,
  forced input delay and actual rollback. The source secondary pitch animation
  is 129 rather than 126: the native charged action legitimately chooses
  wind-up+3 or wind-up+6. The harness now explicitly accepts those two defined
  directions while still requiring the real wind-up and both decoded layers.
- `checkpoint-charge-final-normal`: normal multi-beam/clash checks 88/89/90/99
  pass on both roles with every checkpoint diagnostic disabled and no reported
  simulation mismatch. Thirteen offline effect-diff tests remain passing.

`port/build/checkpoint-probe/charge-graph-validation.json` independently checks
both roles, graph equality, snapshots, caller/value comparisons, late RNG,
rollback evidence and ordinary gameplay markers against the tested executable.
The earlier ten-actor export stopped only on the old hardcoded upward-pitch
assertion; it was not counted as a passing restore. Source generation and the
new comparisons were not weakened to obtain the final passes.

The historical diagnostic sections below describe the earlier failing stages.
Their gaps are retained as evidence of those milestones, not the current result.

## Charged-effect graph audit and RNG comparison

The next read-only diagnostic now connects the RNG gap to a concrete resource
and task graph, instead of inferring it only from random-call counts.
`--effect-audit` is confined to the directed charged-source local fixture. It
inventories checked task lists at tick 30 before/after apply and at ticks 31/32,
including charge parents, child-handle banks/part indices, sprite resources,
local animation slots and numeric per-layer timing. It writes no task or resource
addresses. Every inventory verifies that RNG capture before and after inspection
matches. Invalid list topology, wrong classes/local slots, resource bounds,
layer definitions or output capacity fail the diagnostic explicitly.

`checkpoint-effect-audit-1` reproduces the same unchanged step-1 failure on both
receivers. At tick 30 each source has one `EftBlastCharge` parent and five child
handles: two supported general emitters, one `EftAnimPart` sprite and two other
handles in effect group 16. The sprite is parent bank 0, absolute part 6,
group 14 relative part 1. Its pack and texture resources match the local set.
It has five layers, each at frame/time 8, advancing to 10 at tick 31. The
receivers have no charge parent or sprite; they do have both restored emitters
and 28 particles, advancing to 34 particles at tick 31 on source and receiver.
Matching particle counts alone are not a full numeric continuation proof.

The offline `tag_checkpoint_effect_diff.py` compares retained RNG events using
the latest rollback branch per frame and the exact executable's link map. RNG
ordinals are per generator/wrapper kind, not global; the parser also requires
a contiguous global event sequence and rejects partial/duplicate records. It
checks graph closure, snapshot totals and animation-layer coverage. Resource
origin keys, rather than local task ordinal alone, identify corresponding
sprites. Unsupported child handles remain explicit rather than silently omitted.
Thirteen unit tests cover these rules, including reordered callers, wrapper
counters, incomplete graphs, bad schemas and ambiguous sprite identities.

Both real-role reports agree: 696 source versus 686 receiver effects-update
calls. The only missing call sites are the two `EftSprAnim_Step` sites, each
called five times. Removing those ten events leaves the same ordered caller
sequence; the ending RNG states differ. Equal values at equal event indices
merely show the shared random stream prefix, not correct assignment to tasks.
The graph therefore identifies the five-layer sprite responsible for this
immediate gap. It does not prove that restoring this sprite alone completes
battle restoration.

The two remaining group-16 handles correspond to the `EftBill_Create` path in
the spawner. Their active billboard tasks and resources have not been validated
by this bounded audit; reports label them unresolved. The charged parent,
sprite state/links and those billboard effects must be accounted for before
claiming complete charged-effect reconstruction, lifetime or cleanup.

Observer check: `checkpoint-effect-noaudit-1` uses the same executable with the
audit disabled. All eight source checkpoint files per role (ordinary shots,
aura, rigid stage bodies, stage objects, roster, emitters, resource keys and the
combined archive) are byte-identical to the audited run. The known failure
still occurs at the same step/byte. `checkpoint-effect-audit-normal` passes
ordinary native beam/clash checks 88/89/90/99 on both clients with delay/rollback
and every checkpoint diagnostic disabled. The Windows build and all thirteen
offline tool tests pass. Evidence summaries are private under
`port/build/checkpoint-probe/effect-audit-validation.json` and the corresponding
host/guest reports. No launcher or normal gameplay behavior was changed.

## Actual receiving-pool emitter boundary

`--emitter-live` requires the checked emitter bundle and enables only the trusted
local receiver experiment. It uses the existing constructor against the actual
empty general-emitter/particle pool, retaining receiver-local resources and task
links. A forced failure after the first constructor must preserve list, tasks,
work, manager, particle storage, output entries and pre-apply RNG byte for byte.
Successful construction is recaptured and compared with every source emitter,
the whole supported particle graph and the full RNG packet. Unlike the previous
private-target probe, successful tasks remain in the receiving battle.

`checkpoint-emitter-live-cached-1` passes that boundary on both receiver roles:
two checked emitters and 28 active particles, from identical source packets.
Both receivers still fail the unchanged combined comparison at step 1, byte
2972 (libc RNG). The harness explicitly returns 2 for this known divergence,
requires the live-pool PASS before accepting it, and does not call it a passing
battle restore. `live-pool-rng-gap.json` records the independently checked
ordered RNG-call comparison for both roles. Source `EftSprAnim_Step` draws twice
per layer; the missing ten calls are the next concrete effect-state gap. Parent
charge task state/handles and sprite lifetimes/cleanup remain unproven.

The first attempt stopped during an unnecessary stock-file fingerprint scan,
before any battle. The successful fixture reused the cache only after resolving
all four stock-volume targets and checking that neither private root has stock
overlays; normal metadata validation remained active. The real imported disc
folder and installed saves were not edited.

The emitter constructor passes Linux ASan/UBSan and Windows unit regressions.
`checkpoint-emitter-live-regression-7` passes the existing ten-fighter/seven-shot
combined checkpoint, stage cleanup and late RNG comparisons on both roles with
forced delay/rollback and constructor failure/retry; emitter transfer is disabled
in this noncharged regression. The all-diagnostics-off native multi-beam/clash
regression is recorded separately. Initial normal-run commands had a missing
beam-fixture flag or an incorrect expected log prefix, not a native mechanics
failure; they are not counted as passing harness runs.

No new room/network importer, admission path, camera behavior or production
settings were added. No launcher release is part of this milestone.

## Combined prepared-state experiment

`tag_checkpoint_roster` stages all actors and contacts before applying any
actor writes. It combines the existing numeric core, action state, flag
history, animation data, decoded node poses and contact rows. The object
section additionally describes transform/matrix caches, collision sphere
history and secondary-motion tables, including the object's logistic-map
noise state. Sphere links are selectors; secondary-motion parent links are
indices checked against the receiver's matching prepared model topology.
Model/resource pointers, padding and unused chain slots are not copied.

`tag_checkpoint_combined` validates a bounded five-section archive, including
every nested trace record, checksums, offsets, build, map and actor count,
before exposing any section. The source harness packages completed traces;
the recipient reads only the single archive with an intentionally nonexistent
sidecar base path. This is a local diagnostic archive, not live capture,
checkpoint transport, a complete battle schema or an admission protocol. Its
tick is the fixture's diagnostic tick, not an authoritative network frame.
Roster preflight is transactional within the actor group; all world sections
are not yet one transactional apply.

The stronger native fixture moves actor zero by (+120, -50) for four actual
frames before restoration. It exposed two omissions hidden by earlier
component-only checks. Initially the pose restored but the object/spheres
retained the receiver's different position; the next BeginFrame read that
position back into the pose. Restoring the object/spheres fixes that snap.
The next comparison reaches an animated node (ID 79), exposing retained
secondary-motion history. Restoring the typed secondary-motion fields fixes that next-frame node
difference; neither perturbation nor serialized node coverage was removed.

Both clients pass all nine checked combined actor/shot/aura states, all ten
stage-object/rigid states and native cleanup in each paired run:
`checkpoint-combined-chains-1` (one shot, Game view) and
`checkpoint-combined-seven-7` (seven mixed/held shots, Overview). Both use
forced delay/rollback, four fighters and map 2 with 20 actively falling pieces
at checkpoint time. The whole runs finish their required synchronization
checks without reported desync. The source host/guest archives are byte
identical; recipients use the host archive without sidecars. The C reader
independently accepts the Python-packaged seven-shot archive. These archive
sizes include nine/ten reference records for the continuation fixture; they
are not a proposed single-checkpoint wire size or a measured joining latency.

Composite sanitizer tests cover 1/4/10/15 actors, receiver-local animation,
node, sphere and secondary-motion links, malformed late actors/contacts,
invalid selectors/parents, nonfinite phases and overlapping destination
buffers without partial writes. Windows composite and archive unit tests
also pass. Archive tests reject malformed late records even after outer
checksums are recomputed, plus duplicate/overlapping sections, wrong context,
truncation and trailing bytes. Existing aura, stage-object, rigid and
ordinary-shot trace-reader sanitizer regressions pass after adding the
single-archive reader path. The standard paired multi-beam/clash regression
also passes with all checkpoint fixture flags disabled (checks 88/89/90/99),
without a reported desync.

Still outside this proof: a fresh arbitrary-history client, all fighter
runtime fields, other model variants and remaining object work, nonordinary
projectile families, other maps/transitions, a complete-frame semantic digest
and bounded live catch-up/admission. Normal Host/Join and launcher builds are
unchanged.

## Ground/contact continuation

`tag_checkpoint_ground` serializes 16 explicit numeric words: current and
previous contact flags, ground position/normal/polygon flags, and the wall
contact polygon's flags and plane. It preserves the native no-ground
`FLT_MAX` height sentinel. It excludes unknown polygon fields and padding,
animation buffers, part boxes and attack volumes; no native pointers enter
this section. The private roster schema is now `TCROST03`.

The receiver binds only the 96-byte tail at work + 0x18020. Roster preflight
stages that tail and rejects missing, overlapping or malformed late-actor
bindings before committing any actors. Synthetic 1/4/10/15-actor tests verify
canonical recapture and preservation of unknown bytes. ASan/UBSan and Windows
unit tests pass, including invalid normals, truncated packets and unsupported
reserved fields.

`tag_checkpoint_ground_engine.py` extracts `BtlColl_UpdateGround` verbatim.
The standalone C fixture supplies controlled flag/stage/water services and
proves restored landing, break-impact damage (1,800 total), water entry and
ring-out decisions match the source. The same controls without restoration
differ. These are tests of the real decision routine with controlled services,
not a claim that all native collision geometry or flag machinery is covered.

Native combined runs `checkpoint-ground-1` and `checkpoint-ground-7` pass on
both clients with Overview view, four fighters, forced delay/rollback and
actively falling stage debris. Before apply, each recipient reports three
numeric ground words differing from the source after the existing four-frame
movement perturbation; the fixture refuses to pass if no difference exists.
All nine supported actor/shot/aura states, ten rigid/stage-object states and
natural cleanup checks pass. Export archives are identical across source
peers, and the C validator independently accepts the Python-packaged archive.
This verifies the newly included ground fields on the prepared timeline; it
still does not prove a full arbitrary-history battle restore.

The model-part/attack-volume step below is now covered. Continue auditing the
remaining fighter/world systems and test substantially different attack history
before complete battle handoff and bounded joining.

## Model collision and active attack geometry

`tag_checkpoint_volumes` captures body/part bounds, each prepared part's sphere
and oriented-box numeric fields, and only the active attack spheres/boxes.
Part count and node/flag metadata must match the receiver's prepared model.
Model/bone/node pointers, immutable part offsets, unknown bytes, five unused
OBB vector-w lanes and inactive attack slots remain receiver-local. The
variable-sized section supports up to 169 prepared parts and 19 simultaneous
attack shapes; empty sections do not serialize unused capacity.

The enclosing `TCROST04` record stores the volume-section size at actor-header
+28. Its preflight includes all mutable part buffers and the attack-work tail,
rejects aliases across actors, and stages geometry before any roster writes.
It restores body bounds within the same object already bound for animation.
This is not a standalone authorization to mutate arbitrary model resources.

ASan/UBSan (fatal on errors) and Windows tests pass at 0/1/7/169 parts and full
attack capacity. Tests extract `ColSphere_TestSphere` and
`ColSphere_ContactObb` verbatim, provide basic vector services, and demonstrate
that restored body and attack shapes hit where the un-restored controls miss.
Late invalid geometry, count/topology mismatches, truncation, overlapping
part/work buffers and missing bindings reject before writes. Unknown bytes,
resource pointers and inactive slots are explicitly checked for preservation.
Composite 1/4/10/15-actor and archive validation tests pass as well.

The native directed fixture uses `BtlObjHit_BuildVolumes` to create a sphere
attack for actor zero and a box attack for actor one at the checkpoint. It
refuses construction failure. Import logs show actor zero's source sphere
count is one while the receiver starts at zero; that model has 22 body parts.
All nine combined states match on both clients in `checkpoint-volumes-1`
(Overview) and `checkpoint-volumes-seven-7` (Game), with four fighters, forced
delay/rollback, active ki blasts and falling debris on map 2. Both attack
counts clear naturally in the next native frame and remain zero at the final
comparison. Existing shot/debris cleanup and session synchronization checks
pass without reported desync. Source archives match byte for byte, and the C
reader independently validates the Python-packaged seven-shot archive.

This covers directed native geometry construction/expiry and selected stock
models on the prepared map. It does not prove every move, giant/custom body
variant, transformation/resource swap, remaining actor/global subsystem or
complete-frame digest. Normal Host/Join and published launcher builds remain
unchanged. The stronger recipient-attack test below is now implemented; further action
families and complete-world admission remain pending. A prepared source melee
phase is covered by the head/neck milestone below.

## Different attack history and delayed RNG verification

`--attack-history` moves the recipient at tick 26, calls
`BtlAct_PrepareAttack(0x70)`, then requests that real native melee action.
Before restore the fixture requires current action 0x70, prepared attack ID
0x70, a valid latched motion and a positive action-frame count. Verified logs
show source action 11 (idle), recipient action 112, motion 77 and action frame
4. An early version only requested the generic handler; that setup omission
was corrected before claiming the fully prepared attack results below.

Early handler-entry testing exposed a retained scripted camera cut: combat
flags D3/D4 were raised again after the source action/flags had restored.
`tag_checkpoint_cut` now carries only explicitly described request, blend,
node-token, timer and flag fields from the cut block. It leaves the user's
view choice, distance preset, full follow-camera state and opaque padding
local. Native ownership/end-function tests cover inactive, running and held
cuts, local preset preservation and malformed data rejection. Active source
cuts still need broader native continuation tests; this is not an internet
camera-jitter diagnosis.

The properly prepared attack passed the initial nine-state window, but failed
at the new tick-120 RNG check. Diagnostic capture at tick 60 showed matching
state/call counts; the later interval isolated libc, with MT, scene and VU
still matching. The first differing calls mapped to
`BtlObjFace_StepBlink` (the two blink draws). Retained blink timing changes
when shared libc draws occur, which then changes later effects' random input.

`tag_checkpoint_blink` restores blink wait/time, current/forced eye frame and
only the two eye-control bits of the object flags. It checks local face
capabilities and retains face pool links, mouth tracks/resources and all
other object flags. It supports absent faces. The roster schema is now
`TCROST06`; face buffers participate in all-actor alias/preflight checks.
Standalone tests extract the native blink routine and use a controlled RNG
service: all 240 subsequent updates match the source's RNG calls/state in
normal, forced and closed-eye cases, while unrestored controls diverge.
ASan/UBSan and Windows unit tests pass, including late invalid blink data and
shared destination face-buffer rejection.

The test-only fighter trace is now `TCRF0002`: ten typed roster records
(ticks 30..38 plus 120) followed by the complete typed tick-120 RNG section.
The archive validates every record and the RNG trailer before exposing input.
Malformed late contacts/RNG reject even with recalculated outer checksums.
The complete file is only a reference archive collected after the source run;
it is not a proposed live join payload or a measured join latency.

`checkpoint-blink-restore-1` and `checkpoint-blink-restore-7` pass on both
clients, in Overview view with four fighters, shots/held queues, falling
stage debris and forced delay/rollback. Ten supported actor states and the
complete tick-120 RNG section match. The existing nine ordinary-shot/aura
states, ten rigid/map-object states and natural cleanup checks also pass.
The one-shot tick-120 diagnostic capture has no differing RNG call counts
or state in the checked source/recipient trace. This closes the observed blink-related
late mismatch for these fixtures, not every whole-battle RNG case.

The final `checkpoint-history-final-7` Game-view run also passes the prepared
attack, all ten supported actor references and the complete late RNG check,
including a forced constructor failure after two tasks were created. Its
rollback checks preserve task/work/list/queue/RNG/output before retry. The
movement-only `checkpoint-history-baseline-1` regression passes the new late
checks, and the ordinary multiplayer multi-beam/clash regression passes with
all checkpoint fixture flags disabled (checks 88/89/90/99), without reported
desync. Final sanitizer/Windows cut, blink, roster and archive units pass.

Still pending: additional source attack phases, other attack and
effect families, complete face/mouth/follow-camera and other actor/global
runtime coverage, resource swaps/custom fighters, complete-frame semantic
verification, actual buffered transfer/admission and the dedicated-server UI,
console, bot, respawn and scoring features. Existing Host/Join and launcher
releases remain unchanged.

## Mid-attack source and head/neck continuation

The new `--source-attack` fixture prepares and requests native melee action
`0x70` on the source at tick 26. At checkpoint tick 30 it requires current and
prepared action 112, a valid normal motion and positive action frame; the
observed source has motion 77 and action frame 4, while the displaced recipient
is idle in action 11. Actor zero retains its natural attack geometry rather than
the fixture's synthetic sphere. This is a distinct test from replacing an
attacking recipient with idle state.

The first run failed at continuation step 5. Head/neck model-part boxes began
to differ by one floating-point bit and later node matrices differed too.
The comparison remained exact. Investigation found omitted head-tracking
offset/direction/height/control fields and object lean/head/neck quaternion
and weight caches. `tag_checkpoint_look` now serializes these 26 numeric words
in a 136-byte `TCLOOK01` record. Native pointers, model resources and local
view preferences remain receiver-local. The enclosing roster is `TCROST07`;
Look participates in staged all-actor preflight before any actor writes.

The standalone test extracts the native `BtlChar_UpdateLookOffset` function.
Restored smoothing matches for 120 updates while an unrestored control differs;
all saved quaternion/weight bits round-trip, resource/view fields stay local,
and invalid floats, control flags, reserved bytes and truncation are rejected.
Linux ASan/UBSan and Windows tests pass. Composite tests still cover
1/4/10/15 actors, with malformed late Look state rejected without partial writes.

`checkpoint-source-look-1` and `checkpoint-source-look-7` pass on both clients
in Game view with four fighters. `checkpoint-source-ten-7` passes in Overview
with ten fighters controlled by two connected clients. These runs include
held-shot queues, active ordinary shots, aura, falling stage debris and forced
delay/rollback. All ten supported actor references through tick 120, complete
late RNG state, nine shot/aura references, ten rigid/map-object references and
natural cleanup match. The ten-fighter run also checks constructor-failure
rollback before successful retry. No reported desync occurs during the required
run. This proves the checked stock melee phase with prepared resources, not
every action family or a fresh client loading a complete arbitrary battle.

The prior recipient-attack fixture also passes as
`checkpoint-look-recipient-7`, including constructor-failure rollback and the
late RNG reference. Ordinary multiplayer multi-beam/clash regression
`checkpoint-look-beam-regression` passes checks 88/89/90/99 on both clients with
all checkpoint fixtures disabled and no reported desync.

## Charged ki runtime and the general-effect boundary

`--source-ki-charge` requests native action `0xAF` without preparing a melee
attack record. The source archive verifies actual wind-up motion `0x7B` and
secondary pitch motion `0x7E`; the recipient starts idle. The first paired
attempt stopped at preflight because the idle recipient lacked a binding for
the source's active secondary layer. It was not a passing continuation test.

The fixture now prepares both receiver-local decoded-motion buffers before
preroll. `PortGame_FindAnimationBuffer` only looks up existing storage; binding
and apply do not allocate it. The standalone animation test starts both
destination layers inactive and restores through separately prepared local
bindings. Missing/undersized storage continues to reject before partial writes.

The typed action packet grows from 224 to 256 bytes (`TCAC0004`), and its
enclosing private roster becomes `TCROST08`. Eight added numeric words cover
the aim vector, shot counter, alternate-hand selector, charged-blast progress
and emission node ID. The existing blast countdown is already in the timer
section. Node IDs and hand flags are validated; floats must be finite. No
resource or task pointers are added.

The real `BtlKiBlast_GetCurrentKind` and `BtlCharApi_GetChargeRate` readers are
extracted for standalone tests across five release clips and charge values
0.1/0.3/0.5/0.9/1.0. Restored results match while unrestored controls differ.
These tests, read-only buffer lookup, codec rejection, inactive animation,
1/4/10/15-actor composite and archive tests pass under Linux ASan/UBSan and on
Windows. Malformed alternate-hand data in the last actor also rejects the
complete actor group without partial writes.

The initial preparation attempt was wired after the fixture's preroll guard,
so its tick-25 call never ran. Moving preparation before that guard fixes the
setup error. `checkpoint-ki-prepared-1` then passes initial apply and the next
supported actor comparison, but fails the ordinary-shot trace at step 1,
byte 2972: the libc RNG word. No comparisons were relaxed. Charged continuation
remains unproven; the seven-shot charged case was not reached because the
one-shot case stopped first. These runs are not passes.

The opt-in RNG trace now dumps at the actual continuation failure.
`checkpoint-ki-rng-1` reproduces the failure with an explicit exit status 2
(`--capture-divergence --rng-trace`). In the completed effects-update phase
of frame 1093, source `EftSprAnim_Step` makes five calls at each of two libc
sites, `EftPtcl_StepPtcls` makes sixteen, and `EftPtcl_Spawn` makes additional
calls across its particle properties; the recipient makes zero at those sites.
These are phase-6 effect updates, not camera updates. Later HUD-phase differences
in this mid-tick dump must not be treated as evidence: the receiver has not yet
reached that phase when it stops. The source's charging initiation routes through
`BtlFx_SpawnHitSparkReq17` into `EftBlastCharge_Start` and emitter children.

Next required coverage is the general emitter/sprite task families, their
parent/child relationships, resource identities and ongoing emitter state.
The particle-pool component below now covers particle values, ordering and the
allocation cursor with a prepared emitter map; it is not yet assembled into the
cross-process archive. Resetting RNG after the fact or
omitting the effects from comparison would conceal this missing state. This
is still a prepared diagnostic archive, not full battle restore or live joining.

The previously passing ten-fighter/seven-shot melee fixture still passes as
`checkpoint-ki-melee-regression-7`, with constructor-failure rollback,
forced network delay, all supported actor references and the late RNG check.
The opposite idle-source/attacking-recipient case also passes as
`checkpoint-ki-idle-regression-7` with the expanded action packet.
Ordinary multiplayer `checkpoint-ki-normal-regression` passes its beam/clash
checks with every checkpoint fixture disabled, without a reported desync.
The independent C archive reader accepts the new Python-packaged charged
source archive; rejection of its structure is not the continuation failure.

## General particle pool component

`tag_checkpoint_particles` describes the existing 500-entry pool and up to
60 prepared emitters. It does not increase those native limits. `TCPART01`
stores the allocation cursor, used count, emitter head/tail/count and each
active particle's 71 numeric words and next/previous indices. The numeric
prefix includes particle flags but ends before native pointers and unused
tail bytes. Free entries have a canonical empty representation instead of
exporting stale native contents. The maximum uncompressed diagnostic packet
is 146,752 bytes; this is not an admission payload or joining-latency estimate.

The native adapter rebinds indices into a receiver-local pool and a prepared
logical emitter map. It validates all active particles are reachable exactly
once, reciprocal links, counts, cursor bounds, finite values and known flag
bits. Cycles, duplicate ownership, foreign pointers and overlapping native
destinations/map/state reject before writes. Manager identity, emitter runtime,
definition/texture pointers and particle tail bytes remain local. Emitter
identity, task ownership and resource compatibility must be established by
the future enclosing task checkpoint, not inferred from this component.

Linux ASan/UBSan and Windows tests use the extracted real allocation, unlink,
free, angle-wrap and particle-step functions. Tests cover 0/1/3/60 emitters,
all 500 entries, cursor wrap, pool exhaustion, deletion/reuse and cleanup.
An already-moving 100-particle fixture restores into a different local pool
with explicitly prepared matching emitter runtime, then matches for 24 native
particle steps, including 100 controlled random spin draws and natural expiry.
That test supplies vector services and a controlled RNG: it is not a claim of
PS2 floating-point equivalence, emitter restoration or rendering coverage.
Malformed late data leaves decoded/native destinations unchanged.

The opt-in `--particle-pool` fixture runs a local round trip at checkpoint
tick 30, then restores the exact original native bytes before simulation
continues. In `checkpoint-particle-pool-live-1`, both source clients pass with
two actual emitters and 28 particles, including repeated rollback execution.
The source runs finish their required synchronization/cleanup checks without
reported desync. Both recipients pass the empty local-pool check (zero emitters
and particles), then reproduce the same known next-frame libc RNG failure.
The overall harness deliberately reports reproduction, not a passing restore.
This confirms missing task creation remains necessary: the pool is not silently
copied into a receiver that lacks its emitter owners.

`checkpoint-particles-ten-regression-7` passes the previous ten-fighter,
seven-shot melee continuation with the pool probe enabled: constructor-failure
rollback, all supported actor references, tick-120 RNG, stage debris and cleanup
remain correct on both clients. The pool happens to be empty in that regression;
the nonempty evidence is the charged-source test above. Ordinary multiplayer
`checkpoint-particles-normal-regression` passes beam/clash checks with all
checkpoint diagnostics disabled and no reported desync. Nothing is published.

## Checked charged-emitter resources

`tag_checkpoint_emitter_resources` adds a resource key for character effect
manager 3 (charged ki), part kind 5. It names actor, character, costume and
part index, plus a fingerprint of the immutable part and two particle
definition blocks. No source pointer, texture upload handle or cache word is
serialized. The key is an asset-consistency check, not authentication; build,
data, room and admission validation belong to the enclosing checkpoint.

The native source probe establishes part identity through the actual charging
parent's handle table; it does not guess from matching asset bytes. It verifies
that the child task's resource pointers are exactly that local part's resources.
The receiving side resolves the same path through its prepared local effect
set and checks definition fingerprints before returning local bindings. This
does not need an emitter to be running and never invokes its constructor.

Standalone Linux ASan/UBSan and Windows tests resolve between different local
sets/definition/texture addresses. Changed definitions, part metadata, actor,
character, fingerprint and invalid group/resource bounds reject without
modifying local assets or output bindings. Texture upload caches remain local.
The portable codec handles 60 keys (including valid shared-resource duplicates)
and rejects malformed/truncated/reserved/oversized batches without changing
decoded output.

In `checkpoint-emitter-resources-live-1`, both source clients identify the two
real charged emitters, pass the nonempty 28-particle round trip, and write
byte-identical 120-byte diagnostic resource-key files. Both fresh recipients
report `IMPORT PASS keys=2 localEmitters=0`: they resolve the keys with their
own loaded character packs despite having no emitter tasks. These are separate
build/map/actor-count-checked diagnostic files; they are not yet a section of
the combined checkpoint archive or a live network resource protocol.

The overall charged fixture still deliberately reproduces the same next-frame
libc RNG mismatch. Resource lookup passing is not emitter reconstruction. Next
is typed emitter runtime and transactional task creation using these bindings,
with constructor RNG consumption accounted for, then parent handle/state and
sprite-animation restoration. None of this is a playable server or release.

With the resource-key diagnostic disabled,
`checkpoint-emres-ten-regression-7` still passes the previous ten-fighter,
seven-shot checkpoint, constructor-failure rollback, late RNG and cleanup
checks on both clients. `checkpoint-emres-normal-regression` passes ordinary
multiplayer beam/clash checks with all checkpoint diagnostics disabled and no
reported desync. Normal Host/Join and the public launcher are unchanged.

## Prepared emitter runtime component

`tag_checkpoint_emitter` adds a 572-byte `TCEMIT01` record containing the checked
resource key and 128 explicit numeric words: position/direction arguments,
size/life, interpolated particle parameters, orientation matrices/vectors,
flags, type, sheet settings, emission/lifetime/delay/linger/key clocks and
angles. It excludes native task/resource pointers, particle links/counts,
padding, unknown lanes and renderer texture caches. The receiver must already
have matching local resource/texture bindings; this component does not call
an emitter constructor or assemble an atomic emitter-plus-pool transaction.

The validator rejects nonfinite values, unknown flags, invalid texture/sheet
indices, mismatched resources and unsafe emission-loop inputs. Initial scope
requires interval at least 1/1024 frame and emission timer no less than -1;
zero-interval burst definitions require separate supported-loop handling.
These checks do not modify normal effect behavior: there is no production
checkpoint importer or live-admission call site.

Linux ASan/UBSan and Windows tests restore both emitter numeric runtime and
an already-moving 100-particle pool into different local addresses with
different prepared definition/texture bindings. Forty extracted native emitter
updates match scheduling, pause/delay/lifetime/stop behavior and death requests,
including 100 controlled random spin draws in the real particle-step routine.
The fixture has zero new births: the spawn callback asserts zero count, key
blending is outside its selected definition, and texture upload/death handling
are observers. This does not prove new-particle spawning, task construction or
teardown, renderer behavior, or PS2 floating-point equivalence. Local textures,
resource pointers and omitted padding stay local; malformed data rejects before
numeric writes. The previous pool tests still pass after extracting their
shared test fixture into a private test header.

`checkpoint-emitter-runtime-live-1` passes opt-in in-game round trips for both
real charged emitters (actor zero, group-part indices 0 and 2) on both source
clients, including rollback execution. Each probe deliberately perturbs interval,
life, emission timer and start delay, applies the typed state, checks canonical
equality and exact full native-work equality, then restores original bytes
before returning. The source runs complete their required synchronization and
cleanup checks. Both recipients still resolve resource keys with zero local
emitters and reproduce the known step-1 libc RNG difference. This is not cold
task restoration or a passing charged battle handoff; no comparison was relaxed.

`checkpoint-emitter-runtime-ten-7` passes the previous ten-fighter/seven-shot
checkpoint with resource/runtime transfer diagnostics disabled: constructor
failure rollback, supported actor references, late RNG and cleanup match on
both clients. `checkpoint-emitter-runtime-normal` passes ordinary multiplayer
beam/clash checks with all checkpoint diagnostics disabled and no reported
desync. This milestone is local only; the public launcher is unchanged.

## Partial cold emitter factory

`tag_checkpoint_emitter_restore` reconstructs checked emitters in an empty,
prepared 60-task/500-particle pool. All resource keys, numeric state, particle
graph, local spans and the RNG packet are checked before construction. It uses
receiver-local resources and actual `EftPtcl_Create`, then applies numeric
runtime and the particle graph and reinstates the complete RNG. Active order
follows the descriptions; the caller gets the new local task map only after
success. Constructor/apply failure restores the exact local list, task/work
arrays, particle pool, manager, RNG and output map. Its backups contain local
addresses only; no sender task memory is imported. Optional failure diagnostics
and fault injection are trusted local controls, never checkpoint input.

Linux ASan/UBSan and Windows tests use the real task insertion/removal routines
with an observed emitter constructor and real particle cleanup. They restore
two emitters and seven particles using different local resources and a
nontrivial free order (slots 17 and 24). Failure before/after construction and
during final RNG replacement leaves the target/output unchanged. Bad late
resources, bad RNG, malformed particle counts, nonempty targets and overlapping
input/output are rejected before constructors.

`checkpoint-emitter-ctor-live-final-1` additionally runs the actual game
constructor in a private target on both native source clients: two charged
emitters (parts 0 and 2) plus 28 particles reproduce their canonical runtime and
pool graph. It proves failure after one real constructor, exact rollback and
full RNG preservation; the successful private tasks are then killed and the
original live globals/RNG reinstated. The test does not update or render the
constructed tasks. The source battle completes synchronization and cleanup.
An initial diagnostic failure was an invalid fixture free list: a mixed-address-
space conditional compiled an eight-byte pointer store over a native four-byte
work pointer. Explicit assignments fix the initializer; generated LLVM now
contains four-byte stores, and the live fixture requires proof that failure
injection actually reaches one constructor rather than rejecting early.

Both fresh recipient processes still have zero general emitters, resolve the
resource keys, and reproduce the known step-1 libc RNG difference at byte 2972.
The harness explicitly reports this as a failing charged restore. The private
constructor probe is not a cross-process task import, complete effect
continuation, fresh-client joining, or a release. Source task-header/free-list
history, charging-parent handles/state and sprite-animation tasks remain
outside this component. The checked transfer experiment below covers the next
private-pool boundary; receiving live-pool apply, task-history coverage,
parent/sprite reconstruction and complete-frame continuation remain pending.

`checkpoint-emitter-ctor-ten-7` also passes the existing ten-fighter,
seven-shot melee checkpoint on both clients with constructor fault recovery,
forced rollback, actor/late-RNG comparisons and cleanup. The new private emitter
constructor diagnostic is disabled in that regression.
`checkpoint-emitter-ctor-normal` passes ordinary beam/clash multiplayer checks
88/89/90/99 on both clients with all checkpoint diagnostics disabled and no
reported desync. This factory milestone is local only; nothing is published.

## Checked emitter-bundle transfer

`tag_checkpoint_emitter_bundle` assembles bounded `TCEBND01` data: checked
resource keys and numeric emitter records, the general-particle graph, and the
full RNG packet. Its header binds build identity, stage, actor count and the
fixture boundary (tick 30). A whole-packet corruption checksum and all nested
validators run before publishing the decoded output. No addresses, native task
headers/free-list history, parent handles or sprite state are serialized. The
separate file bridge is an opt-in trusted diagnostic, not room transport or an
authenticated network importer; the tick is not a network admission frame.

Linux ASan/UBSan and Windows codec tests agree byte for byte. They cover zero
and sixty emitters, a two-emitter/seven-particle graph, every truncated length,
trailing data, insufficient output capacity, all context fields, corruption and
malformed late emitter/particle/RNG records with a recomputed outer checksum.
Rejected decodes leave the output untouched. These are format capacity tests,
not evidence of sixty live emitters or a server soak.

`checkpoint-emitter-bundle-live-1` exports byte-identical 149,792-byte packets
from both native source clients (two real charged emitters, 28 particles).
Both fresh receiving processes decode the host packet, resolve their own effect
resources, run real constructors in their private pools and match the source
numeric runtime, particle graph and full RNG. Failure after the first real
constructor restores each receiver's original pool, output and local RNG,
including when that RNG differs from the packet. Successful private tasks are
then destroyed, the original live globals and RNG reinstated, and no private
list is attached to the battle or advanced/rendered.

This is cross-process effect-data reconstruction in a private target, not live
battle task restoration. The receiving live pool remains empty. Both imports
still reproduce the known step-1 libc RNG mismatch at byte 2972, and the harness
explicitly exits as a failing full restore. It requires the private import pass
before accepting that expected failure. The remaining next step is source
task-history coverage and transactional application to the receiving live pool,
then charging-parent/sprite reconstruction and complete-frame continuation.
`checkpoint-emitter-bundle-ten-7` passes the existing ten-fighter/seven-shot
checkpoint on both clients, including fault recovery, forced rollback, actor
references, late RNG and cleanup, with bundle transfer disabled.
`checkpoint-emitter-bundle-normal` passes ordinary multiplayer beam/clash checks
88/89/90/99 on both clients with all checkpoint diagnostics disabled and no
reported desync. No live join or launcher release is claimed.

## Proven pieces

- Recipe rebuild experiments reproduce current mixed-part, effects and charging
  aura fixtures. An older saved model differs from a fresh rebuild, so the exact
  finished-file fallback remains necessary. Recipe transfer is not wired into
  normal Host/Join yet; its existing flow is unchanged.
- `tag_live_join` is an unconnected admission policy. It checks content hashes,
  connection tickets, room epochs, bounded replay, digest verification and
  future admission. Spectators cannot produce player inputs. Sanitizer tests
  pass, including edited-character rejoin rejection of stale content.
- The original raw-memory auditing hook is diagnostic capture only; that hook
  cannot restore captures or accept network memory. Existing rollback
  stacks/registers are not a portable checkpoint. The typed component restore
  described above is separate from this raw-memory audit.
- The first explicit portable section, `tag_checkpoint_rng`, encodes MT19937,
  libc, VU0-register and effects-scene generator state as 2,528 bytes of fixed
  little-endian integers. It is not wired into rooms or a full battle restore.
  Linux sanitizer and Windows tests reproduce 1,300 subsequent draws from each
  of the game's actual MT/libc implementations, including multiple MT refills.
  All truncated inputs and tested invalid fields leave the output unchanged.
  Windows and Linux produce the same canonical test packet; RNG packets
  extracted from both real frame-600 captures also match and pass the codec.
- `tag_live_history` adds isolated, fixed-capacity input storage for the future
  checkpoint path: 600 frames, ten 18-byte player rows, batches of at most 16
  frames. Tests cover ring wrap, stale epochs, truncated output buffers,
  expiration/retry with `tag_live_join`, and 64-bit frame exhaustion. Linux
  sanitizer and Windows tests pass. The two-hour frame-counter loop is a storage
  unit test, not a live server soak. Existing room history is unchanged. Roster
  events and checkpoint loading are not implemented by this input-only module.
- `tag_checkpoint_fighter` adds a 648-byte, pointer-free numeric core component:
  current/previous movement poses (excluding opaque tails), gameplay camera yaw,
  action IDs/request/queue/frame counters, animation selection IDs, charge and
  defense timers, freeze timers, and the active member's gauges. It is not a
  complete actor snapshot: action scratch, animation objects, actor flags,
  contacts, task links and other state remain outside this first component.
  Wrong actor/resource/member bindings and basic invalid action/pose data are
  rejected before application. No room accepts these bytes from the network;
  complete contextual validation is still required for future admission.

  Linux sanitizer and Windows tests pass with synthetic and real captured
  fighter records. The canonical host/guest/Linux/Windows core sample matches
  byte for byte. Windows field-layout checks use `port_compat.h`, as the game
  does, to preserve its 64-bit `long` types on Windows.

  The diagnostic-only `BT3_CHECKPOINT_FIGHTER_TEST=<frame>` probe is now tested
  in-game. It captures/encodes/decodes a core, mutates selected numeric fields,
  restores them, then compares the entire original fighter and gauge buffers.
  No simulation step occurs between mutation and restore. Original local
  backups are restored even if the diagnostic fails; no foreign native memory
  is imported. Native pointer/visual cut-camera fields are untouched by the
  core application. Separate paired changing-input and beam/clash runs passed
  all actor probes, continued through forced rollback and reported no desync.
  This is an in-place component test, not cross-process or full-frame restore.
- `tag_checkpoint_motion` now validates a bounded, pointer-free decoded-motion
  section: relative track offsets, quaternion keys, finite translations,
  monotonic key times and referenced hit volumes. Encoding trims unused buffer
  tails to the validated extent; malformed input does not mutate its output.
  Synthetic translation/rotation cases, truncation/offset failures and 20,000
  deterministic malformed-data mutations pass under sanitizers. This is not a
  claim of exhaustive packet fuzzing. Four captured host/guest clips pass
  relocation round trips (5,408 and 10,008 bytes per clip); Windows tests pass.
- `tag_checkpoint_animation` carries two decoded layers, cursor/clip/length
  metadata, manual/playback/blend clocks, and hit-event state. It reconstructs
  pointers from receiver-local bindings rather than sending native addresses.
  Wrong model identities, bad modes/cursors, insufficient destination space and
  malformed/truncated packets are rejected before either layer is applied.
  Synthetic two-layer and captured-client reconstruction tests pass on Linux
  with sanitizers and on Windows. Observed captured packets are 5,928/10,528
  bytes; those are component sizes, not full-checkpoint transfer estimates.

  The in-game animation probe passed for every fighter on both clients in the
  changing-input and four-fighter beam/clash runs, which continued without a
  reported desync. The probe reconstructs into different local scratch buffers,
  compares all object bytes except the deliberately rebound pointers, verifies
  canonical re-encoding, then reinstates original pointers BEFORE simulation
  advances. Thus it proves component reconstruction, not gameplay continuation
  using the newly bound buffers or joining from a complete frame.

  Embedded model clips (IDs >= 0x19E) remain unsupported by the diagnostic
  bridge until their actual resource bounds can be resolved. The generic motion
  section still requires valid caller-provided bounds. Actor node/blend poses,
  flags, action scratch, contacts and the remaining task/world state are not
  captured by this animation-player component. No room imports these packets.
- `tag_checkpoint_pose` carries numeric node world/parent matrices, local
  position/rotation, blend-start position/rotation and previous position. Nodes
  bind by sorted ID into the receiver's prepared model. Native pool links,
  visibility flags, active bytes and node-table pointers are not transferred.
  All node IDs, destination sizes and finite numeric values are checked before
  any node is written. The enclosing checkpoint must still verify exact model
  resources; matching IDs alone do not establish resource compatibility.

  Linux sanitizer and Windows tests cover reconstruction at different addresses,
  topology mismatch, truncated packets, nonfinite values and failure without
  partial application. The local diagnostic enumerates the actual object SList
  and cross-checks IDs against the lookup table: the partial BObj header's
  provisional table extent includes unrelated data and cannot be scanned as an
  array of node pointers. A regression test includes that unrelated tail, an
  unsorted node list, duplicate IDs and a cyclic list.

  In-game component round trips passed on both clients for all actors in a
  changing-input 1v1 (66/62 nodes) and four-fighter beam/clash run (63 nodes per
  actor). The latter completed through 212 rollbacks per client without a
  reported desync; existing numeric-core and animation checks also passed.
  Private logs: `checkpoint-poses-live` and `checkpoint-poses-beams` under
  `port/build/tag-online/`.

  This remains a numeric component, not complete actor restoration. The opt-in
  probe restores original local nodes before simulation advances; task links,
  node visibility state, secondary chains, face state and action scratch still
  need separate treatment. No normal lobby accepts pose packets.
- `tag_checkpoint_action` adds a 224-byte numeric attack-runtime component:
  latched and queued attack parameters (including both follow-up entries),
  attack pitch, action-hold state and selected attack ID. Native attack padding
  is excluded. The prepared actor/member/resource identity and already-restored
  current action must match before application. Nonfinite float parameters,
  malformed fields and truncated packets are rejected without partial writes.
  Version two also includes the explicitly used numeric scratch lanes from the
  action handlers: five integer flag/counter words, the scalar float at work[6],
  and two Vec4s at work[12] and work[16]. The six unclassified slots must be zero
  at capture; restoration zeros those slots rather than importing opaque bytes.
  Nonfinite scalar/vector data is rejected atomically. This is still not every
  action timer, contact, effect handle or complete actor state.
  Version three adds twelve integer countdown/counter lanes updated in
  `btl_char_action.c`: offsets D48, D88, DE4, E40, E50, FE0, FE4, FE8, FF0,
  FF8, FFC and 132C. The last is the 0..29 second-tick accumulator; values of 30
  or more are rejected atomically both on decode and application. Tests assert
  these offsets against the actual BtlActChr header and mutate every lane before
  reconstruction. Other opaque intervals and runtime fields remain excluded.
  The expanded timer bridge passed the paired forced-delay beam/clash and
  ten-active-fighter runs together with the earlier component probes on both
  clients, without a reported desync. The beam run completed 212 rollbacks per
  client. Private logs: `checkpoint-timers-beams` and `checkpoint-timers-ten`.
  These remain in-place component tests, not full-frame/new-client restoration.

  Linux sanitizer and Windows tests pass with synthetic and four captured
  fighter records, including restoration at different addresses while retaining
  receiver-local padding, links and visual camera data. The disabled and
  absent-fighter diagnostic paths also pass without accessing game memory.
  Scratch tests include nonzero scalar/vector/counter values, an invalid final
  vector component and unexpected data in an unclassified slot. The four older
  captured fighter records have zero scratch; they do not prove every action's
  scratch usage. The scratch codec is not an invitation to copy unknown native
  work blocks into a network checkpoint.
  The version-two scratch bridge subsequently passed all actor component
  checks on both clients in forced-delay beam/clash and ten-active-fighter
  runs. Each continued without a reported desync; the beam run completed 212
  rollbacks per client. Private logs: `checkpoint-scratch-beams` and
  `checkpoint-scratch-ten`. Synthetic tests provide the explicit nonzero-vector
  coverage; these live runs are not exhaustive coverage of all action handlers.
  Paired live 1v1 and four-fighter beam/clash component tests passed on both
  clients with forced delay and no reported desync (212 rollbacks per client in
  the beam run). Private logs: `checkpoint-attacks-live` and
  `checkpoint-attacks-beams`.
- `tag_checkpoint_flags` adds a 519-byte numeric flag component: the frame stage,
  four held/pulse/previous bit arrays, all 317 writer-stage stamps, 64 per-frame
  bits and the one known clash-once bit. The unclassified remainder of once-bit
  storage stays local. Stage/stamp values above the currently implemented 12
  stages and invalid boolean/identity fields are rejected before writing.

  Synthetic and captured-record tests pass on Linux with sanitizers and on
  Windows. After reconstruction they continue the engine's real flag-promotion,
  raising and clearing functions, checking current/previous/rising-edge behavior
  for every flag through subsequent frame stages. The Windows standalone test
  uses a verbatim extraction of the flag-only functions, excluding unrelated
  lock-on functions with full-game dependencies. Both native live 1v1 and
  four-fighter beam/clash tests also passed every actor on both clients, together
  with prior core/animation/pose/attack checks, and reported no desync through
  forced rollback. Private logs: `checkpoint-flags-live` and
  `checkpoint-flags-beams`.

  Both new in-game probes are opt-in, in-place round trips: they mutate numeric
  fields, reconstruct and compare, then reinstate original local backups before
  simulation continues. They do not prove cross-process/full-frame restoration
  or a newcomer joining from a checkpoint. Normal Host/Join is unchanged.

  A further paired changing-input run with ten active fighters (two player
  connections and eight CPUs) passed every actor's core, animation, node-pose,
  attack and combat-flag probe on both clients, then continued under forced
  delay without a reported desync. This checks the ten-fighter binding range,
  not ten connected humans, live admission, FFA server semantics or a long soak.
  Private logs: `checkpoint-ten-fighter-components`.
- `tag_checkpoint_contacts` now captures the numeric victim mask for every
  prepared fighter slot. Its explicit little-endian format is a 16-byte header
  plus four bytes per slot (76 bytes for all 15 native slots). Capture/decode
  reject masks outside the declared slot range. Apply validates all masks,
  destination capacity and the matching prepared slot count before writing.
  Roster/epoch identity still belongs to the future enclosing checkpoint.

  Linux sanitizer and Windows tests use verbatim extracted native
  TagContact_Clear/Record/Has functions, not test replacements. They cover
  nonzero contact patterns for all slot pairs, different-address reconstruction,
  query behavior after restore, capacities 1/10/15, invalid masks/counts/sizes,
  truncation, atomic failure and disabled/absent-buffer diagnostic guards.
  `port/tests/tag_checkpoint_contacts_engine.py` extracts the exact standalone
  functions from `eft_det_a.c` for reproducible tests without linking the whole
  collision module.

  The opt-in native bridge passed in the paired forced-delay beam/clash and
  ten-active-fighter runs on both clients, alongside every prior actor component
  check. Both continued without a reported desync; the beam case completed 212
  rollbacks per client. Private logs: `checkpoint-contacts-beams` and
  `checkpoint-contacts-ten`. The bridge deliberately overwrites its local rows
  before restoring and comparing them, so an empty contact table is also a
  meaningful round trip. It restores original local backups before simulation
  advances. These tests do not prove full collision-volume/task restoration or
  a new client resuming from a whole battle checkpoint.
- `tag_checkpoint_disc_queue` now represents held-shot queue topology using
  task/node IDs, flags, owner heads/tails and the allocation cursor. The native
  adapter resolves those IDs through a prepared local task map; resource/model
  data and native addresses are not transferred. It checks the entire graph,
  owner bindings, cycles, orphan nodes and duplicate/aliased tasks before writing
  any native link. The current native bounds are 15 owners and 150 nodes; its
  maximum packet is 1,952 bytes. Enclosing roster/task identity checks and
  creation of those prepared tasks remain separate work.

  Linux sanitizer and Windows tests reconstruct into different manager/task
  addresses and physical task slots. They continue the verbatim native
  EftDisc_Throw/PushHeld/PopHeld/Unlink/AllocNode algorithms: both queues release
  the same shots, skip automatic/already-thrown entries, clean up out of order,
  allocate the same next node, wrap the cursor and handle full pool exhaustion.
  Flight/task construction is explicitly outside these standalone tests; the
  fallback constructor is only an observer and must not run in the release
  continuation case. Disabled/invalid codec-buffer guards also pass.

  A directed native game fixture creates four real held projectiles and
  round-trips their nonempty queues. It runs in case 99's simulation tick,
  including resimulation, rather than injecting constructors from a non-resim
  diagnostic hook. Both clients passed this fixture under forced delay and
  subsequently remained synchronized. The beam/clash regression also passed
  all prior component probes and queue checks through 212 rollbacks per client.
  Private logs: `checkpoint-disc-queue-fixture` and `checkpoint-disc-queue-beams`.
  The native probe restores original local queue bytes before returning. Its
  generated IR was checked for the intended 32-bit task/work layouts and the
  1,921-byte native queue tail; an early pre-rewrite array-size assertion was
  replaced with a post-rewrite runtime layout check.

  This proves queue serialization/rebinding and queue-algorithm continuation,
  not transferred projectile flight state, full task recreation or new-client
  battle continuation. Normal games do not run either diagnostic fixture.
- `tag_checkpoint_disc` now provides a 340-byte ordinary-disc numeric section:
  task feedback/state (excluding task index and native links), flight arguments,
  known numeric ki-attack parameters, position/direction history, growth/fade/
  lifetime clocks, spin/rotation and disc flags. Source/emitter pointers,
  native task/model/texture links, render caches and unused attack padding are
  not transferred. Technique pieces (kinds 2/4), nonfinite values, bad ordinary
  kinds and mismatched prepared owner/kind/resource bindings are rejected
  before writes. Enclosing resource/roster validation and complete gameplay
  bounds are still needed before any network import.

  Windows and Linux sanitizer tests pass, including kinds 0/1/3 round trips,
  reconstruction into different byte buffers, receiver-local pointer/resource/
  padding preservation, invalid state and all truncated packet lengths. These
  tests check the numeric attack lane endpoints against FxHitArg2. Disabled and
  absent-task bridge guards also pass.

  The first actual flight continuation fixture now passes. Case 100 creates an
  ordinary kind-1 task through EftDisc_Create, calls its real update four times,
  creates a distinct native task/work allocation with independently prepared
  common resources, serializes/decodes/applies the saved numeric state, then
  compares both after each of eight additional EftDisc_Update calls. Both reach
  age 12. It runs in the deterministic simulation tick, including resimulation,
  and marks the fixture shots for normal cleanup afterward. Both network
  clients passed this local test under forced delay; the paired run and the
  beam/clash regression completed without reported desync. The beam run
  completed 212 rollbacks per client. Private logs:
  `checkpoint-disc-flight-fixture` and `checkpoint-disc-flight-beams`.

  Scope matters: these are eight projectile-update calls with the surrounding
  fighter/world context held fixed, not eight complete battle frames. Each
  client in that first test runs its own local reconstruction. This is not complete flight/collision/render testing,
  a full effect-task snapshot, all projectile families, or a fresh-client battle
  restore. The test uses standard common resource 0x239; custom bindings and
  technique emitters are unproven. Constructors consume RNG and have other
  side effects, so restoring the final world RNG/task graph correctly remains
  an enclosing-checkpoint requirement. Nothing is wired into live joining.

  A subsequent trusted-file test now crosses the process boundary. The source
  pair exits after writing nine bounded numeric snapshots (3,092 bytes total,
  ages 4 through 12). A fresh pair independently creates local tasks/resources;
  both consume the earlier host's trace and reproduce all nine snapshots byte
  for byte. `checkpoint-disc-processes` passed with neutral network input and
  zero rollback; `checkpoint-disc-processes-rollback` passed with changing
  network rows and actual rollback on all four clients across both phases.
  Fighter controls and arena placement remain explicitly scripted and neutral.
  The comparison still performs eight updates inside one battle tick. It does
  not restore the surrounding battle, transfer a checkpoint through a room, or
  admit a new player. Native task lists, other projectile families, stage state
  and full-world synchronization remain outstanding.

  The diagnostic trace loader validates the complete nine-record envelope,
  build identity, fixed resource/owner/kind/age context and every numeric packet
  before application is possible. Wrong build/context, malformed final records,
  truncation and trailing data are rejected; a failed load clears any previous
  import. Linux sanitizer and Windows loader tests pass. This is an opt-in,
  trusted local fixture, not a production network importer.

  Case 101 extends this to actual battle frames. The source creates its shot
  at tick 26; fresh recipient processes create theirs at tick 30 and apply the
  earlier host's age-4 state. The ordinary battle scheduler, hit-feedback and
  post-update passes then run between comparisons through tick 38. All nine
  snapshots match on both fresh clients in `checkpoint-disc-battle-frames`,
  including re-execution under rollback. Both paired phases completed without
  reported desync, and the source pair's exported traces were byte-identical.
  This fixture keeps fighters neutral in a fixed arena and does not prove an
  actual hit, rendering equivalence, a transferred surrounding world, or live
  admission. Its context marker rejects mixing single-tick and battle-frame
  traces. Native fixture handles live in rollback memory; diagnostic trace
  bookkeeping permits repeated steps after rewind.

  `checkpoint-disc-battle-expiry` additionally lets the source and restored
  shots expire naturally at age 90 (tick 116). Both fresh recipients passed:
  the shot was absent from the active list, appeared exactly once on the free
  list, had no owner-queue references, and its work block was cleared by the
  normal Term callback. The fixture does not kill the shot to force this
  outcome. The source pair passed the same checks. Both phases completed with
  actual rollback and no reported desync. This covers the tested ordinary
  shot's scheduler/expiry/queue cleanup; it does not restore an entire task
  pool, prove arbitrary combat hits, or preserve the surrounding world's RNG
  across resource construction.

  Reproduce the two-phase fixture with `port/tests/tag_checkpoint_disc_processes.py`
  using `--exe`, `--data`, `--battle-frames --lag --scripted-network-input`.
  The runner requires positive rollback counts on each client in each phase,
  as well as all snapshot/expiry markers and the existing room completion checks.

- `tag_checkpoint_disc_set` combines a nonempty ordinary-shot set with its
  held-shot queue. Logical shot IDs are shared by both sections; native task
  addresses and physical task slots stay local. Validation checks the complete
  queue graph, task count, queued owner/kind consistency, automatic/thrown node
  flags and every numeric shot packet. All prepared shot bindings are checked
  for identity, size and overlapping destinations before any shot is applied.
  Native queue preflight is read-only and runs before the combined fixture
  applies either component. The ordinary queue application's behavior is
  unchanged.

  Linux sanitizer and Windows tests pass for reversed target bindings, bad
  final bindings/packets, owner and queue-kind mismatches, truncation, padding
  preservation, unqueued kind-3 shots and 150-shot codec capacity. That last
  result is a codec test, not a native 150-projectile battle or a new player
  limit. The existing native queue continuation suite still passes, including
  release selection/skip order, cleanup, allocation wrap and exhaustion.

  Case 102 now passes the complete fresh-process integration fixture
  (`checkpoint-disc-group-air`). The source pair writes a 33,472-byte trusted
  trace: ten 3,344-byte shot/queue snapshots plus the build/context envelope.
  Both source processes exit before a fresh pair imports the earlier host's
  file. Receivers construct the four shots in reverse logical order, preflight
  the queue and shot bindings, then apply the initial held-shot checkpoint.
  Native EftDisc_Throw selects logical shots 0 and 2 for owner 0, skipping
  automatic shot 1, and selects shot 3 for owner 1. All ten snapshots match
  byte for byte, including the initial checkpoint, immediate release and eight
  subsequent normal battle frames. Source paired traces are byte-identical.

  All four shots then expire naturally at age 90. On each client the four tasks
  leave the active list, occur exactly once each on the free list, leave no
  owner-queue references and have their work cleared. Both paired phases
  completed with actual rollback and no reported desync. The regular component
  probes also passed with the four-shot queue present. This fixture starts with
  held shots and releases them at the checkpoint tick; the previous single-shot
  fixture separately covers importing an already advanced flying shot. It
  does not prove transferring an arbitrary mixed battle. Early source-only
  attempts failed because of invalid directed spawn positions; the final
  fixture keeps the released held shots above ground using negative Y (+Y
  points down), without disabling collisions or changing gameplay code.
  The separate existing four-fighter multi-beam/clash regression also passed
  with the group fixture disabled (`checkpoint-disc-group-beams`), all earlier
  component probes passing, 212 rollbacks on each client and no reported desync.

  That initial integration required prepared tasks/resources and a nonempty set.
  At that milestone empty shot sets, arbitrary task creation/removal, other projectile families,
  parent task trees and stage restoration remain enclosing-checkpoint work.
  The next milestone below covers the prepared flat disc pool's ordering and
  RNG restoration. Nothing is connected to live joining.

- `tag_checkpoint_task_pool` now encodes a flat pool's active and free-list order
  as local-map IDs. The 150-slot topology packet is 632 bytes. It validates a
  complete permutation and active/free partition, then binds links to prepared
  receiver-local tasks while preserving list ownership, work pointers, physical
  slot indices, classes and resources. The native adapter rejects invalid
  membership, duplicates, cycles, foreign task pointers and child lists before
  applying links. It requires the same prepared active set; it does not itself
  create/delete tasks or reconstruct parent/child trees.

  Linux sanitizer and Windows tests pass for different physical slot bindings,
  reversed active/free orders, malformed graphs without partial writes and
  native empty/full partitions. The diagnostic RNG bridge restores the actual
  MT array/index, libc state, VU0 float-generator state and effects-scene state
  from the existing validated RNG section. Invalid packets and null bindings
  fail before writes. No native pointer or process memory is read from a file.

  The fresh-process case-102 fixture passes with `--pool --lag`
  (`checkpoint-disc-pool-rng`). Receivers deliberately draw 17 values from each
  generator before construction, construct shots in reverse logical order,
  and reverse the free list. After preparing resources they restore the
  source's task order, queue, shot state and post-construction RNG state. All
  ten pool/RNG snapshots match the earlier host's trace, alongside all ten
  existing four-shot/queue snapshots over eight normal battle frames.

  At the final snapshot each process makes one additional real EftDisc_Create
  allocation. Its logical slot matches the saved free-list head; the test
  confirms this constructor advanced libc RNG, then compares 16 actual draws
  each from MT, libc, Rand_Float01 and BtlScene_Rand with the source process.
  It kills the diagnostic task through the normal Term path and restores and
  rechecks pool order, queue/cursor and RNG before simulation continues. Both
  original and fresh paired runs completed with actual rollback and no reported
  desync; all four battle shots expired and cleaned up normally afterward.
  The separate multi-beam/clash regression passed with the pool importer off
  (`checkpoint-disc-pool-rng-beams`), including earlier component probes and
  212 rollbacks per client, with no reported desync.

  The trusted-file fixture uses a 31,892-byte `.pool` companion containing ten
  pool/RNG records and the future-allocation/draw reference. Its source pair's
  files were byte-identical, as were the existing shot traces. Build/context,
  every record and the allocation reference are validated before construction;
  malformed final records, truncation, trailing bytes and stale import reuse
  are tested under sanitizers and on Windows. These two diagnostic files are
  not an atomic production checkpoint envelope, room transfer or admission.

  Proven scope remains four prepared ordinary shots and one flat 150-slot disc
  list in a scripted arena. Free-slot residual work bytes, arbitrary active-set
  reconstruction, other effect families, parent/root manager state, resource
  allocator side effects, fighters/stage state and complete battle restoration
  are not covered. Empty pool topology is tested; empty shot-set support and
  cold construction are addressed by the next milestone. Normal Host/Join and
  the launcher remain unchanged.

- Ordinary-shot and queue codecs now accept empty sections, including a null
  task map for zero shots. Nonempty queue nodes cannot reference an empty set.
  Linux sanitizer and Windows tests cover empty encode/decode/capture/apply
  alongside the prior full-capacity, queue release and malformed-data checks.

  `TagCheckpointDiscRestore` adds an experimental cold construction path for an
  empty destination disc list. It takes the decoded shot description, task-pool
  topology and RNG section, prepares EftDiscArg values from each shot's numeric
  arguments, invokes EftDisc_Create, then applies numeric state, queue links,
  task order and RNG. The receiver does not choose an authored count or shot
  recipe. Preflight checks the complete sections, roster, kind-specific common
  model keys (0x239 versus 0x23B), local texture counts and bounded constructor
  values before allocation. Kinds 0/1/3 are supported; technique pieces are not.
  Same-process failure backups cover task headers/work, list, queue and RNG;
  those opaque local backups are never part of a portable checkpoint.

  Constructor preflight and variable-count trace-loader tests pass under Linux
  sanitizers and on Windows. Bad resources, texture/owner bindings, constructor
  values, pool membership, RNG, late malformed records and stale reuse are
  rejected. The directed case-103 cold-construction fixture now passes for
  zero, one and seven ordinary shots (`checkpoint-disc-cold-boundary-*`).
  Each case uses new source and receiver pairs; receiving clients obtain no
  count or construction recipe outside the validated checkpoint file. The
  seven-shot case includes kinds 0, 1 and 3 across four owners and both common
  model/texture packs. All nine shot/queue/pool/RNG snapshots match byte for
  byte through eight subsequent normal battle frames, followed by natural
  expiry, zeroed work and the expected recycled logical free-list order.
  All paired phases completed with actual rollback and no reported desync.
  The separate multi-beam/clash regression also passed with cold restore and
  fault injection disabled (`checkpoint-disc-cold-build-beams`), including
  earlier component probes and 212 rollbacks per client without reported desync.

  The source creates and advances only its shots by four real EftDisc_Update
  calls AT the shared checkpoint boundary, then resumes normal battle frames.
  Receivers deliberately perturb all RNGs and allocate/free two temporary shots
  at that same tick before cold restore, so local slot history differs. The
  empty case constructs no replacement shots and restores an empty queue/pool.
  It is not proof of restoring a fight with an arbitrary prior history.

  Real in-game fault injection also passes: fail before the first constructor
  in the one-shot case, or after two real constructors in the seven-shot case,
  then verify exact preservation of local task headers, opaque work, list,
  manager/queue, all RNGs and output bindings before retrying successfully.
  This is checked on both fresh clients under rollback, rather than substituting
  a mock for EftDisc_Create. These bounded local checks do not establish
  restoration of every resource allocator/cache elsewhere in the game.

  An earlier broader fixture initially failed: source shots existed
  for four whole battle frames while the receiver's world advanced without
  them. The initial one-shot restore matched, but its libc RNG diverged after
  two subsequent frames, including with construction-fault testing disabled.
  The source/receiver surrounding worlds were not restored by this shot section.
  The December 4 investigation below identifies the additional consumer and
  closes this specific failure by restoring the prepared aura subsystem too.
  Neither the controlled shot test nor that additional section establishes full
  battle restoration.

  Current limitations: cold empty destination only, bounded common ordinary
  resource bindings, no technique-piece emitters or character-specific texture
  rebinding, no arbitrary live-list replacement, and no parent task/actor/stage
  restore or live admission. The trace is a trusted local fixture. Nothing is
  shipped to the launcher or connected to normal Host/Join.

## December 4: preroll RNG cause and prepared aura continuation

The failing one-shot whole-battle preroll was reproduced in Game, Free and
Overview camera modes, with an explicitly empty mods directory and no mod
settings. Each client logs its selected view. In every mode the first additional
effect-update libc draw is the same call in `EftWater_UpdateBlast`, at frame
1085 in these captures. This function draws a splash-size random value for a
projectile hit record even when it does not cross the water surface. The source
has that projectile during preroll; the recipient does not. That changes later
aura flame/spark evolution. Restoring the global RNG at fixture tick 30 does not restore
those already different particles, so their later update/spawn call counts
separate the RNG again. This is evidence about this checkpoint experiment, not
a diagnosis or new fix for the previously reported internet camera jitter.

`ND_CheckpointDump` exports the existing bounded per-caller/per-phase RNG history
on explicit request. The normal diagnostic report path and opt-out behavior are
unchanged. `--preroll 1` retains the old single-shot reproduction; `--preroll 2`
also initializes every shot's attack parameters. The old seven-shot setup fails
its source age check before it can export; its uninitialized attack blocks are
not used as a successful multi-shot test. Both source variants still show the
one-shot RNG failure without the new aura section.

`TcAura_Capture/Apply` adds a bounded numeric continuation section for an
**already prepared, matching** aura subsystem. It captures fighter aura work,
flame/spark numerical state, allocation cursors, and used/free pool order.
Native links become slot IDs and are rebound to the receiving pool. Native task
objects, callbacks, resource allocations, texture handles and particle tail
padding remain local. The current matching-build diagnostic retains numeric
reserved lanes; this is not an audited general-purpose network payload.
Roster/task presence and existing aura type/texture/variant selections must
match before apply. Invalid bounds, cycles, nonfinite values, incompatible local
resources and incomplete packets fail before writes. It neither creates missing
aura tasks nor handles an arbitrary new fighter/form/resource binding.

`--aura-restore` enables the trusted local `.aura` fixture alongside the ordinary
shot trace. It validates all nine records and the executable identity before
the initial aura apply, then compares all nine subsequent aura snapshots. Both
fresh receiving processes read the earlier host's checkpoint. The source host
and guest aura files must be byte-identical. One four-fighter aura record is
56,032 bytes; the diagnostic file stores nine for verification, not a proposed
join-transfer format.

Verified runs (forced delay and actual rollback on both roles):

- Original one-shot preroll with aura restore: Game, Free and Overview pass all
  nine shot/queue/pool/RNG and aura snapshots plus natural projectile cleanup.
- Empty preroll in Free view passes; fully initialized seven-shot preroll passes
  in Free and Overview. The final resource guard is also checked with 0/1/7
  initialized shots in Game view, seven in Overview and the original single
  shot in Free. Source aura files match between both roles in each run.
- Same-executable negative control, seven initialized shots in Free view with
  aura restore disabled: still fails at step 2, byte 5012 (the libc RNG lane).
  Thus a missing section remains detectable rather than being ignored.
- Asset-free aura tests pass on Windows and under Linux ASan/UBSan at 1, 4, 10
  and 15 fighter capacities, including full flame/spark pools and pointer
  rebinding to different local bases, protected texture/padding preservation,
  and failure without partial writes.
- Normal paired beam/clash combat with all checkpoint switches off passes with
  rollback; existing network diagnostic tests pass. The final build also passes
  the prior seven-shot constructor-boundary restore with real construction
  failure after two shots, exact local rollback, retry and natural cleanup,
  with the aura extension disabled. The trace-loader sanitizer test still
  rejects malformed, truncated, stale and wrong-build data.

The final guarded Windows source identity starts `46e0bd0acd5e7b85`. Its paired
logs are under `port/build/tag-online/checkpoint-aura-final-game-*`,
`checkpoint-aura-final-overview-7-*` and `checkpoint-aura-final-free-1-*`.
The earlier same-executable enabled/disabled comparison used identity
`b9c6654be8e11b82`; the only subsequent code change adds the resource
compatibility preflight guard. Asset-free units use
`port/tests/tag_checkpoint_aura.c` with `port/src/gs/tag_checkpoint_aura.c`.

This closes the traced aura/RNG gap in the fixed-roster shot preroll. It does
not yet combine all fighter/action/parent task state, collision volumes,
technique emitters, other effect families, audio or stage state into a complete
cross-client battle restore. Buffered join, resource preparation, catch-up and
admission remain unconnected, and nothing here has been published to the launcher.

## December 4: stage-debris physics continuation

The next world-state section is the `StgRigid` pool. Its bodies are not native
tasks: 128 preallocated slots have stable IDs 1..128, with at most **127** handed
out by the existing allocator. Active nodes form a doubly linked list; released
nodes form a free list. The native release function can leave the new active
head's previous pointer stale, so validation preserves that behavior rather
than imposing a different list convention. Stage debris normally has a zero
`RigidBody.user`; a nonzero value is a local contact-buffer pointer, unsupported
by this section.

`TcRigid_Capture/Apply` serializes explicit numeric body lanes: physical flags,
mass/inertia, transforms, velocities, forces/torques, previous transforms and
collision spheres, accumulated force, damping and resting state. The packet also
contains the allocation cursor, last-updated count and pool list order. Links
become bounded slot IDs and are rebuilt against the receiving pool. Body IDs
must already match their physical slots. User pointers and unclassified body
lanes require zero; native node tail padding stays local. Invalid graph
partitions, cycles, malformed late records, nonfinite values or incompatible
local state are rejected before any apply writes. This is a bounded prepared
physics-pool section, not restoration of stage assets or arbitrary physics users.

The opt-in `--stage-rigid` fixture runs with the initialized whole-battle preroll
and aura restoration. At source tick 26 it uses the real `StgRigid_Create` and
`StgRigid_Launch` to make four bodies, then releases IDs 2 and 4. The remaining
two move and spin during normal native stage updates. The source's construction
RNG is restored before preroll continues. At tick 30 a fresh receiving process
with an empty debris pool applies the checkpoint, then compares nine physics
snapshots while normal native integration continues. At tick 39 both sides use
the real allocator to reuse IDs **4 then 2**, then release every active body and
compare a tenth snapshot, including final free-list order. These bodies are
physics fixtures without attached stage model pieces; rendered debris and
object destruction have not been tested by this fixture.

The trusted local `.rigid` trace validates its build identity and all ten records
before accessing the local destination. For this four-slot fixture one record
is 1,536 bytes and the ten-record diagnostic file is 15,384 bytes. A separate
malformed-file test uses an intentionally invalid destination address to prove
that a bad final record, truncation, trailing data, wrong build or oversized
record is rejected before local destination access. No raw memory image or
sender pointer is accepted from another player.

Verified on source identity `b3a9e7262951334a`:

- Fresh-process Game view with one ordinary shot, and Overview with zero and
  seven shots: both source clients produce byte-identical shot, aura and debris
  files; both receiving clients match all nine shot/queue/pool/RNG and aura
  snapshots, all ten debris snapshots and natural shot cleanup. Forced delay
  produces actual rollback on both roles. Logs are under
  `checkpoint-stage-rigid-game-1-*` and `checkpoint-stage-rigid-overview-{0,7}-*`
  in `port/build/tag-online/`.
- Linux ASan/UBSan and Windows unit tests cover empty, mixed active/free and
  full native usable capacities, rebinding at different local bases, excluded
  padding preservation and malformed-data rejection before writes. Native
  `RigidBody` layout is asserted with the game's `port_compat.h` PS2 integer
  types; omitting that override initially gave the Windows standalone test the
  wrong width for `long`, and was corrected in the test setup.
- Normal paired beam/clash combat passes with all checkpoint switches off. The
  existing seven-shot constructor-boundary fixture also passes with debris and
  aura extensions disabled, including real constructor failure, rollback/retry
  and cleanup (`checkpoint-stage-rigid-boundary-7-*`).

At that milestone remaining stage work included destructible-object health/broken/falling state, per-object
and animated-definition clocks, stage-part/node transforms and visibility,
binding each model piece to its restored body ID, related collision state and
stage transitions. This physics result alone cannot restore a destroyed map.
After stage coverage, the tested sections still need to be combined with the
remaining actor/object, task-family and world state for a complete fresh-client
battle restore, then short input catch-up and admission. Normal Host/Join and
the launcher release are unchanged.

## December 4: prepared destructible objects and live model/body links

`TcStageObjects_Capture/Apply` adds the prepared map-object section. It contains
object health, destruction/falling bits, break animation end/frame and hit
position; the per-definition animation clock; part visibility bit 0, node
matrices and body IDs; and navigation object-block bits. Source resource
pointers never enter a packet. Every part is identified by object index and
whole/broken-model slot or debris-piece slot. Definitions, part shapes, node
key tables and navigation topology have stable resource signatures; the
receiver must supply matching local bindings. Native object/part/node/key
pointers, meshes, GPU resources, unrelated flags and reflection palettes stay
local.

Preflight validates the complete stage section before writing it, including
part-slot order/counts, finite numeric data, resource/roster identity and aliases.
Two references to the same local part/node cannot request contradictory writes.
A falling rigid piece with a positive body ID must refer to an active body in
the **already restored** local physics pool. Invalid/missing resources, missing
physics links, conflicting aliases and malformed late data fail before stage
writes. This is not an atomic transaction spanning all checkpoint sections;
the enclosing preflight/restore transaction remains to be built.

Three native fixtures run behind `--stage-objects`:

- `damage`: source uses the real `BtlStage_DamageObj` before the checkpoint;
  receiving clients start with the undamaged map. After apply and continuation,
  both sides take one further native damage step and compare the result.
- `broken`: source uses `BtlStage_ResetObjs(1)` and `StgNav_UnblockObj(-1)` for
  settled destruction; receiving maps remain whole until apply. Native broken
  queries and damage rejection are checked afterward. This mode intentionally
  does not claim to exercise an attack's destruction effects.
- `falling`: source uses the real `BtlStage_BreakObj` at fixture tick 1 and
  unblocks that object's navigation nodes. Normal native updates create and
  launch its 20 debris bodies. At tick 30 the source object is actually falling:
  state 3, frame 58 of 148, with 20 active body IDs. A fresh receiving process
  whose prop is still intact restores the physics and stage sections. All ten
  checked physics/object snapshots then match while normal updates keep moving
  the model pieces. At tick 120 native queries verify the object has settled,
  its falling clock is reset and all its linked bodies have been released.
  This mode does not substitute the earlier four unrendered physics fixtures or
  force their fixed allocation/release sequence onto real map debris.

The tested prepared map has 17 objects, 334 part references and 150 navigation
nodes. A stage-object record is 41,200 bytes. The trusted local `.objects` file
stores ten records for verification, validates their build identity and schemas,
then applies only the initial record. Source host and guest files must be
byte-identical; both receiving clients consume the earlier host's file.

Verified evidence:

- On initial source identity `bfb9677b724dcfe3`, damage in Game view and settled
  destruction in Overview both pass with one ordinary shot, aura and debris
  restoration, actual rollback on both roles and natural projectile cleanup.
- On extended identity `e5b993694e439ae1`, an actual ongoing break passes with
  one shot in Game view and seven in Overview, including matching model/body
  associations, all ten snapshots and natural settling/release on both clients.
  Logs: `checkpoint-stage-falling-1-*` and
  `checkpoint-stage-falling-seven-7-*` under `port/build/tag-online/`.
- The final extended build also rechecks partial damage with one shot and
  settled destruction with seven (`checkpoint-stage-damage-final-1-*` and
  `checkpoint-stage-broken-final-7-*`). Normal online beam/clash combat passes
  with all restore switches off. The older seven-shot constructor-boundary
  fixture passes with real construction failure, rollback/retry and cleanup
  (`checkpoint-stage-objects-normal` and `checkpoint-stage-objects-boundary-7-*`).
- Linux ASan/UBSan and Windows units verify numeric round trips at different
  local bindings; pointer/asset preservation; rejected shared-node conflicts,
  missing physics, asset mismatch, late malformed data and truncation without
  partial writes. The low-level stage codec never imports callbacks or pointers.

Remaining limits: only this prepared map/roster/timeline has live coverage.
Looping definition animations on other maps, keyed multi-frame debris in a live
break, stage transitions, other effect families and a rendered inspection remain
unproven. Nonzero looping definition animations were not present in this map
(its IDs are 0/-1); the definition-clock lane is covered by the unit fixture.
Particle/audio/camera state from destruction is not thereby complete. The source
and receiver still bootstrap their normal matching battle before this section
restore; this does not demonstrate a newcomer loading a complete arbitrary fight.
Next combine the remaining fighter/object/task/world state and prove complete
cross-client continuation, then connect short replay and join admission. Nothing
has been released or changed in normal Host/Join.

## Battle-restore and late-join baseline tests

The isolated Windows build completed the stock beam-assist/clash fixture with
forced input lag, changing input rows and 212 rollbacks on each client. Mechanics
checks passed and no simulation mismatch was reported. This exercises the
existing same-process rollback snapshots, including active attacks. It does not
prove portable checkpoint restoration on a newcomer.

The existing three-process practice-room late-join test also passed. The late
guest replayed from frame zero and the host admitted it at practice frame 1654.
This verifies the old replay/admission baseline, not the planned bounded
checkpoint join. Both logs remain private under `port/build/tag-online/` in
`checkpoint-restore-beams` and `checkpoint-existing-late-join`.

## Current checkpoint result and next milestone

The imported disc folder remains at
`C:/Users/mayda/.codex/worktrees/iceburn-import/Tenkaichi/gamedata-bt4/disc`
and uses `SLUS_219.78`. The earlier missing-data diagnosis was incorrect: the
diagnostic executable's unnormalized BT3D manifest requested `SLUS_216.78`.
Verifying the existing normalized startup tables against that manifest and
using the production TTMD manifest format corrected the isolated test setup.

The stock two-client run completed 600 frames successfully. At frame 360 the
clients had the same semantic digest, but their 167,012,221 captured bytes
differed in 83,273 bytes across six regions. Most differences were in the
allocator's large port-extra arena. Capturing the private diagnostic dumps took
about 1.14 seconds per client; this is blocking instrumentation, not a proposed
join payload or a measured future join time.

A second run completed 1,200 frames with independently changing player inputs
and guest rollback activity. Both semantic digests matched at frame 600. The
captures differed in 125,090 bytes. Offline allocation-header/free-list analysis
located the arena differences in six allocations: the two `gDmaBuf` buffers,
an allocation referenced by `nativeFileRequests`, the `gOtCur` ordering table,
and two further blocks subsequently identified as `gOt->headBuf[0/1]` by
following the captured `gOt` structure. This confirms that raw
snapshot data contains client-specific rendering/resource state even while the
simulation digest agrees. The file-request allocation must not be assumed safe
to omit. The remaining allocation is the loaded stage archive (BT4 file 1525,
stage 2), with all 141 inter-client differences confined to archive entry 9.
All 141 bytes were subsequently located inside the four generated reflection
palette ranges by following `gEftSurf`'s result texture pointers. The writer is
`EftSurf_RenderPalettes`: its specular palette depends on
`gBtlCamView->world2view2`. Thus these observed stage differences are visual,
but the stage file also contains collision and destructible-object data, so
the whole stage buffer must not be excluded.
Both the queue state and pending count were zero at the captured boundary.

The reusable offline `tag_checkpoint_arena.py` diagnoses allocator extents and
free-list structure without importing memory into the game. Its six structural
tests pass (including freed headers, invalid extents, cycles and overlaps), and
it reproduces the six differing allocation results from the active-input run.

Named global differences include font icon counters, `onlineActor`, menu
messages/prompts, `gPortVBlanks`, and graphics state. Nearest-symbol reports are
diagnostic hints rather than complete ownership/type information. No exclusions
or cross-process restoration have been implemented from these observations.

Next extend coverage to active projectile/task and stage state, alongside the
remaining actor/object runtime fields. Prove complete-frame
cross-process restoration and subsequent synchronization before
connecting checkpoint transfer, short input catch-up and admission. Raw memory
captures are private diagnostics, not a network payload or production solution.

The separate contact-history state lives in `src/battle/eft_det_a.c`:
`tagContacts[PORT_FIGHTER_CAPACITY]` is a numeric victim bitmask per attacker,
accessed through TagContact_Clear/Record/Has. `bobj_a.c` clears an object's row
before rebuilding body-hit volumes, and `btl_char_hit.c` consumes it. Its numeric
component is tested as above, but the enclosing roster/epoch binding remains
unimplemented. This compact history is separate from active collision volumes
and projectile task state.

Initial projectile routing review: ordinary ki blasts use EftDisc tasks
(`eft_o_c.c` / `eft_p.c`), created through EftDisc_Create. The native pool is
EFT_DISC_OWNERS * 10 (150 with 15 native slots), not the unrelated 64-entry
per-frame hit-record list. Rebuilding a disc must also rebuild its owner's
held-shot queue, native model/texture references, task list order and numeric
flight/hit state. EftDisc_Init consumes libc RNG for several kinds, so resource
construction must not advance the restored gameplay RNG accidentally. Technique
pieces also refer to source/emitter resources. The limited ordinary-shot
reconstruction/update fixture is now tested as above; other projectile families,
complete task reconstruction and cross-client battle continuation remain
unproven. A pose-only snapshot is insufficient here.

## Requested server behavior still pending

- New experimental Online Lobby entry; server-only and playing-host options.
- FFA first, ten active humans plus bots total, separate spectator seats.
- Short buffered joins without pausing current players; latest saved custom
  character and linked forms after leaving, editing and rejoining.
- Tilde console: restart, map change, list/kick, stop, bot count/difficulty,
  add/remove and fill-to-count bots.
- Random safe respawns, kills/deaths, scoreboard and text kill announcements.
- Normal Host/Join uses the same eventual recipe-first sharing and verified
  full-file fallback, on LAN and internet, without adopting server-mode rules.

## Creator follow-up in this checkout

The preview heading was shifted right and the status/control hints moved into
the right-hand column. Source-technique hints now name Blast 1 first/second or
Blast 2 first/second/Ultimate instead of only giving a slot number.

`warrior_attack_catalogue.cpp` audited all 241 cached donors, 1,205 labels and
3,133 supported parameter/name/animation lane transfers with zero failures.
Both Blast 1 source lanes fit either Blast 1 destination. Existing support for
all three super lanes in Blast 2/Ultimate destinations is preserved. This is an
asset-routing audit, not a claim that every attack was exercised in gameplay.
The modified menu compiled and linked with the Windows game toolchain. A
rendered Parts-tab capture of the mixed Kefla/Chi-Chi/Pan fixture confirms the
status and control hints are beside the model, clear of its head. The fixture
library was copied before testing. Long names and unusually large preview
models still merit a broader layout pass.


## Projectile indexing review, December 17

The review found that continuation shot arrays and held queues used traversal
indices while pool order retained physical or prior logical IDs. Sparse pools
could reject valid survivors, and permuted dense pools could update the wrong
logical order. The copied pool now rebases IDs to the shot array, preserving
the free allocation chain. Native memory is untouched. Restoration fixtures
now use the current fighter count rather than a four-owner constant.

The sparse, empty and full pool collector tests pass under ASan/UBSan, including
held queue alignment, free-order preservation, idempotence and malformed input
rejection. Audit coordination tests and 50 Python checkpoint tests pass.
The Windows build links. The prepared ten-fighter TCP observer run
payload-periodic matched 97 canonical samples through tick 1200, restored
the newer tick-510 checkpoint and continued 1980 input ticks afterward.
This establishes prepared continuation only. Arbitrary combat coverage,
a confirmed capture clock and actual player admission remain open.

The four-shot export/import fixture payload-group also passed on both clients
with delayed inputs and actual rollback. Held release order, eight native
update frames, expiry and companion pool/RNG traces matched. The host-only
periodic audit passed all payload bits but sampled zero live shots because
the authored burst falls between samples. Live active-shot audit coverage
therefore remains unproven.


## Active projectile checkpoint milestone

The prepared active-shot-review run captured the nine-section checkpoint at
tick 35 with one live ordinary shot. Source clients produced identical
446928-byte candidates and matching 256-row confirmed tails. The later
receiver restored tick 35, matched 87 canonical and 88 effect samples through
tick 900, then continued following inputs. Its cache remained bounded at
600 rows. The process regression now requires the expected nonzero shot
count and traversal-indexed pool IDs for this tick.

The opt-in end-of-update audit now samples when a previously empty projectile
pool becomes active, in addition to its existing cadence. Rollback passes
cannot consume that transition and the per-round cap remains 64. Policy tests
cover repeated transitions, budget exhaustion and rollback skipping.
ASan/UBSan policy tests, 50 Python checks and the Windows build passed.

active-audit-group export/import passed on both Windows clients with real
rollback. The host audit captured four shots at frame 1093 with mask 63 and
unchanged checked RNG, also sampling four shots at frame 1153. Release order,
eight update steps, expiry and companion pool/RNG traces passed. The guest
kept diagnostics disabled. This closes the prepared active-projectile audit
gap, not arbitrary combat coverage or actual player admission. The confirmed
capture clock and full unsupported-effect coverage remain next release gates.


## Capture confirmation context milestone

Pending fresh candidates now retain build and game-data identities alongside
their frame, epoch, input mask and snapshot hash. Confirmation rejects a
changed phase, epoch, input mask, build or data identity. Tail encoding uses
the captured identities and checks them again. Another pending candidate
cannot silently replace the first one. Corrected rollback replay may still
recapture, while publication requires both checked and confirmed counters
strictly beyond the captured frame and resimulation to have ended.

The production-function sanitizer test tag_checkpoint_capture_context.py
uses real temporary files. It covers the two confirmation fences separately,
resimulation blocking, rollback at/before versus after the frame, corrected
recapture, explicit cancellation, pending protection and all five context
changes. It passed ASan/UBSan. Fifty Python checkpoint checks and the Windows
build passed.

capture-context-ten passed the prepared ten-fighter periodic TCP run. The
receiver matched 97 canonical and 98 effect samples through tick 1200,
restored a newer tick-510 generation and continued 1980 input ticks afterward,
with at most 600 cached rows. Unsupported tick 60 remained rejected and
original observers continued following their own generation.

This strengthens the existing fixture capture confirmation. It does not move
complete checkpoint capture to the general end-of-update hook, prove all
ordinary combat state or admit a player. Those remain required before the
dedicated server can be called playable.


## General end-of-update effect inspection

The boundary audit now uses the current charging graph/resource/emitter
serializers without starting a capture or storing snapshot sections.
Read-only graph and bundle paths share encoders with the prepared capture
path. Bit 64 reports their joint success. Failure reports identify managers,
resource bindings, list links, particles, RNG, graph or codecs.
The global task blocklist still cannot establish complete coverage.

The first ordinary run revealed that RNG capture incorrectly depended on
BT3_CHECKPOINT_DISC_POOL_TEST. A separate FRAME_AUDIT-gated RNG inspection
entry point now reads all five domains without enabling restoration.
Sanitizer tests verify no section stores, unchanged source structures,
invalid graph/bundle rejection, unchanged RNG domains and separate restore
gating. The audit fixture declaration was also corrected to match the
native BtlTaskList cast. All three sanitizer tests, 50 Python checkpoint
checks and the Windows build passed.

The ordinary host-only ten-fighter run produced 41 samples with unchanged
checked RNG: 28 mask-127 samples and 13 mask-55 samples blocked by known
global effects. Its successful samples had empty emitter pools.
effects-audit-active then passed inspection with two live emitters.
It also found unsupported resource and graph states during transitions.
These remain rejected and are the next investigation targets.

With that audit enabled on the source host, the prepared receiver restored
tick 35, matched 87 canonical and 88 effect samples through tick 900 and
continued 2340 input ticks afterward. The cache stayed at 600 rows.
The audit remains read-only. General complete snapshot capture and real
player admission are still unimplemented, and nothing is published.


## Status review and emitter ownership investigation

The user's status table remains accurate for supported prepared restoration
scenarios. Automatic periodic checkpoints have advanced from pending to
passing prepared capture, confirmation, newer-generation delivery and receiver
tests. They are not general periodic capture during arbitrary combat.
Active-player admission, server UI/console, server bot/score/respawn integration
and custom-character live joining remain pending. Normal lobby recipe sharing
is already separate and released.

Read-only failed-emitter diagnostics now count candidate resource definitions
and live parent handles. emitter-ownership-review reports actor 0, zero charge
parents, zero charging-table resource matches, zero parent handles and flags
547 in the stage-1 failure. Therefore this sample cannot be fixed just by
relaxing the parent-handle requirement. Its resource family must be identified
and included in the schema and receiver before restoration is allowed.
The independent stage-5 rejection already names live character manager 2.

The Windows build and prepared receiver regression passed through tick 900
with the ownership diagnostics enabled. Diagnostics do not add fallback
binding or broaden admitted effect types. The next target is attributing the
unmatched emitter to its actual checked resource manager, followed by explicit
encoding and receiver tests. All-effects support remains incomplete.


## Generic emitter resource attribution

A read-only matcher now compares the emitter's actual texture and both
definition pointers against generic effect sets for manager kinds 0, 1, 2,
3, 5 and 7. Callers must first verify the manager's class and generic layout.
This path only reports attribution. Portable capture and resolution remain
restricted to manager 3 and verified parent handles.

The resource-key sanitizer fixture passed with coverage of all six eligible
manager kinds, rejecting special manager kinds, wrong parts and portable keys
outside the supported manager, while retaining unchanged source data.
The Windows build and emitter-attribution prepared receiver run passed:
tick-35 restore, independently matching state/effects through tick 900 and
continued input consumption.

At the known failure, actor 0's available generic sets 0, 1, 2, 3 and 5 all
reported zero matches. Manager 7 did not have an eligible generic context.
Thus neither the charge table nor the other available generic character
tables explain this emitter. Its actual owner remains unproven. Next inspect
the specialized manager layouts and technique/global effect resource packs.
Do not assign it to a generic manager by guess, or count it as restored.
All-attacks/effects support and general checkpoint capture remain incomplete.


## Normal creation-path resource origin trace

Orb-tail resource matching was tested and ruled out for the known failing
emitter. Native emitter allocation and type-5 spawning now have opt-in
FRAME_AUDIT logs. Allocation events reset correlation on task-slot reuse.
Set-load events capture pack origin at the time of creation and preserve it
when set addresses are reused. Logs are local diagnostics, never a source of
peer pointers or fallback restoration bindings.

The emitter-set-trace run identifies the failed actor-0 emitter as relative
part 0 of common resource entry 145 (0x91), with NULL owner/base/given.
eft_v_b.c loads this entry into gEftImpact->blast[1]. This is a shared impact
effect, outside the charging-manager schema. The match comes from the actual
allocation/spawn/load chain, not a guessed resource alias.
The orb helper was separated from the generic key implementation so generic
resource tests do not require the orb manager symbol.

57 checkpoint Python tests, resource/ambiguity ASan/UBSan tests, the Windows
build and independent receiver comparisons through tick 900 passed.
Next is explicit portable impact resource binding and parent/task state.
Charging-only restoration remains unchanged and all-effects coverage incomplete.


## Shared impact resource-key component

Type-5 keys now explicitly distinguish charging manager 3 from fourteen shared
impact sets in manager namespaces 0x100..0x10d. The order is six hit sets then
eight blast sets. Resource identity still fingerprints the part definition
and both emitter definition blocks. Keys contain no native addresses.
Older validators reject the new manager values. Matching build/data checks
remain required. A key alone does not capture the owning impact task.

The local impact context resolves directly through the loaded impact manager.
Identification requires exactly one matching resource across its checked sets.
The resource fixture tests all fourteen namespaces, codec round trips,
cross-address equivalent resources, wrong family, changed definitions,
out-of-range namespace and ambiguous aliases without partial output writes.
The standalone table-binding sanitizer test uses a host-pointer model because
32-bit Linux sanitizer headers are unavailable. It does not prove native
layout. The Windows runtime checks that layout and actual loaded set binding.

impact-key-binding confirms actor 0, manager 263 (0x107, blast[1]), part 0 and
fingerprint 56dfcf672bdff05a for the previously unmatched live emitter.
Its nine-section prepared receiver comparison still matched through tick 900,
restored tick 35 and continued 2340 input ticks with a 600-row cache.
57 Python tests, effect-inspection sanitizer tests, resource-key sanitizer
tests, the table-binding model and Windows build passed.

This adds resource binding only. Common impacts are not admitted into a
complete checkpoint yet: parent impact tasks, manager counters, task/pool
ordering and child handles still require explicit capture/restoration.
The charging-only capture path continues rejecting these common effects.
Next implement the pointer-free impact parent/task format and continuation
tests before connecting these keys to the combined restore.


## Impact parent numeric state and child-link component

TCIMPA01 encodes 304 explicit 32-bit words in a 1248-byte packet. The parent
records actor, verified impact-set index/fingerprint, task numeric lanes,
direction/position, lifecycle fields, emitter flags/scale/time arrays, node
IDs/positions and typed local child IDs. IDs 1..60 are emitters, 61..92 sprite
tasks and 93..152 billboards. Native callbacks, task indices, list links, work
addresses, set addresses and the emitter-state owner pointer are not copied.
Unexpected owner/padding fields and unknown child references reject capture.

Capture/decode/apply tests pass under ASan/UBSan. They cover changed local
addresses and task indices, all three child categories, resource mismatch,
missing/duplicate child bindings, invalid numeric fields, wrong actor/set,
unexpected owner/padding and every-byte packet corruption. Failed decoding
and application leave outputs/targets unchanged.

The continuation fixture extracts the actual EftImpact_Update and
EftImpact_PostUpdate functions. Restored numeric state matches for eight
updates through movement, one frozen frame, ending timers and eventual task
death. Child spawning, node-copy callbacks and the surrounding scene are
mocked, so this is not a fresh native effect-pool continuation demonstration.

The end-of-update native bridge now verifies real impact task/list/resource
bindings, builds child maps from actual emitter/sprite/billboard lists, hashes
the shared set definition, and round-trips the parent codec without applying.
It checks both impact-manager live counters against the traversed groups.
Native child-work strides come from their declared structure sizes.

The Windows impact-parent-links run captured actor 0, set 7 (blast[1]),
one impact parent and three live emitter references. No sprite/billboard
references were present in that sampled impact. The independent receiver
comparison through tick 900 passed with forced delay/rollback and continued
input following. The 57 existing Python checkpoint tests, audit sanitizer
test, parent-codec/relocation sanitizer test, real-function continuation
fixture and Windows build passed.

This closes the numeric parent/child-link component only. The next required
gate is creating a fresh native impact pool, restoring counters and task
ordering transactionally, reconstructing its children and integrating the
section with combined checkpoint apply. Actual admission and arbitrary
combat restoration are still unproven. Nothing was published.


## Fresh native impact pools and decoded combined effect block

TCIMPP01 records up to thirty impact parents, both manager counters and a
canonical active/free task order. Validation rejects duplicate child ownership,
invalid order/counters and malformed parents before native construction.
The native factory creates tasks with the real impact constructor, resolves
local resource definitions, binds already reconstructed children and applies
numeric state. Failed allocation or state application restores the original
local list, task/work bytes, counters and RNG without publishing output links.
No serialized native addresses are accepted.

TCEFFP01 combines a charge graph, one unified emitter/particle bundle and the
impact pool at one update boundary, bound to build, stage, actor roster and
simulation frame. External impact ownership uses an explicit charge-graph
feature and ownership mask. The legacy charge decoder rejects those packets,
and the legacy battle archive remains charging-only. Validation checks resource
families and exact child ownership before exposing section views.

The first native combined factory deliberately supports impact-only graphs.
It decodes the validated block into separate local data, constructs emitters
and particles, then impact parents, as one transaction in fresh private pools.
Injected failures after child construction and after parent application leave
both pools and output links unchanged. The successful reconstruction compares
parent state, counters/order, emitter state, particle links and RNG against the
decoded plan. The original battle pools are hashed before/after the probe.

The decoded-impact-final Windows run passed with one impact parent, three
emitters and three particles. Its native pool probe also passed relocated
slots and fault rollback. The independently exercised existing receiver matched
through tick 900, then resumed for 600 consumed input frames with a cache
bounded to 600 rows. That receiver comparison does not transfer or apply the
new impact block over TCP. Evidence is in ignored build artifacts under
port/build/checkpoint-probe/decoded-impact-final-result.txt and
port/build/tag-online/decoded-impact-final-1-export/bt4-host.log.

Windows build, impact-pool and combined-effect ASan/UBSan tests, RNG gate tests,
legacy charge-graph sanitizer coverage and all 57 checkpoint Python tests pass.
The new reconstruction diagnostics require explicit test flags. Normal room
transport and battle application are not switched to this format.

Limits remain explicit. Mixed charging-plus-impact blocks pass codec ownership
tests, but their combined native factory is not implemented. Impact sprite and
billboard children are not supported by the combined block yet. This is a
same-process private reconstruction test, not whole-battle checkpoint apply,
cross-machine impact restoration or player admission. Next connect supported
impact reconstruction to complete battle preflight/application at a consistent
boundary, then prove receiver continuation and broaden active-effect coverage.
Nothing in this milestone was published to the launcher.


## Same-boundary core/control/impact preflight

TcBattlePlan_Preflight validates seven raw slices together: ordinary shots and
their held queue/task pool/RNG, aura plus body glow, stage rigid debris, stage
objects/navigation, fighter roster, logical controls, and the impact-aware
combined effect block. It checks all component schemas, shot/resource/actor
bounds, stage identity, roster/control member identity, effect donor ownership
and exact core/effect RNG agreement before exposing borrowed immutable views.
Every slice must have the same build/map/actor-count/frame/phase stamp. Only the
post-update phase is supported. Stamps are caller metadata, not independent
proof of capture; callers must never relabel an earlier capture. The existing
control codec retains its internal anchor 30, while the outer stamp identifies
the actual simulation frame. Neither legacy snapshot nor room formats changed.

The explicit BT3_CHECKPOINT_BATTLE_PLAN_TEST diagnostic collects fresh copied
slices during one synchronous end-of-Battle_Update audit. The roster, ordinary
shots and stage inspectors hand over their newly captured bytes. A separate
read-only aura/glow capture avoids reusing continuation buffers. Control state
and RNG are captured in the same scope. The combined impact-effect codec supplies
the final slice. Missing/duplicate sections, a changed frame, incomplete known
task coverage, ancillary capture failure or RNG mutation reject the scope.
All copies are freed after preflight; there is no candidate publication,
network input or native whole-battle application.

The battle-plan-live Windows paired run passed. At frame 2439, four fighters
and all seven slices (mask 127) passed with one active impact. The decoded
private impact reconstruction also passed with one parent, three emitters and
three particles. At frame 2379, the unsupported effect state left only six
slices (mask 63) and was rejected. The independent existing TCP receiver
comparison remained matched through tick 900 and resumed for another 600
consumed input frames with at most 600 cached rows. This receiver still uses
the previous supported snapshot, not the new seven-slice impact plan.

The new ASan/UBSan integration fixture passed with captured four- and ten-fighter
cores plus a synthetic impact block. It checks per-slice frame, phase, build,
map and actor-count disagreement; truncated sections; individually valid but
conflicting effect RNG, donor identity and control member; unchanged rejected
output and overlapping output rejection. These synthetic stamped tests do not
establish live capture timing; the native audit above covers that separately.
The affected production stage binding/observation sanitizer test, all 57 existing
checkpoint Python tests and the Windows build also passed.

Evidence remains in ignored artifacts:
port/build/checkpoint-probe/battle-plan-live-result.txt and
port/build/tag-online/battle-plan-live-1-export/bt4-host.log.
Next integrate the validated supported plan into a single reversible native
whole-battle apply, then prove cross-client continuation with active impacts.
Mixed charging/impact native reconstruction, additional effect families and
player admission remain unfinished. No launcher release was made.


## Restricted native seven-section round-trip and transaction ownership

BT3_CHECKPOINT_WHOLE_APPLY_TEST, combined with the explicit battle-plan and
impact-restoration test switches, retains a successfully preflighted plan for
one synchronous native round-trip. Native decoded outputs are staged before
copying and rejected after release, a poisoned scope or a changed frame.
Normal lobby transport and legacy snapshot formats are unchanged.

The prepared-target test validates local roster/resource bindings and registers
the affected live memory in one undo transaction before the first mutation.
Its initial target must already match the captured core state. It deliberately
changes one actor's health, then invokes the real roster apply and compares the
recaptured roster with the saved payload. Stage debris/objects/navigation,
aura and existing body-glow numeric state, logical controls/CPU policy and
ordinary shots/held queues/task-pool ordering are also applied through their
existing codecs and native adapters.

Impact reconstruction runs in the actual registered effect pools after their
old impact/emitter tasks are removed. It creates fresh native emitter/particle
and impact-parent tasks, then checks the reconstructed numeric state, parent
links, particle graph and impact counters/order against the decoded plan.
The ordinary-shot constructor path also recreates the active shots and verifies
their shot state, held queue and task-pool order. An initial empty-shot-only
restriction correctly refused the real test case; the final implementation
includes the existing supported ordinary-shot constructor path instead.

The transaction registers both native and host RNG domains (MT/index, scene,
libc and VU0), plus the component memory. Seven injected failures cover the
deliberate health change, roster, stage, aura/glow, controls/shots, impact
reconstruction and final verification. Every injected case and the successful
complete application is rolled back before the battle resumes. The undo engine
checks registered bytes against their original backups. RNG is independently
recaptured and checked after rollback. A validate/register-only control phase
prepares CPU/targeting undo ranges without changing their state; existing
capture/apply callers retain their behavior.

The final whole-native-final Windows test passed at frame 2439 with four
fighters, an active ordinary shot, one impact parent, three emitters and three
particles. Faults 1 through 7 and the complete fault-0 application all passed.
The independently exercised existing TCP receiver remained matched through tick
900 and consumed 600 further input frames with no more than 600 cached rows.
That continuation is a regression check after rollback. It does NOT show the
newly applied seven-section state continuing on a receiver: the source was
restored to its original state, and the receiver still used the older snapshot.

The ASan/UBSan scope test checks staged native output, stale and released reads,
duplicate-section poisoning, failed eligibility, scope reuse, automatic rollback
on scope release, host RNG preservation and protection of unrelated/nested
transactions. The affected stage-binding sanitizer regression, all 57 existing
checkpoint Python tests and the final Windows build passed.

Evidence is in ignored build artifacts:
port/build/checkpoint-probe/whole-native-final-result.txt and
port/build/tag-online/whole-native-final-1-export/bt4-host.log.

This remains a same-process prepared-target round-trip. Preparation currently
requires equality with the captured core, including compatible existing
aura/glow tasks; it is not yet a general receiving-client preflight. Charging
parents, impact sprite/billboard children, other attack/effect families, receiver
clock/input binding and admission remain outside this test. No ten-fighter
whole-plan or arbitrary-combat result is claimed. Next retain/apply the supported
state on a separately prepared receiver and prove continued synchronization,
rather than rolling the new application back. Nothing was published.


### Portable whole-plan packet and independent import scope (local)

Added canonical little-endian framing for all seven validated battle sections.
The packet contains lengths and the source build/map/roster/frame/phase stamp,
never host pointers. Inspection requires a separately supplied expected stamp
and validates the complete plan before exposing any section. Reserved bytes,
section order, exact length and total size are enforced. Encoding rejects
aliasing and insufficient capacity before writing output.

An explicitly enabled test bridge can export the prepared plan and import an
owned packet copy. Imported views use the receiving process's current frame as
their lifetime lease while preserving the source frame in the checkpoint.
Capture mutation, reentrant import, stale access and unrelated undo transactions
are rejected. An owned transaction can commit; scope release still rolls back
an uncommitted transaction.

ASan/UBSan tests passed with captured four-fighter and ten-fighter core fixtures,
a synthetic impact block and an empty ordinary-shot pool. They cover every
header-byte mutation, truncation, per-section schema corruption, mismatched
context, alias rejection, unchanged failure output, copied-buffer ownership,
stale leases, rollback and commit. A second OS process imports all seven sections
after the exporting process exits, decodes the supported native staging format,
and retains a test-cell transaction through scope release. This is a standalone
codec/scope proof, not native battle continuation or network admission. The
context passed to that receiver is trusted test metadata, not authentication.

Commands:
- python3 port/tests/tag_checkpoint_whole_scope.py port/build/tag-online/checkpoint-apply-feed-ten-7/host.boundary
- python3 port/tests/tag_checkpoint_whole_scope.py port/build/tag-online/decoded-impact-final-1/host.boundary

Full receiving-client battle apply still requires target compatibility checks,
clock/input binding, retained native application and synchronized continuation.
The native prepared-target equality guards have not been removed. Existing
normal rooms and released combat settings are not wired to this bridge.


The isolated Windows build linked successfully after verifying its prior object
manifest and source baseline. The first paired native regression did not reach
combat: the outer observer helper expired its fixed 180-second deadline while
the host was still refreshing the BT4 content fingerprint. Its native launcher
already allowed 600 seconds per client for that startup work. The observer
helper now starts its 180-second restore deadline only after a nonce-checked
source-live publication, with bounded startup time beforehand. Timed-out Windows
fixtures also terminate only their own runtime process tree instead of leaving
orphan test games. Native regression results must be rerun; no gameplay pass is
claimed from the startup timeout.


The corrected whole-packet-regression-warm native run passed (exit 0). All seven
injected native faults and the complete stage-7/fault-0 application rolled back
successfully at frame 2439 with four fighters. The existing separate TCP
receivers matched source state/effect observations through tick 900, then
continued for 600 additional consumed input frames with at most 600 cached rows.
The first warm content check reused the verified cache (0 refreshed, 182 ms).
This validates the helper's normal restore deadline after source startup and
regresses existing supported gameplay; it does not exercise newly imported
seven-section state in a retained native receiver. That remains the next gate.

Evidence: port/build/checkpoint-probe/whole-packet-regression-warm-result.txt,
port/build/tag-online/whole-packet-regression-warm-1-export/bt4-host.log and
port/build/tag-online/whole-packet-regression-warm-1/observer-verification.json.
No server menu, player admission or launcher publication was added.


### Retained imported native checkpoint: four and ten fighters (local)

The new explicit `--whole-transfer` diagnostic exports the source's seven-part
packet through an atomic trusted local file. A separate already-running guest
uses its locally captured build/map/actor/frame/phase stamp as the expected
context, validates the complete packet before replacing its capture scope, and
uses its own prepared native bindings. The source still rolls every native
application back. The guest rolls back injected failures 1 through 7, then
commits the complete final application and releases the packet scope without
undoing it. Failure paths retain the original scope or roll back registered
native memory. A bounded two-second wait coordinates only this local diagnostic;
normal-room handlers, admission and wire protocols are unchanged.

ASan/UBSan passed the trusted-file exchange and scope checks using the captured
ten-fighter core with synthetic impact data. Corrupt input is rejected before
scope replacement; the prior decoded state remains readable. The Windows build
passed. The initial native attempt lacked the guest effect-plan capture flag
and was stopped; the corrected runs below both exited 0.

- `whole-retained-enabled`: four fighters, actual source/guest frame 2439,
  448484-byte packet, one ordinary shot and one impact parent with three emitters.
- `whole-retained-ten`: ten fighters, actual source/guest frame 2467,
  824882-byte packet, seven ordinary shots, one impact parent, three emitters,
  and the falling-stage fixture. All seven receiver rollback injections and the
  final retained application passed. The guest continued through real delayed
  inputs and rollbacks (321 rewinds reported by frame 5400).

Both runs independently compared source and guest canonical state/effect streams
through fixture tick 900 (87 state and 88 effect samples). Existing TCP observers
also matched through that endpoint and then consumed another 600 input frames
with at most 600 cached rows. Those observers still use the older archive path;
they do not receive the new seven-section packet. The retained new packet is
applied to the active guest, whose continuation is compared with the source.

`tag_checkpoint_whole_transfer.py` records packet framing, source/receiver frame
agreement, exactly one retained guest application, all seven rollback results,
and the surrounding verified continuation in `whole-transfer-verification.json`.
The legacy charge-only inspection may still report UNSUPPORTED for impact
emitters; the separate impact-aware effect block validates these supported
parents/emitters before the whole plan is made available.

Evidence:
- port/build/checkpoint-probe/whole-retained-enabled-result.txt
- port/build/tag-online/whole-retained-enabled-1/whole-transfer-verification.json
- port/build/checkpoint-probe/whole-retained-ten-result.txt
- port/build/tag-online/whole-retained-ten-7/whole-transfer-verification.json
- corresponding `-export/bt4-host.log` and `bt4-guest.log` files

This is a real separate-process native commit and continuation, but only into an
already-running, same-frame guest whose prepared core equals the source packet.
The existing equality guards remain intact. It is not a fresh-client late join,
a cross-machine packet transport test, arbitrary effect coverage, custom-character
admission or a playable dedicated-server release. Next separate target resource
compatibility/undo registration from current numeric equality, then restore a
fresh prepared receiver at the source boundary and bind the short input tail.
The released checkout remains untouched. No launcher update was published.


### Fresh prepared receiver and artifact catch-up (in progress)

Added read-only aura/glow/rigid/stage-object resource preflight and whole-plan
prepare mode 4, which retains resource/shape validation but allows live numeric
state to differ. Prospective stage-object body IDs are checked against the
incoming validated rigid-body graph before writes. Existing equal-state mode
remains available. Aura, glow, rigid, objects and roster ASan/UBSan suites passed;
whole-scope tests also reject wrong fresh context and preserve an existing scope.

A new opt-in fixture requests restore at local logical tick 30 and applies it at
the following POST_UPDATE boundary. It loads the supported seven-section packet
using independently supplied source frame/tick and local build/map/actor count,
preflights local bindings, exercises seven rollback injections, restores real
native pools, binds the confirmed input replay and commits. Clock/input binding
is inside the undo transaction. The fresh test prepares matching resources but
has a different history, position and initial ordinary-shot count from source.
No raw process memory or pre-restore input history is supplied.

The first whole-fresh-first run loaded and committed source frame 2439 at local
frame 1093, but failed after a rollback restored the pre-apply native world while
the host-owned clock offset remained advanced. The fresh clock marker is now
native snapshot state. Diagnostic comparison also found all seven first host
sample groups exactly equal to source tick 87 while labelled 88: the actual
POST_UPDATE application is at local fixture tick 31, not the request tick 30.
Fresh offset alignment is therefore source_tick minus 31; legacy paths keep
anchor 30. Corrected native continuation is pending, not yet a passing fresh join.

The standalone fresh test reconstructs envelopes only around exact confirmed
source input rows, after independently validating the original source tail and
rolling feed. It supplies the whole packet, 256 initial post-checkpoint inputs,
and the remaining confirmed batches through the existing bounded replay reader.
This remains an offline artifact proof in fresh native processes, separate from
live-room admission and cross-machine transfer. Source capture confirmation and
activation of a new live checkpoint generation remain separate work.


The corrected whole-fresh-aligned four-fighter test passed (both native clients
and the independent comparisons). Source frame 2439 / logical tick 87 is loaded
at fresh local frame 1093 / raw fixture tick 31. The game-owned clock marker is
the offset 87-31, not an absolute source tick. It rolls back with the native
world, allowing the checkpoint application to run again when an earlier local
snapshot is replayed. Legacy later-restore paths retain their anchor 30.

Both fresh clients matched the original source's seven canonical groups and
effect inventories at all 31 required samples from logical tick 87 through 900.
They replayed 1626 subsequent confirmed input frames through native input, using
256 initial rows plus bounded rolling batches. The guest reported 247 rewinds
by local frame 4200, including depth-eight rollback; no source-prehistory replay
or future state/RNG samples were supplied. The source artifact came from the
same new build's passing fresh-aligned-source run. The initial failed run is
retained separately for the boundary diagnosis; it is not counted as a pass.

Evidence: port/build/tag-online/whole-fresh-aligned/fresh-verification.json,
its host-state/guest-state and effects comparison files, and
port/build/tag-online/whole-fresh-aligned-native/bt4-host.log / bt4-guest.log.
The native success report now distinguishes fresh from same-frame prepared
application. The fresh-ten-source run is preparing the ten-fighter extension.

This closes the controlled fresh-process restore/continuation proof for the
supported four-fighter packet. It does not close live capture confirmation,
new-generation transport, arbitrary attack/effect coverage, custom characters,
player/spectator admission or the server UI. Fresh input-binding fault/expiry
cases also need broader dedicated coverage before connecting normal-room input.


The whole-fresh-ten extension also passed, including both fresh native clients
and independent source comparisons. It uses the current build's passing
fresh-ten-source seven-shot/falling-stage artifact: source frame 2467 / tick 87
is restored at fresh local frame 1121 / raw tick 31. The packet is 824882 bytes.
All seven injected native apply failures roll back before the final successful
binding/commit. Both fresh roles match all seven canonical groups and effect
inventories at the 31 required source samples from tick 87 through 900.
Confirmed-input replay advances 1626 source input frames after the checkpoint,
with bounded rolling replay state; the guest reports 247 rewinds by frame 4200,
including depth-eight rollback. This exercises real fresh pools/bindings rather
than a same-frame peer retaining its already-matching state.

Commands for the verified fresh proofs:
- python port/build/checkpoint-probe/run_whole_native_receiver.py fresh-aligned-source 900 4 dash-smash --active --transfer
- python -u port/tests/tag_checkpoint_whole_fresh.py port/build/tag-online/fresh-aligned-source-1 --label whole-fresh-aligned
- python port/build/checkpoint-probe/run_whole_native_receiver.py fresh-ten-source 900 10 dash-smash --active --transfer
- python -u port/tests/tag_checkpoint_whole_fresh.py port/build/tag-online/fresh-ten-source-7 --label whole-fresh-ten

Ten-fighter evidence: port/build/tag-online/whole-fresh-ten/fresh-verification.json,
its source comparison files, and port/build/tag-online/whole-fresh-ten-native
client logs. All source and fresh runs used build identity f170696828974eb2.
The receiver clocks and inputs are bound transactionally and their native offset
marker rolls back with the restored world. The first failed run's late clock is
superseded by this passing result, not hidden or counted as success.

Next gate: live, confirmed publication/transport of the new whole packet plus
its short input tail into a newly prepared receiver while the original source
keeps running. The artifact proof does not measure live join wait time. Add
stale/context-expired and post-input-binding fault cases before admission; the
current seven injected faults precede binding. In particular, cleanup after a
binding refusal must only abort a replay file opened after that transaction's
binding registration, preserving an already-owned replay stream. This is still
a trusted diagnostic, not an internet-facing checkpoint handler. Other attack
families, custom-character preparation/admission and server UI remain pending.

## Confirmed live whole checkpoint into a fresh spectator

The whole-live-first four-fighter run passed real source-room TCP delivery,
fresh native restore, and continuing input catch-up. Source frame 2439 / fixture
tick 87 was published only after confirmation. The fresh spectator loaded the
448484-byte whole packet from its verified TCP receive buffer, not a whole-state
file. The prior spectator stayed pinned to generation 1 while the newcomer used
generation 2; neither observer acquired an input seat (role 10, source mask 3).
The original source producers and history ring kept running.

The first ten-fighter attempt correctly invalidated its unconfirmed candidate
when rollback crossed frame 2467. That run did not publish a new checkpoint and
is not counted as a pass. The opt-in whole capture now retries the same boundary
during corrected replay, then still waits for confirmation. The corrected
whole-live-ten-retry run passed: rollback from 2460 invalidated frame 2467,
recapture ran at that frame, and publication followed confirmed frame 2469.
Its 824882-byte packet reached a freshly prepared spectator over TCP. Both old
and new spectators matched independent source canonical/effect samples through
fixture tick 900, and continued consuming beyond the comparison endpoint. The
new spectator consumed 2340 post-checkpoint input frames total with at most 600
cached rows. The source advanced after both spectators detached. Ten native
fighters were exercised, with two actual source input-producing clients; this
is not a ten-human connection test.

Fresh restoration now injects an eighth failure after clock/input binding as
well as the seven native-component failures. Native rollback and input-binding
abort occur together before the final successful commit. Refusal before binding
registration cannot close a replay stream already owned by the receiver. The
whole-scope ASan/UBSan checks passed again after the live integration, including
failed registration, clock/replay/commit refusal and detached-scope validation.
The transfer, input-tail, moving-feed, replay and join-policy sanitizer checks
also passed; the policy unit test does not imply active-player admission is
connected to this live path.

Evidence and reproduction:
- port/build/checkpoint-probe/whole-live-first-result.txt
- port/build/tag-online/whole-live-first-1/whole-live-verification.json
- port/build/checkpoint-probe/whole-live-ten-retry-result.txt
- port/build/tag-online/whole-live-ten-retry-7/whole-live-verification.json
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-live-first 900 4 dash-smash --live
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-live-ten-retry 900 10 dash-smash --live

Limits: same-host controlled stock fixtures, diagnostic resource preparation and
comparison coordinator, one newer whole generation in an epoch, and read-only
spectators only. The fixture supplies logical source tick 87; the absolute
boundary is taken from the connection's validated metadata. General battle-clock
mapping, autonomous safe admission, periodic whole captures, all attack/effect
families, custom-character live preparation, active-player joining and the server
menu/console/bots/respawns/scoring remain separate work. This is not a playable
public dedicated server or a measured internet join-time result. No launcher
release is changed by these opt-in tests.

The whole-live-bad negative run also passed on the retry-capable build. A
malformed new whole candidate was rejected before publication; the previous
generation remained available, both source players continued, and the existing
spectator matched through tick 900 and consumed 2340 post-boundary frames total.
Evidence: port/build/tag-online/whole-live-bad-1/whole-live-rejected.json and
port/build/checkpoint-probe/whole-live-bad-result.txt. Command: python
port/build/checkpoint-probe/run_whole_native_receiver.py whole-live-bad 900 4
dash-smash --live --bad. Next gate is replacing the diagnostic comparison/hold
coordinator with connection-bound automatic verification and safe spectator
activation, including stale-boundary refresh while the source keeps running.

## Automatic host verification for the fresh spectator

The opt-in whole-live path now compares the newly restored spectator with the
host over the existing TCP connection before continuing. It does not need the
fresh spectator's diagnostic release file. The comparison is a bounded numeric
fingerprint of all seven canonical continuation groups plus the phase-one
supported effect inventory at the same post-update frame. The host retains
frame/epoch-labelled samples in a bounded ring. Requests and responses bind to
the connection's epoch, serial and snapshot identity; the established connection
supplies the validated build/data/roster context. This is a consistency check,
not authentication, arbitrary-world coverage or a grant of an input seat.

The host compares only a still-retained source frame behind both confirmation
and checked input boundaries, outside resimulation. Unconfirmed requests wait;
missing, stale or unequal state is refused. The receiver accepts only a reply
matching its exact outstanding request and rechecks source-head freshness and
the bounded lag before continuing. Verification has a five-second local deadline.
The original spectator's file-coordinated diagnostic remains available and was
exercised alongside the new path; only the fresh spectator used automatic release.
All of this remains behind explicit experimental environment flags.

A first build exposed a missing declaration before linking. The first linked
whole-auto-first run reached restore/catch-up, but its new message was blocked
by the existing bootstrap command filter and activation timed out. Neither is a
passing native result. The corrected route allows only the new verification
message under the explicit opt-in flag; other bootstrap command restrictions
remain. The original four forbidden-command probes still passed.

Both corrected live runs passed on build identity 750b91aac8a678cf:
- whole-auto-route: four fighters, source frame 2439 / tick 87, 448484-byte packet;
  host accepted the spectator's state at source frame 4065 / tick 900.
- whole-auto-ten: ten fighters, source frame 2467 / tick 87, 824882-byte packet;
  host accepted source frame 4093 / tick 900. Rollback invalidated the candidate,
  exact-frame recapture ran, and publication still waited for confirmation.

Each fresh spectator continued for 2340 source input frames after its checkpoint,
with a cache of at most 600 rows. Independent complete canonical/effect file
comparisons still matched through tick 900. Those files are test evidence, not
inputs to automatic verification. The fresh-observer.release file was never
created, including during cleanup. The original source players and prior
spectator also completed their existing continuation checks. Ten fighters still
means ten native fighters with two actual source input-producing clients, not
ten human network connections.

The whole-auto-mismatch negative fixture intentionally altered the outgoing
fingerprint. The host explicitly refused frame 4065 / serial 2 and the receiver
reported refusal without AUTO VERIFIED, APPLY VERIFIED or FOLLOW RESUMED. The
normal success driver intentionally exits nonzero for that refused fixture;
the dedicated rejection checker then passed. It stops after refusal and does
not claim a complete continued-source regression or automatic refresh.

The verification framing test passed ASan/UBSan for valid statuses, bounds,
stale epoch/serial/snapshot, malformed/truncated records and unchanged output on
refusal. The existing whole-scope sanitizer test also passed after integration.

Evidence:
- port/build/tag-online/whole-auto-route-1/whole-live-verification.json
- port/build/tag-online/whole-auto-ten-7/whole-live-verification.json
- port/build/tag-online/whole-auto-mismatch-1/automatic-rejection.json
- Corresponding -export/bt4-host.log and bt4-watch1.log, plus
  port/build/checkpoint-probe/whole-auto-*-result.txt

Reproduction (same prepared data and native fixture setup as prior milestone):
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-auto-route 900 4 dash-smash --live --auto
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-auto-ten 900 10 dash-smash --live --auto
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-auto-mismatch 900 4 dash-smash --live --auto-bad
  (expected nonzero), then python port/tests/tag_checkpoint_verify_rejection.py port/build/tag-online/whole-auto-mismatch-1
- Sanitizer framing test: port/tests/tag_checkpoint_verify.c, linked with
  tag_checkpoint_feed.c, tag_checkpoint_input_tail.c and tag_live_history.c.

Limits remain: prepared same-host stock fixtures; fixed diagnostic sampling and
logical clock mapping; no measured general join latency, automatic periodic
whole captures, fully automatic stale-checkpoint refresh, custom-character live
preparation, active-player admission or user-facing dedicated server. General
unsupported-state/failure coverage must remain fail-closed when extending the
sampling path. The release checkout remains at 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844.
Next milestone is safely obtaining and applying a newer checkpoint when catch-up
expires, without restarting or pausing the source fight or disturbing existing
spectators. No launcher release was published from this server experiment.

## Pre-apply checkpoint expiry and automatic same-connection refresh

The opt-in joining spectator now preflights its first live input batch before
starting native warm-up/restoration. If the frozen checkpoint tail's next input
has expired, it requests a replacement over the same TCP socket. The source
selects a strictly newer published generation without resetting its history or
other spectators' pinned metadata. It waits rather than replacing the stream
when no usable newer generation is available. The receiver clears only its
unused transfer/replay buffers after the source accepts refresh, enforces a
serial/boundary floor on the replacement, validates it, and primes its new tail.
Native state is still untouched at this stage. Attempts and the pre-apply wait
are bounded, and this path refuses to run after native replay has begun.

The refresh policy requires matching build/data/epoch/input mask, strictly
increasing serial and world boundary, a well-formed frozen tail and a first
missing input still within the source's retained range. A frozen tail can cover
inputs before the live ring's oldest row; its first missing row must be retained.
The phase-one whole packet is independently validated against current local
resources and absolute connection metadata before native application. The
controlled logical clock mapping remains anchored to the first packet's tick 87
and the fixture's two input frames per tick; this is not a production clock
protocol. The refreshed packet still undergoes eight rollback injections, final
native commit and automatic host fingerprint verification before continuation.

The directed source test now makes two actual whole captures: generation 2 at
fixture tick 87 and generation 3 at tick 300. Both publication paths still wait
for confirmation and borrow rows from the same continuing history. This is a
controlled second capture, not general periodic whole-checkpoint coverage.
Valid empty effect pools are now accepted under the refresh test flag; no dummy
impact or emitter is fabricated to make an idle world eligible. A live capture
must also have its source input-history context ready before decoding/exporting.

Passing complete runs on build identity 02714e3a72286eb0:
- whole-refresh-ready: four fighters, 12000 ms artificial newcomer-only hold,
  compared through tick 900. Its initial generation-2 boundary 2439 expired at
  missing input 2696 (source oldest 2894, head 3494). It received generation 3 /
  boundary 2865 / tick 300 (445144 bytes), applied only that packet, passed host
  verification at source frame 4065 and continued for 2340 post-checkpoint input
  frames with <=600 cached rows. Independent source/receiver canonical and
  effect comparisons matched, and the original players/spectator continued.
- whole-refresh-ten-long: ten native fighters, 10000 ms artificial newcomer-only
  hold, compared through tick 1200. Boundary 2467 expired at missing input 2724
  (oldest 2822, head 3422). The same socket received generation 3 / boundary 2893 /
  tick 300 (819502 bytes). It passed host verification at frame 4693, continued
  for 2400 post-checkpoint input frames, and matched independent state/effect
  comparisons. The prior spectator consumed 2940 post-boundary frames with
  <=600 cached rows; both original source players completed their checks.

Ten fighters still means ten native fighters with two real input-producing
clients, not ten human network connections. The artificial holds force expiry;
they are not measured real join loading times. Neither source match was asked
to pause, rewind or restart, and the expired packet was never applied. Independent
verification asserts exactly two accepted spectator connections (prior and new),
one preload of the newcomer, replacement before its sole native load, serial 3
host verification, matching transmitted packet bytes and absence of the fresh
spectator release file. Original observer command restrictions remain exercised.

Failed/restricted runs are retained and are not counted as complete passes:
- whole-refresh-first: the older nonempty-impact restriction rejected the idle
  tick-300 whole decode; the newcomer waited and then timed out without applying.
- whole-refresh-idle: replacement, independent matching and continuation worked,
  but the full harness rejected early warm-up export FAIL logs. The source
  readiness gate was added; whole-refresh-ready supersedes this failed run.
- whole-refresh-ten: 12000 ms hold / endpoint 900 replaced and restored the state,
  but remained outside the existing 120-frame activation lag limit, so it was
  refused. The successful longer run retained the same activation/freshness
  thresholds and still proved actual expiry under its 10000 ms hold. It does not
  establish a universal catch-up time or successful joining for every delay.

The policy ASan/UBSan test rejects mismatched contexts, non-increasing versions,
expired/future first-missing rows, malformed/empty tail lengths and overflow.
The whole-scope sanitizer test covers valid empty effects, unchanged output when
capture readiness is refused, and the prior ownership/binding/undo checks.

Evidence:
- port/build/tag-online/whole-refresh-ready-1/preapply-refresh-verification.json
- port/build/tag-online/whole-refresh-ten-long-7/preapply-refresh-verification.json
- Their whole-live-verification.json, observer-verification.json and -export logs
- port/build/checkpoint-probe/whole-refresh-ready-result.txt and
  whole-refresh-ten-long-result.txt (both exit 0)

Commands with the existing prepared data setup:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-refresh-ready 900 4 dash-smash --live --refresh
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-refresh-ten-long 1200 10 dash-smash --live --refresh --hold-ms=10000
- python port/tests/tag_checkpoint_refresh_verify.py port/build/tag-online/whole-refresh-ready-1
- gcc -std=gnu11 -g -fsanitize=address,undefined -fno-sanitize-recover=all port/tests/tag_checkpoint_refresh.c -o /tmp/refresh-test

Remaining gate: refresh AFTER native catch-up has started. That needs a safe
whole-world reapply boundary with transactional input/clock rebinding and old
rollback history handling, not simply clearing network buffers. The old
mid-replay expiry path still stops safely and requests refresh rather than
pretending this pre-apply path supports it. General periodic captures, all attack
families, multi-epoch refresh, custom-character live joining, active-player
admission and user-facing dedicated server features remain pending. The release
checkout is unchanged at 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844; nothing from this
server experiment has been published to the launcher.

## Advanced receiver reapply and dynamic clock/input rebinding

The next safe-restore sub-gate passed: a read-only spectator can advance after
its first restore, hold at a post-update boundary, reapply its SAME immutable
verified TCP packet, and continue matching the source. This is deliberately a
same-generation reapply fixture, NOT automatic recovery onto a newer generation.
It proves the previously missing advanced-target restore/clock/input operation
before adding transport replacement during active replay.

The prior path assumed local observation anchor 31. The new bounded clock anchor
uses the next mechanics/test observation at the safe post-update point, allowing
the advanced fixture anchor 95. The unsigned offset intentionally represents
both directions modulo 2^32; only bounded diagnostic logical ticks are mapped,
not arbitrary absolute match frames. The clock test checks every source/local
pair within source ticks 31..900 and local anchors 31..1200, forward continuation,
invalid bounds and unchanged output on refusal. It passed ASan/UBSan.

The fixture restores tick 87, advances past tick 150, stops only its own native
world, blocks fresh input requests and drains the one outstanding TCP feed
response. It does not rewind the source or reuse a live socket response for a
new replay origin. Inside the existing undo transaction it saves the old input
cache and feed fields, primes the frozen tail, and binds the new local replay
base. A stage-eight failure rolls those fields back. A local checksum witness
compares the old replay/cache and all peer feed metadata before binding and
after the injected rollback; the witness passed. The ninth attempt commits the
world and input binding, then updates the game-owned native clock marker and
local projectile map before another native step. The existing native component
failure/undo checks and whole-scope sanitizer checks also passed.

The initial whole-reapply-first native run refused its first restore: the
post-update hook runs before the next mechanics observation, so using the current
test counter selected anchor 30 instead of 31. It is not counted as a pass. The
counter adapter now explicitly returns the next observation tick. Successful
first restores use anchor 31 and successful advanced restores use anchor 95.

Passing native runs on build identity 4097d1b6b5a6c543:
- whole-reapply-aligned, four fighters: source boundary 2439 / tick 87, first
  native load at local frame 1093 and second load at frame 1221. The local clock
  anchors are 31 and 95 respectively. The same packet was received once; no
  replacement file, second transfer or manual release signal was supplied.
- whole-reapply-ten, ten native fighters with falling-stage objects: source
  boundary 2467 / tick 87, local frames 1121 then 1249, again anchors 31 and 95.
  The advanced receiver held at source-next 2596 before rebinding to the frozen
  initial tail. This also re-exercises the destruction/settling timeline after
  rewinding its native world, rather than merely applying into a neutral target.

Both complete runs passed independent source/receiver canonical and effect
comparisons through tick 1200 and host TCP fingerprint verification. Each fresh
spectator consumed 2826 post-checkpoint source input frames, including 600 beyond
its verified endpoint, with a bounded <=600-row cache. The prior spectator and
both original input-producing clients also passed their continuation checks;
source delay/rollback tests remained active. Ten native fighters still means
two actual source input-producing connections, not ten human clients. The
receiver's earlier observations are diagnostics only; repeated complete samples
are validated and the latest complete observation is independently compared.

Evidence:
- port/build/tag-online/whole-reapply-aligned-1/advanced-reapply-verification.json
- port/build/tag-online/whole-reapply-ten-7/advanced-reapply-verification.json
- Their observer-verification.json, source comparison files and -export logs
- port/build/checkpoint-probe/whole-reapply-aligned-result.txt and
  whole-reapply-ten-result.txt (both exit 0)

Reproduction with existing prepared data:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-reapply-aligned 1200 4 dash-smash --live --mid
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-reapply-ten 1200 10 dash-smash --live --mid
- python port/tests/tag_checkpoint_reapply_verify.py port/build/tag-online/whole-reapply-aligned-1
- gcc -std=gnu11 -g -fsanitize=address,undefined -fno-sanitize-recover=all port/tests/tag_checkpoint_clock_anchor.c -o /tmp/clock-test

Remaining integration: obtain a strictly newer checkpoint AFTER active replay
expires, stage that transfer without destroying the held world's old binding,
then use this advanced restore operation and prove independent continuation.
This fixture does not exercise a changed packet hash/serial during that rebind.
The current automatic expiry refresh remains pre-apply only. No player rollback
history purge is claimed: this fixture is guarded to the read-only observer
path, which does not run the producer rollback-save/rewind branch. General
multi-epoch clocks, arbitrary attack coverage, player admission and production
server UI remain pending. The release checkout is unchanged at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844; no launcher update is published here.

## Controlled active-replay expiry onto a newer checkpoint

The transport and advanced native reapply paths are now connected in a directed
live test. The spectator first receives/restores generation 2 at fixture tick 87,
advances, and enters a controlled post-update hold after tick 150. Its old native
world and old replay history remain held while the original match runs. It
requests replacement until the SOURCE confirms its first missing cached input
has expired and a usable newer generation exists. Generations 3 and 4 are actual
new captures at ticks 300 and 600, not relabelled copies of the original packet.

The host selects a newer matching packet that advances beyond the expired input
and has retained-row margin for the paced transfer. The conservative margin
reserves two input frames per four-chunk send budget plus 32 for scheduling.
The first-missing row merely being retained at selection time is no longer
sufficient. The shared pre-apply selection also uses this transfer margin; the
original pre-apply path passed a native regression with the stricter policy.
The policy sanitizer tests cover both the margin and advanced-boundary rule.

On acceptance, only that spectator's TCP transfer metadata moves to generation
4. Its old replay tail, cache and local base are not discarded. A local checksum
witness verifies they remain unchanged while the new packet arrives. After
independent schema/context validation, the post-update native transaction
replaces the world and binds generation 4's initial tail at the advanced local
anchor. The existing stage-eight fault checks restore the old cache and staged
feed metadata before the final successful attempt. This is not a rollback of
socket I/O: the transferred new packet remains staged while the old world stays
quarantined. No old-context playback resumes between transfer and commit.

The comparison readers now validate records before the selected generation's
start as well as the selected suffix. Earlier complete records are excluded only
from the later state comparison, since the fixture legitimately jumps from its
old timeline to tick 600. A dedicated test confirms malformed earlier canonical
and effect records are still rejected. Required suffix samples remain complete.

Complete passing runs on build identity 123af258f25c9220:
- whole-mid-refresh-first, four fighters: initial boundary 2439 / local 1093,
  replacement boundary 3465 / local 1221, generation 2 -> 4. Missing row 3019
  had expired (oldest 3129, head 3729). The same socket delivered the new packet,
  old replay history checksum remained intact until binding, and the new world
  used source tick 600 at local anchor 95.
- whole-mid-refresh-ten, ten native fighters and falling-stage objects: initial
  boundary 2467 / local 1121, replacement boundary 3493 / local 1249. Missing
  row 3149 had expired (oldest 3152, head 3752), and generation 4 was delivered
  and applied at source tick 600 / local anchor 95 without reconnecting.

Both receivers passed automatic host fingerprint verification and independent
canonical/effect comparisons from the replacement through tick 1200, then
consumed at least 1800 post-replacement input frames (600 beyond the compared
endpoint) with bounded <=600-row caches. The prior spectator and original source
pair passed their existing continuation/rollback checks. The native fixture
asserts the changed boundary, two packet deliveries but only one newcomer
connection, actual expired history, staging before apply, old-cache retention,
input-binding undo, no fresh release file and verified continuation. Ten fighters
still means two actual source input-producing clients, not ten human connections.

The whole-mid-refresh-preapply-regression four-fighter run also passed through
tick 900 using the original 12000 ms directed delay and generation 2 -> 3 path.
This verifies the shared transfer selection and receive changes preserve the
previously tested recovery before first native application. The observation
prefix test also passed using actual changed-generation output.

Evidence:
- port/build/tag-online/whole-mid-refresh-first-1/mid-refresh-verification.json
- port/build/tag-online/whole-mid-refresh-ten-7/mid-refresh-verification.json
- Their whole-live-verification.json / observer-verification.json and -export logs
- port/build/tag-online/whole-mid-refresh-preapply-regression-1/preapply-refresh-verification.json
- port/build/checkpoint-probe/whole-mid-refresh-*-result.txt (three complete runs exit 0)

Commands using existing prepared data:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-mid-refresh-first 1200 4 dash-smash --live --mid-refresh
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-mid-refresh-ten 1200 10 dash-smash --live --mid-refresh
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-mid-refresh-preapply-regression 900 4 dash-smash --live --refresh
- python port/tests/tag_checkpoint_mid_refresh_verify.py port/build/tag-online/whole-mid-refresh-first-1
- python port/tests/tag_checkpoint_observation_prefix.py port/build/tag-online/whole-mid-refresh-first-1

Important limit: the expiry is REAL, but entry into the safe hold is DIRECTED at
fixture tick 150 and newer captures are scheduled at known supported states.
This does not prove automatic recovery from arbitrary input-read failure timing,
all active attacks/effects, indefinite room lifetime or internet join latency.
The unexpected mid-input expiry path still stops safely. Next integration gate
is proactively choosing a safe hold from actual catch-up/history pressure,
removing fixed fixture timing, with general eligible periodic capture. Unsupported
states must remain fail-closed. Active-player/custom-character admission and
server menu/console/bots/scoring/respawns remain unimplemented. All work stays
on the isolated server branch; release checkout remains
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844 with no launcher publication.

## Measured spectator recovery pressure and local render queue lifetime

The experimental native spectator now chooses its recovery hold from actual
confirmed-history pressure when BT3_CHECKPOINT_PRESSURE_REFRESH_TEST is enabled.
The former directed tick-150 path remains available as a regression fixture.
The policy requires an advanced read position, valid bounded windows, a source
watermark no older than 1000 ms, at least eight cached inputs beyond the next
read, and a live gap of at least 480 input rows (600-row history minus the
120-row live lead window). It runs at the existing native post-update hook;
this is not recovery after an arbitrary failed input read. Each connection in
this fixture still performs at most one newer-generation recovery.

The first pressure run, whole-pressure-first, reached tick 88 then crashed in
EftVram_Upload while rendering the replaced world. The outgoing texture-upload
queue retained references to effect work that restoration had cleared. This
failure is retained as evidence; it was not a passing restore test.

Fresh native replacement (exchange 3) now includes the receiver-local upload
manager and entries in the undo transaction, clears pending outgoing uploads
before world replacement, and checks exact queue restoration after injected
failures. Successful replacement keeps the discarded outgoing queue empty.
The queue is never serialized or trusted from a peer. The supported factories
must leave its allocation unchanged and add no upload entries during restore;
otherwise the transaction refuses the replacement. Other exchange modes are
unchanged. This covers the current prepared factories, not arbitrary effects.

Completed runs on build identity 561129e295f48183:
- whole-pressure-render-safe, four fighters: pressure hold tick 88, read 2441,
  head 2995, watermark age 68 ms. Generation 2 boundary 2439 / local 1093 was
  replaced with generation 4 boundary 3465 / local 1097 (dynamic anchor 33).
  Missing row 3001 had expired (oldest 3129, head 3729). Native transactions
  discarded 5 and 7 pending uploads, including the active-effect recovery case.
- whole-pressure-ten, ten native fighters with falling-stage objects: pressure
  hold tick 106, read 2505, head 3338, watermark age 8 ms. Generation 2 boundary
  2467 / local 1121 advanced to generation 4 boundary 3493 / local 1161 (anchor
  51). Missing row 3070 had expired (oldest 3150, head 3750). Transactions
  discarded 6 and 9 pending uploads.

Both complete native runs exited 0. They verified two deliveries on the same
newcomer connection, old cache retention until binding, binding/queue undo,
automatic host verification, and independent canonical and effect comparisons
through tick 1200. Both consumed at least 1800 input rows after replacement,
including 600 beyond the comparison endpoint, with <=600 cached rows. The
source players and earlier spectator continued their existing checks. Ten
fighters still uses two actual input-producing clients, not ten human peers.
The verifier requires nonempty outgoing uploads at pressure recovery, so a
quiet queue cannot accidentally stand in for the repaired crash case.

Sanitizer checks passed for the pressure decision boundaries, cached reserve,
stale watermark and malformed-window rejection. Whole-plan scope validation
also passed under ASan/UBSan, including separate-process import and corrupt or
unsupported input rejection. These validation tests are distinct from the
native paired battle continuation tests above.

Evidence:
- port/build/tag-online/whole-pressure-render-safe-1/mid-refresh-verification.json
- port/build/tag-online/whole-pressure-ten-7/mid-refresh-verification.json
- Their observer-verification.json / whole-live-verification.json and -export logs
- port/build/checkpoint-probe/whole-pressure-first-result.txt (initial crash)
- port/build/checkpoint-probe/whole-pressure-render-safe-result.txt
- port/build/checkpoint-probe/whole-pressure-ten-result.txt
- port/tests/tag_checkpoint_pressure.c

Limits: receiver timing is now measured, but source capture is still scheduled
at known supported fixture states (87/300/600), not general periodic capture.
These are same-host TCP stock-fighter tests with one recovery per connection.
They do not prove arbitrary attacks/effects, repeated recovery over an indefinite
room, internet join latency, active-player/custom-character admission, or a
playable server UI. The next integration gate is general eligible periodic
capture and publication, retaining the prior generation when capture is unsafe.
Released gameplay and the launcher remain unchanged.

The whole-pressure-directed-regression run also completed with exit 0 on the
same build: directed tick 150 / local anchor 95, boundaries 2439 -> 3465,
local frames 1093 -> 1221, generation 2 -> 4, and pending-upload counts 5/5.
Missing input 3024 had expired (oldest 3128, head 3728). It passed independent
comparison through tick 1200 and 1800 post-replacement inputs, preserving the
previous recovery path with the new receiver-local render transaction.
Evidence: port/build/tag-online/whole-pressure-directed-regression-1/mid-refresh-verification.json
and port/build/checkpoint-probe/whole-pressure-directed-regression-result.txt.
Release checkout HEAD was verified unchanged at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844.

## Automatic source capture scheduler (experimental, bounded fixtures)

A new opt-in source path, BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST, replaces the
fixed tick-300/tick-600 capture requests with a frame-interval scheduler. It is
host-only, runs at the native post-update hook, and requires the previous
candidate to have a confirmed 256-row tail and matching published generation.
Default fixture settings are a 512-input-frame interval and two replacements;
these are test limits, not a finished indefinite-room policy. Existing native
capture support is still bounded through source tick 900.

The scheduler checks a published-frame-relative interval, records attempts,
and retries unsupported capture eligibility no more often than every 30 input
frames. The older diagnostic sampling path cannot bypass that retry guard.
Candidates continue through the existing full preflight, rollback invalidation,
confirmation, schema checks and generation publication. A failed eligibility
attempt cannot replace the prior wire generation; active observers retain
their pinned generation and continuing input ring. This adds no support for
previously unsupported attack/effect structures.

The standalone scheduling test passed ASan/UBSan for exact interval/retry
boundaries, unavailable publication readiness, resimulation, backwards frame
movement, epoch changes and invalid configurations. The Windows build succeeded
with identity bba45ede9cfdacda. The independent native test now derives the
applied source tick from the bind records rather than assuming source tick 600.

The first live attempt, whole-periodic-first, published actual replacements at
ticks 343 and 599. Its native spectator reached the matching host fingerprint,
but the independent coordinator rejected four bind records because it wrongly
expected two: each transaction intentionally has an injected binding rollback
and a final committed bind. That run is NOT a passing complete battle test.
The verifier now requires both paired rollback/commit bind records for each of
the two loads. Full reruns are required before calling the milestone passed.

The next incomplete run, whole-periodic-recheck, exposed a second diagnostic
assumption: comparison start had to be a scheduled observation tick. Source
capture 599 is valid but sits between samples. The readers now accept any
integer boundary inside their existing observation range, validate every record
including the earlier prefix, then require every scheduled sample at/after that
boundary. The prefix test covers starts 599/600/601, rejects invalid boundaries,
and still rejects malformed earlier canonical/effect records. Saved evidence
from that incomplete run independently matches 21 state/effect samples, but
that run is not counted as a complete pass.

Completed passing runs on identity bba45ede9cfdacda:
- whole-periodic-observed, four fighters: initial generation 2 at boundary 2439
  / tick 87; autonomous attempts and confirmed publications at 2951 / tick 343
  and 3463 / tick 599. Pressure hold tick 88 / read 2441, dynamic anchor 33.
  The same newcomer connection replaced its world at local 1097; missing input
  3000 had expired (oldest 3124, head 3724). Outgoing upload counts were 5/7.
- whole-periodic-ten, ten native fighters with falling-stage objects: initial
  generation 2 boundary 2467 / tick 87; autonomous attempts/publications at
  2979 / tick 343 and 3491 / tick 599. Pressure hold tick 107 / read 2507,
  dynamic anchor 52, local replacement 1163. Missing row 3070 had expired
  (oldest 3155, head 3755). Outgoing upload counts were 6/9.

Both runs completed with exit 0, retained the old cache until commit, passed
binding/render undo checks, loaded generation 4 on the same connection, and
passed automatic host fingerprint verification plus independent canonical and
effect comparisons through tick 1200. The later-generation suffix has 21
scheduled comparison samples. Each then consumed 1802 input rows after the
new boundary (600 beyond the compared endpoint), bounded to <=600 cached rows.
Original players and the prior spectator also completed their existing checks;
ten fighters still means two actual input-producing clients, not ten humans.
No directed whole-refresh CAPTURE request occurred in either run.

Evidence:
- port/build/tag-online/whole-periodic-observed-1/periodic-verification.json
- port/build/tag-online/whole-periodic-ten-7/periodic-verification.json
- Their mid-refresh-verification.json, observer-verification.json,
  whole-live-verification.json, independent comparison files and -export logs
- port/build/checkpoint-probe/whole-periodic-observed-result.txt (exit 0)
- port/build/checkpoint-probe/whole-periodic-ten-result.txt (exit 0)
- port/tests/tag_checkpoint_capture_schedule.c (ASan/UBSan pass)
- port/tests/tag_checkpoint_observation_prefix.py (existing and new native data)

Local fixture commands:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-periodic-observed 1200 4 dash-smash --live --periodic
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-periodic-ten 1200 10 dash-smash --live --periodic
- python port/tests/tag_checkpoint_observation_prefix.py port/build/tag-online/whole-periodic-observed-1

Status: automatic periodic capture/publication is now a TESTED BOUNDED
PROTOTYPE for the supported scenarios. It is no longer driven by chosen source
ticks 300/600. The first capture at 87 remains prepared, only two replacements
are exercised, native capture still has the diagnostic tick-900 limit, and the
newcomer performs one recovery. Neither positive run encountered an unsupported
capture attempt; retry timing/readiness refusal is tested in the standalone
policy, not yet an unsupported native attack scenario. Next is exercising that
refusal/retry path and repeated recovery over a longer source lifetime. All
active effects, arbitrary combat, internet timing, active-player/custom-character
admission, server menu/console/bots/scoring/respawns remain unfinished. The
release checkout is unchanged at 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844;
nothing was published to GitHub or the launcher.

## Native unsupported-effect refusal and automatic retry

The next directed fixture spans the first periodic capture with a real native
EftFlash task. The opt-in event runs at source tick 342 on each participating
simulation (including replayed incumbent spectators); EftFlash_Start constructs
its normal task, EftFlash_GetPhase confirms it is live, and the existing global
task walker must reject it. Its alpha is zero for the private test, with a
normal one-frame fade-in, 60-update hold and one-frame fade-out. There is no
forced eligibility result, edited class table, manual lifetime override, RNG
injection, or change to released flash settings. A receiver jumping beyond this
event does not replay it, because the effect has already expired by that state.
This is a controlled unsupported native EFFECT fixture, not full super-attack
coverage or restored support for the flash task itself.

Each refused periodic attempt now checks the still-published generation by
rehashing its snapshot and input-tail payloads, verifying its current epoch and
boundary, confirming no pending candidate exists, and confirming RNG was
unchanged. It records the continuing history window. The test requires repeated
UNSUPPORTED whole preflights, all refusals to retain generation 2, advancing
history heads, retry spacing of at least 30 input frames, and later successful
publication. This fixture caps replacements at one, so recovery must use
generation 3 instead of assuming every test ends at generation 4. Verifiers
retain the earlier two-replacement/serial-4 case as their default expectation.

Windows build succeeded on identity 600b784cfa66b9f6. The first completed run,
whole-refusal-first (four fighters), exited 0. Its native effect blocked capture
attempts at source ticks 343, 358, 373, 388 and 403. All five kept generation 2
boundary 2439 and passed payload/RNG checks while the source history advanced.
After normal effect expiry, the retry at tick 418 / boundary 3101 published
generation 3. The spectator had held at tick 88 / read 2441 and replaced its
world at local 1097 (dynamic anchor 33) on the same connection. Missing row 2996
had expired (oldest 2999, head 3599). Old replay retention, binding/render undo,
nonempty outgoing upload handling (5/7), automatic host verification, and
independent state/effect comparison through tick 1200 all passed. The receiver
then consumed 2164 inputs after the new boundary, including 600 beyond the
comparison endpoint, with <=600 cached rows. Original players and the prior
spectator completed their continuation checks.

Evidence:
- port/build/tag-online/whole-refusal-first-1/periodic-verification.json
- Its mid-refresh-verification.json, observer-verification.json,
  whole-live-verification.json and -export logs
- port/build/checkpoint-probe/whole-refusal-first-result.txt (exit 0)

The updated result verifiers also accepted the prior successful normal periodic
capture evidence (whole-periodic-observed-1). This recheck is parser compatibility,
not a new native run on the current build.

The ten-fighter whole-refusal-ten run also completed with exit 0 on the same
600b784cfa66b9f6 build. With falling-stage objects, the five refused attempts
were source ticks 343/358/373/388/403 at frames 2979/3009/3039/3069/3099. Each
kept generation 2 boundary 2467, passed payload/RNG checks, and observed an
advancing history head. The first eligible retry at tick 418 / frame 3129
published generation 3. The spectator held at tick 106 / read 2505 and restored
at local 1161 (anchor 51). Missing input 3069 had expired (oldest 3074, head
3674). Upload counts 6/9, cache retention, binding/render undo, automatic host
verification and independent canonical/effect comparisons passed. Both refusal
runs have 27 later-generation scheduled comparison samples (420 through 1200),
then 2164 inputs consumed after the restored boundary, including 600 beyond
the comparison endpoint. The cache stayed <=600 rows, and the original players
and incumbent spectator continued successfully. Ten fighters remains two actual
input-producing clients, not ten human peers.

The current-build whole-refusal-disabled-regression run completed with exit 0.
With the blocker flag absent, there were no refusal records, normal periodic
captures published at ticks 343 and 599, and generation 2 -> 4 recovery passed
on the same connection. Boundary 2439 advanced to 3463, local 1093 -> 1097,
with the original 21 scheduled suffix samples for its tick-599 restore:
comparisons (600 through 1200). It passed host verification and native
continuation for 1802 post-replacement inputs, including the extra 600 after
the comparison endpoint. This is a fresh native regression on the same binary,
not a parser-only reuse of earlier evidence.

Additional evidence:
- port/build/tag-online/whole-refusal-ten-7/periodic-verification.json
- Its mid-refresh-verification.json, observer-verification.json,
  whole-live-verification.json, independent comparisons and -export logs
- port/build/tag-online/whole-refusal-disabled-regression-1/periodic-verification.json
- Its corresponding recovery/observer/comparison files and -export logs
- port/build/checkpoint-probe/whole-refusal-ten-result.txt (exit 0)
- port/build/checkpoint-probe/whole-refusal-disabled-regression-result.txt (exit 0)

Commands:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-refusal-first 1200 4 dash-smash --live --periodic --blocker
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-refusal-ten 1200 10 dash-smash --live --periodic --blocker
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-refusal-disabled-regression 1200 4 dash-smash --live --periodic

Milestone: native unsupported-effect refusal, retention and subsequent retry
are now tested end-to-end in these controlled scenarios. The source still has
a prepared initial tick-87 capture, bounded replacement count and tick-900
capture horizon. Each newcomer performs one recovery in one match epoch.
Repeated capture REFUSALS are proven; repeated native spectator RECOVERIES are
not yet proven. Longer sessions, multiple rounds, arbitrary attack/effect
coverage, internet timing, player/custom-character admission and the dedicated
server UI/console/bots/scoring/respawns remain unfinished. Next is removing the
one-recovery fixture restriction and proving repeated recovery without stale
world, input, generation or presentation state. No release changes were made;
release HEAD remains 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844 and nothing was
published to the launcher.

## Repeated spectator recovery, with a bounded longer continuation

The opt-in BT3_CHECKPOINT_REPEAT_RECOVERY_TEST path now permits two safe native
replacement transactions on the SAME spectator socket. After the first commit,
the diagnostic deliberately paces only that spectator by 80 ms per native
observation and requires 128 consumed input rows before the next eligible hold.
The source is not paused and no refresh is forced by a fixture tick: existing
history-pressure, watermark freshness and cached-reserve checks choose both
holds. The pacing is disabled after the second commit. The existing single-
recovery path retains its one-recovery limit when this test flag is absent.

The first whole-repeat-first run passed its first restore but timed out waiting
for the second. The earlier selection rule required the new snapshot boundary
to follow the old cached feed's next missing row. That excluded a snapshot whose
immutable bundled input tail could already cover that row. This run is recorded
as a FAIL, not a repeated-recovery pass.

TcRefresh_BridgedReady now permits that frozen-tail bridge ONLY for the repeat
experiment, retaining context/generation progression, frozen-tail framing,
overflow, live-history availability and transfer-budget margin checks. The
previous TcRefresh_AdvancedReady policy remains unchanged for earlier paths.
The receiver additionally checks its actual already-consumed world position:
the replacement boundary must be at least that position, and the missing row
must still lie ahead. A staged packet cannot rewind the native world. The
refresh-policy ASan/UBSan test covers old strict behavior, bridged coverage,
tail-end rejection, overflow and the forward-world boundary checks.

Comparisons are now segmented around both world jumps, rather than dropping
everything before the final restore. The readers validate all present records,
including earlier prefixes, then require every scheduled sample in explicit,
ordered, nonoverlapping windows. Tests reject malformed prefixes, missing
selected canonical/effect samples, invalid/overlapping/out-of-range windows
and windows containing no scheduled sample. The coordinator saves independent
copies of each published source snapshot and tail while the source runs. No
archived file is read by the game. The received final bytes are compared with
the selected generation's source copy, not whichever later generation happens
to be current. This preserves verification of older pinned connections.

An initial whole-repeat-bridged four-fighter run completed with exit 0 through
tick 1200 on build a4907d2118ce480d: generations 2 -> 3 -> 5, snapshots at
source ticks 87 / 343 / 855, two safe native commits and matching observations
before/between/after them. The corresponding whole-repeat-ten run FAILED its
second recovery: the larger ten-fighter payload needed more transfer margin
than the last tick-855 candidate could retain by the time the old cached feed
expired. The source capture fixture still stopped at tick 900. This exposed a
bounded-source-publication limit; it was not a passing ten-fighter result.

BT3_CHECKPOINT_LONG_RECOVERY_TEST extends only this diagnostic to source
captures through tick 1200 and comparison endpoint 1800 (previous bounds remain
in place when absent). It permits a fourth periodic replacement, normally at
source tick 1111, so a newer transfer-safe checkpoint exists for the larger
payload. Raw observation logs remain explicitly bounded: the extended run uses
128 MiB instead of the existing 96 MiB, with unchanged per-record limits and
full schedule validation. The extended ten-fighter source log was 105335262
bytes, so the previous bound would have rejected it. Legacy snapshot framing
limits and wire packet sizes were not raised. The 12-test continuation-reader
suite passed, including the complete tick-1800 cadence, a missing late sample,
and rejection beyond the new bounded endpoint. Its stale fixed-sample-boundary
assertion was updated to preserve the already-supported between-sample start
behavior while still rejecting missing selected suffix samples.

Complete current-build passes (identity 5b9e20ddbc443fd0):
- whole-repeat-long-ten: ten native fighters, falling-stage objects, source
  generations 2 -> 4 -> 6; snapshot ticks 87 / 599 / 1111. Loads at boundaries
  2467 / 3491 / 4515 and local frames 1121 / 1161 / 1291. Pressure holds were
  logical ticks 106 and 663, yielding native anchors 31 / 51 / 116. Actual
  world reads at staging were 2507 / 3621; each replacement was forward of
  the already-simulated world. Expired cache rows 3069 and 4177 were behind
  oldest rows 3148 and 4180, respectively. The two input/render undo witnesses,
  old-cache checksums and all three native restore transactions passed.
  Comparison windows [87,105], [599,662], [1111,1800] contained 30 matching
  canonical/effect samples. Host endpoint verification passed, then the
  spectator consumed 1978 inputs after its final boundary, including 600
  beyond the compared endpoint, with <=600 cached rows.
- whole-repeat-long-four: four native fighters, source generations 2 -> 3 -> 5
  at ticks 87 / 343 / 855. Source generation 6 was also published later, while
  the spectator remained correctly pinned to 5. Loads were boundaries
  2439 / 2951 / 3975 at local 1093 / 1097 / 1227. Pressure holds were ticks 88
  and 407; anchors 31 / 33 / 98. Actual staged world reads were 2443 / 3081.
  Expired cache rows 2976 and 3640 were behind oldest 2979 and 3641.
  Windows [87,87], [343,406], [855,1800] contained 35 matching canonical/effect
  samples. Both native recovery commits and their undo/cache witnesses passed,
  followed by host verification and 2490 post-final-boundary inputs (600 beyond
  comparison), with <=600 cached rows.

Both long runs exited 0. The original two source players and incumbent spectator
also completed continuation checks; there were still only two source input-
producing clients in the ten-fighter fixture, not ten human clients. Exactly one
newcomer connection received three packets and committed two recoveries. The
source published four replacement generations at interval-selected eligible
states, retained existing pinned streams, and did not restart the room or stop
history production. Files serve independent diagnostics only; receiver loading,
input replay and automatic host verification use the same TCP connection.

Evidence:
- port/build/tag-online/whole-repeat-long-ten-7/repeated-recovery-verification.json
- port/build/tag-online/whole-repeat-long-four-1/repeated-recovery-verification.json
- Their periodic-verification.json, observer-verification.json,
  whole-live-verification.json and state/effect comparison files
- Their source-generation-*.boundary / .inputs / .meta independent copies
- Their -export logs and checkpoint-probe/whole-repeat-long-*-result.txt (exit 0)
- port/build/checkpoint-probe/whole-repeat-first-result.txt (initial FAIL)
- port/build/checkpoint-probe/whole-repeat-ten-result.txt (old horizon FAIL)
- port/build/tag-online/whole-repeat-bridged-1/repeated-recovery-verification.json
- port/tests/tag_checkpoint_refresh.c (ASan/UBSan pass)
- port/tests/tag_checkpoint_observation_windows_test.py (pass)
- port/tests/test_checkpoint_continuation.py (12 tests pass)

Commands:
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-repeat-long-ten 1800 10 dash-smash --live --periodic --repeat
- python port/build/checkpoint-probe/run_whole_native_receiver.py whole-repeat-long-four 1800 4 dash-smash --live --periodic --repeat

Limits: TWO recoveries are proven in controlled same-host, single-epoch stock
fixtures with deliberate spectator slowdown. The first snapshot at 87 remains
prepared; source captures remain capped at 1200 and comparisons at 1800. This
is a longer bounded test, not indefinite-session, multiple-round, internet-loss
or arbitrary-attack/effect coverage. The host fingerprint gate is checked at the
final endpoint; intermediate restored worlds are checked against independent
source observations in their surviving windows. Active-player/custom-character
admission, public server UI/console, bots/scoring/respawns and a release-ready
playable server remain unfinished. The next integration work is lifting the
remaining fixture-only recovery/publication limits and exercising broader
live combat/admission behavior without weakening the existing checks.

The current-build whole-repeat-single-regression run also completed with exit 0.
Repeated-recovery and extended-horizon flags were absent. It retained the prior
strict selection path, generation 2 -> 4 at source tick 599, boundary 2439 ->
3463, local 1093 -> 1097, with one recovery only. Missing old-cache row 2984
had expired (oldest 3131, head 3731). Native input/render undo checks, old-cache
retention, automatic host verification and independent source comparison through
1200 passed; it then consumed 1802 post-replacement inputs (600 beyond comparison)
with a bounded <=600-row cache. This confirms the prior path on the final
5b9e20ddbc443fd0 build, rather than reusing a previous binary's evidence.
Evidence: port/build/tag-online/whole-repeat-single-regression-1/mid-refresh-verification.json,
its associated observer/periodic/comparison files and -export logs, and
port/build/checkpoint-probe/whole-repeat-single-regression-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-repeat-single-regression 1200 4 dash-smash --live --periodic

All development artifacts remain on D:. Release checkout HEAD was verified
unchanged at 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844. No GitHub or launcher
publication was made for this experimental server milestone.

## Streaming recovery budget and live rearm milestone (2026-12-21)

Work continues only on codex/persistent-ffa-prototype on D:. The new
BT3_CHECKPOINT_STREAM_RECOVERY_TEST opt-in removes the lifetime two-recovery
ceiling and periodic publisher generation/logical-tick fixture cutoffs. Existing
single/two-recovery paths retain their limits when the flag is absent. Successful
native transactions reset the per-recovery request budget; failed transactions do
not. Serial, epoch, hash, input-history and transactional undo checks remain.
Unsigned frame headroom and generation-overflow guards still bound valid values.

Removing the lifetime limit first exposed recovery thrashing: the receiver could
request another checkpoint while still catching up. That initial uncapped run
failed and is not a milestone pass. Recovery now rearms only after actual native
input consumption reaches a fresh live watermark with fewer than eight input
rows of lead, with a 30-second catch-up failure timeout. Subsequent pressure still
requires the existing high watermark and cache reserve. Consumer-only diagnostic
pacing stops after three successful recoveries; natural further recoveries remain
permitted. No host pause or reconnect is introduced.

Other failed experiments are retained rather than counted as successes:
- whole-stream-rearmed-ten: the final selected snapshot was too close to the
  comparison endpoint for the old cache-rollover-at-end diagnostic.
- whole-stream-cache-ten: native feed continuation passed, but the endpoint was
  outside the retained live lead bound. It did not pass the admission gate.
- whole-stream-settled-ten: native verification and independent state/effect
  comparisons passed, but the coordinator judged its historical comparison
  stale after reading large diagnostic logs. Cleanup then closed the source.
The cache rollover witness now belongs to actual continued replay. Both streaming
spectators use native host verification and freshness gates; independent file
comparison is historical diagnostics and cannot hold either spectator. The final
follow witness additionally requires fewer than eight rows of fresh live lead.
Legacy coordinator behavior remains unchanged outside streaming mode.

Final Windows build identity: 4d11ee794c24c14f18967e5c6f57f38b190182645b26d6fac5afa715536eeb90.
whole-stream-native-ten completed with exit 0 on this build:
- Ten native fighters; two input-producing source clients, not ten human clients.
- One fresh spectator TCP connection loaded generations 2 -> 4 -> 7 -> 11 at
  source ticks 87 / 599 / 1367 / 2391. Three native restores and their input/render
  undo witnesses passed. Actual staged world reads were 2507 / 4365 / 6187.
- Every recovery rearmed only after catching up: read/head 4101/4108,
  5919/5927 and 7663/7670; watermark ages 38 / 50 / 8 ms.
- Independent canonical/effect windows [87,105], [599,1034], [1367,1945],
  [2391,3000] matched. Both native spectators auto-verified endpoint 8293 and
  resumed without diagnostic release files.
- Fresh spectator continued 1818 rows after its final snapshot, including 600
  beyond comparison; final live read/head was 8893/8894 at age 14 ms. Its cache
  rolled beyond the snapshot boundary and stayed at 600 rows.
- The source continued periodic eligible publication through generation 15,
  source tick 3415, beyond prior fixture caps; pinned older generations survived.
- The coordinator's historical head advanced by 127 rows while diagnostics ran;
  this did not block native verification or continued simulation.

Evidence: port/build/tag-online/whole-stream-native-ten-7/{whole-live-verification,
repeated-recovery-verification,periodic-verification,observer-verification}.json,
its state/effect comparisons, source-generation diagnostic copies and -export
logs; port/build/checkpoint-probe/whole-stream-native-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-stream-native-ten 3000 10 dash-smash --live --periodic --repeat --stream

Clock/rearm boundary checks passed ASan/UBSan. Thirteen continuation unit tests
passed, with explicit 2400/3000 sample schedules and malformed endpoint refusal.
Comparison logs have finite per-run bounds (160 MiB at 3000); per-record bounds
remain unchanged. An earlier four-fighter streaming experiment also exited 0,
but its looser rearm bound is not substituted for final-build regression evidence.

Final-build four-fighter regression whole-stream-native-four also exited 0:
- Generations 2 -> 3 -> 6 -> 10 at source ticks 87 / 343 / 1111 / 2135,
  boundaries 2439 / 2951 / 4487 / 6535, local frames 1093 / 1097 / 2271 / 3547.
- Native rearms read/head 3827/3835, 5469/5476, 6999/7006, ages 13 / 10 / 5 ms.
  Staged world reads 2443 / 4125 / 5763; all three transactions and undo witnesses
  passed. Source kept publishing through generation 15 at tick 3415.
- Matching windows [87,87], [343,928], [1111,1747], [2135,3000]. Both spectators
  auto-verified, continued without release files, and the newcomer consumed 2330
  rows after its final snapshot (600 beyond comparison). Its final live read/head
  was 8865/8866 at age 10 ms; cache rollover witness held at 600 rows.
Evidence: port/build/tag-online/whole-stream-native-four-1 reports, independent
comparisons and -export logs; checkpoint-probe/whole-stream-native-four-result.txt.
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-stream-native-four 3000 4 dash-smash --live --periodic --repeat --stream

Scope remains finite controlled same-host, stock-character, single-match-epoch
proof, with deliberate consumer slowdown. These flags do not provide a public
server mode. The initial tick-87 snapshot is prepared; eligible captures use the
existing supported-state hooks. Arbitrary attacks/effects, indefinite sessions,
round/map changes, internet loss, active player/custom-character admission, menu,
console, bots, scoring and respawns remain unfinished. No launcher release is
created by this milestone. The released gameplay branch remains unchanged.

Final-build whole-stream-legacy-regression exited 0 with streaming mode absent.
It retained exactly two recoveries, generations 2 -> 3 -> 5 at ticks 87 / 343 /
855, and finite publication through generation 6 at tick 1111. Independent state
and effect windows [87,87], [343,406], [855,1800], native undo/render witnesses,
host endpoint verification and 600 additional consumed rows all passed. Final
cache remained 600 rows. This is current-build regression evidence for the old
path, not a reused prior binary result.
Evidence: port/build/tag-online/whole-stream-legacy-regression-1 reports and
-export logs; checkpoint-probe/whole-stream-legacy-regression-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-stream-legacy-regression 1800 4 dash-smash --live --periodic --repeat

git diff --check passed. Release checkout HEAD is still
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844. No GitHub or launcher publication.
Next proof should broaden active combat/effect coverage and supported live
admission behavior; this milestone removes fixture lifetime limits, but is not
an indefinite-session or playable dedicated-server release claim.

## Mixed capture refusal and streaming recovery (2026-12-21)

Next milestone combines the real unsupported-effect refusal fixture with the
streaming recovery path rather than proving each independently. This is stronger
integration coverage; it does not add support for the unsupported effect itself.
The existing native code and build identity remain unchanged. Only private test
configuration, independent event verification and its unit tests changed.

The test driver now permits --capture-blocker with --repeat-recovery only when
--stream-recovery is also enabled. The transparent native flash at source tick
342 expires normally; it is not a fabricated eligibility result. Every attempted
capture must have one outcome: successful publication, an explicit refusal that
retains the actual latest generation, or one terminal capture still collecting
its 256 confirmed input rows when the finite fixture ends. The terminal case is
reported as pending, not counted as a pass/publication. It requires native
preflight/round-trip evidence, a checksum-checked source watermark from the same
run and boundary, insufficient confirmed tail, and no unexplained earlier gap.

The first stricter verifier correctly noticed an unaccounted trailing attempt in
older whole-stream-native-four evidence. Inspection showed it was a terminal
capture before tail confirmation, not a failed restore or publication. The
explicit pending case was added with negative tests so it cannot excuse earlier
gaps, duplicate outcomes or already-published attempts. All 13 event-accounting
unit tests passed. Rechecking prior native-ten, native-four and legacy-regression
reports passed; native-four reports frame 9607 pending and the others report none.

whole-stream-refused-ten exited 0 on build 4d11ee794c24c14f:
- Ten native fighters, two source clients, one incumbent and one newcomer
  spectator; same-host controlled stock combat, single match epoch.
- Five real unsupported capture refusals at source ticks 343,358,373,388,403
  (frames 2979,3009,3039,3069,3099). Generation 2/boundary 2467 remained intact.
  Snapshot/tail rehash, no pending replacement and unchanged RNG checks passed
  each time. Confirmed source heads advanced 2976 -> 3007 -> 3036 -> 3064 -> 3096.
- Eligible publication resumed at tick 418, generation 3/boundary 3129; source
  continued publishing through generation 15 at tick 3490. No terminal pending
  attempt in this run.
- Same newcomer connection completed three recoveries, generations 2 -> 3 -> 7
  -> 10 at ticks 87 / 418 / 1442 / 2210. Each restore rearmed only after native
  catch-up (read/head 4177/4184, 5915/5922, 7837/7845).
- Canonical/effect windows [87,105], [418,1073], [1442,1943], [2210,3000] matched.
  Both spectators auto-verified with the host and resumed without release files.
  Newcomer continued 2180 rows after the final snapshot, including 600 beyond
  comparison, with live read/head 8893/8896 and a rolled 600-row cache.
Evidence: port/build/tag-online/whole-stream-refused-ten-7 reports, independent
comparisons, source-generation diagnostic copies and -export logs;
port/build/checkpoint-probe/whole-stream-refused-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-stream-refused-ten 3000 10 dash-smash --live --periodic --repeat --stream --blocker

whole-stream-refused-standing also exited 0 on the unchanged native build:
- Four native fighters with standing-smash companion action, game camera and
  damaged-stage state (ten-fighter case used dash-smash, free view, falling state).
- Five refusals retained generation 2 at ticks 343..403 while confirmed input
  history advanced. Publication resumed at tick 418, continued through generation
  15 at tick 3490, and reported no unconfirmed terminal attempt.
- Three same-connection recoveries selected generations 2 -> 3 -> 6 -> 9 at
  ticks 87 / 418 / 1186 / 1954. Rearm read/head pairs were 3787/3794,
  5371/5379 and 6957/6964, watermark ages 10 / 4 / 28 ms.
- Independent canonical/effect windows [87,87], [418,906], [1186,1697],
  [1954,3000] matched. Both native spectators auto-verified; newcomer continued
  2692 rows after its final snapshot (600 beyond comparison), reached live
  read/head 8865/8866 at age 9 ms, and rolled a bounded 600-row cache.
Evidence: port/build/tag-online/whole-stream-refused-standing-1 reports,
comparisons and -export logs; checkpoint-probe/whole-stream-refused-standing-result.txt.
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-stream-refused-standing 3000 4 standing-smash --live --periodic --repeat --stream --blocker

Final 13 publication-accounting unit tests passed, as did git diff --check.
The completed milestone proves recovery can coexist with a temporary unsupported
capture interval in these controlled fixtures. It does not serialize the flash,
prove all attack/effect classes, arbitrary battle histories, indefinite sessions,
round/map transitions or internet-loss behavior. Active-player/custom-character
admission and public server UI/console/bots/scoring/respawns remain unfinished.
Release checkout remains unchanged at 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844.
No launcher or GitHub publication. Next work should extend actual supported live
combat/state coverage toward removing the prepared entry requirements.

## Checked source clocks and later first entry (2026-12-21)

The fixed first-whole-checkpoint tick-87 assumption is removed in a new opt-in
BT3_CHECKPOINT_WIRE_CLOCK_TEST path. Periodic whole generations carry their
captured source tick in version-two checked transfer metadata. The receiver
uses that value instead of the environment's source-tick override. Typed packet,
build/data/epoch, snapshot/tail integrity, confirmation and native apply/undo
checks remain. Clock changes must match the native boundary delta (two input
frames per logical tick); invalid clock metadata cannot activate a native world.

Version-one encoding remains byte-compatible when sourceTick is zero. Version
two uses the previously reserved first word at header offset 80, keeps offset 84
reserved, and binds the clock into the header checksum and end acknowledgment.
The clock does not replace the packet's native boundary or authorize admission.
Both versions retain strict bounds, ordering, replay and partial-write refusal.
Refresh policy additionally rejects inconsistent clocks when the prior packet
has a source clock. Existing public Host/Join does not enable this private flag.

Address/undefined-behavior sanitizer tests passed for full-capacity transfer,
legacy format, v2 malformed/zero/out-of-range/reserved fields, checksum corruption,
changed end-bound clock, parity/delta/overflow checks and refresh-clock mismatch.
The Windows build linked successfully with identity
742b187b32b8a7796a77ba0203539460e8906b24503b63a4fef06dfb72fc3ab7.
Thirteen publication-accounting and thirteen continuation Python tests passed.

A new --late-entry-generation test starts the newcomer only after generation 4
or 6 is actually published. It sets the old source-tick override to zero, uses
one checked TCP snapshot and normal catch-up, and does not enable the directed
mid-reapply/pressure/repeated-recovery fixture. Independent verification ties the
first wire clock to the published generation and archived source bytes, requires
one load only, checks real native rollback/apply witnesses, host verification,
continued replay and bounded cache. Diagnostic files do not supply game state.

whole-late-entry-four exited 0:
- Four native fighters; newcomer first received generation 4, source tick 599,
  boundary 3463, local warmup frame 1093. It never received tick-87 generation 2.
- One snapshot, no recovery, no environment source tick. Native round-trip undo,
  render preparation and retained imported state passed.
- Independent source/receiver canonical and effect observations matched from
  the late source state through tick 3000. Both spectators auto-verified.
- Continued 5402 input rows after the snapshot, including 600 beyond comparison;
  live read/head 8865/8866 at age 10 ms; rolled cache remained at 600 rows.
- Producer reached generation 15/tick 3415. Final attempt frame 9607 was explicitly
  reported unconfirmed, not passed, because its confirmed tail was incomplete.
Evidence: port/build/tag-online/whole-late-entry-four-1/{late-entry-verification,
whole-live-verification,observer-verification,periodic-verification}.json,
comparisons, source-generation copies and -export logs;
port/build/checkpoint-probe/whole-late-entry-four-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-late-entry-four 3000 4 dash-smash --live --periodic --stream --entry=4

whole-late-entry-ten exited 0 on the same final build:
- Ten native fighters, standing-smash companion, free view and falling-stage
  state; two source clients, not ten human clients.
- First and only newcomer packet was generation 6 at source tick 1111, native
  boundary 4515, receiver warmup frame 1121. The zero environment override was
  unused; verified v2 metadata supplied the clock. No pressure hold/reapply or
  replacement generation was needed.
- Independent canonical/effect observations matched through tick 3000. Both
  spectators auto-verified and followed; newcomer consumed 4378 input rows after
  the snapshot, including 600 beyond comparison, reached read/head 8893/8894 at
  age 15 ms, and rolled a bounded 600-row cache.
- Producer continued through generation 15/tick 3415, with no pending final
  attempt. Source snapshots and input tails matched received bytes exactly.
Evidence: port/build/tag-online/whole-late-entry-ten-7 reports, comparisons,
source-generation copies and -export logs;
port/build/checkpoint-probe/whole-late-entry-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-late-entry-ten 3000 10 standing-smash --live --periodic --stream --entry=6

These are later FIRST-entry proofs, distinct from restoring another generation
into an already-running spectator. The source still begins with the prepared
fixture, the receiving scene still needs neutral local resource warmup and a
matching stock roster/stage, and the covered snapshots are not arbitrary combat.
Removing the first received tick-87 assumption does not yet remove those other
bootstrap requirements. Cross-clock refresh consistency has sanitizer coverage;
this milestone's new live v2 runs each consume one packet only. Active-player and
custom-character admission, arbitrary effect coverage, round/map changes,
public menu/console, bots/scoring/respawns and release readiness remain unfinished.

Final-build whole-clock-v1-regression exited 0 with wire-clock/streaming flags
absent. It retained the prior v1 path and exactly two recoveries, generations
2 -> 3 -> 5 at ticks 87 / 343 / 855. Independent state/effects matched through
1800, native undo/render witnesses and host verification passed, and the final
spectator consumed 2490 rows after its snapshot (600 beyond comparison), with
600 cache rows. This is regression evidence on the new compiled build.
Evidence: port/build/tag-online/whole-clock-v1-regression-1 reports, comparisons
and -export logs; checkpoint-probe/whole-clock-v1-regression-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-clock-v1-regression 1800 4 dash-smash --live --periodic --repeat

git diff --check passed. Release checkout HEAD remains
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844; no GitHub/launcher publication.
All development payloads remain on D:. Next work can combine the new wire clock
with later recoveries and broaden live bootstrap/state coverage before attempting
active-player admission. These are finite controlled spectator tests, not a
public dedicated-server release or an arbitrary-match bootstrap claim.

## Later first entry composed with wire-clock recovery (2026-12-21)

This milestone composes the previously separate first-entry and repeated-recovery
proofs: the newcomer starts from periodic generation four, advances its native
world, then restores three newer generations on the same TCP connection using
only checked source-clock metadata. The zero source-tick environment override
remains unusable. Every received clock must match an actual published generation,
advance monotonically and advance exactly one logical tick per two input rows.
The existing native clock-consistency guard is exercised through real restores.

The private pacing fixture now observes at least 64 logical updates / 128 input
rows after late entry before deliberately slowing that spectator. Only the
BT3_CHECKPOINT_STREAM_RECOVERY_TEST + BT3_CHECKPOINT_WIRE_CLOCK_TEST + mid-reapply
path does this; ordinary first entry and prior recovery fixtures retain their
behavior. Independent windows must contain complete canonical/effect samples
before, between and after the recoveries. Producer simulation never pauses.

An explicit 3600 comparison endpoint adds room for the late start and three
recoveries. Native and Python diagnostic schedules require 177 canonical samples
on the source; only the 3600 fixture permits up to 192 MiB per observation log.
Per-record bounds, ordinary horizons, live freshness and 600-row caches are
unchanged. This extends a finite test, not an indefinite-session claim.

Ten independent wire-clock-chain unit tests passed, covering missing clocks,
unpublished metadata, repeated/older generations, source tick/native boundary
drift, incorrect minimum generation, bounds and single-entry compatibility.
Thirteen continuation and thirteen publication-accounting tests also passed.
The Windows build linked with identity
1db324d5c56ab7bd757b94fcc57bc2ed419aa81eb834846654ea54418ab1caa6.

whole-clock-chain-four exited 0:
- First entry generation 4 at tick 599/boundary 3463; initial world read reached
  3591 at tick 663 before deliberate pacing. It did not receive the tick-87 state.
- Three same-connection recoveries: generations 4 -> 5 -> 9 -> 12, source ticks
  599 / 855 / 1879 / 2647, native boundaries 3463 / 3975 / 6023 / 7559.
  Actual local loads were 1093 / 1243 / 2529 / 3305; anchors 31 / 106 / 749 / 1137.
- Rearms read/head 4969/4976, 6507/6515, 8031/8038, ages 12 / 18 / 16 ms.
  All three native transactions, input/render undo witnesses, frozen-cache
  integrity checks and independently checked wire-clock changes passed.
- Complete canonical/effect windows [599,672], [855,1496], [1879,2265],
  [2647,3600] matched. Both spectators auto-verified with the host and continued
  without diagnostic release files.
- Final newcomer read/head 10065/10066 at age 10 ms; 2506 rows consumed after its
  last snapshot, including 600 beyond comparison. Cache rolled and stayed at 600.
- Source published through generation 17/tick 3927. One terminal attempt at frame
  10631/tick 4183 was explicitly pending tail confirmation, not counted as passed.
Evidence: port/build/tag-online/whole-clock-chain-four-1 reports, independent
comparisons, source-generation diagnostic copies and -export logs;
port/build/checkpoint-probe/whole-clock-chain-four-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-clock-chain-four 3600 4 dash-smash --live --periodic --repeat --stream --entry=4

whole-clock-chain-ten also exited 0 on the same final build:
- Ten native fighters, standing-smash companion, free view and falling-stage
  state. There are two source input clients, not ten human clients.
- First entry generation 4 at tick 599/boundary 3491. At tick 663, 128 native
  input rows had been consumed before the first hold. Three recoveries loaded
  generations 6 / 9 / 12 at ticks 1111 / 1879 / 2647, boundaries 4515 / 6051 /
  7587. Local loads were 1121 / 1251 / 2093 / 3159; anchors 31 / 96 / 517 / 1050.
- Rearm read/head pairs were 5087/5094, 6853/6861, 8791/8799, ages 31 / 23 / 77 ms.
  Actual world reads at staging were 3621 / 5357 / 7117. All four received wire
  clocks matched published payloads and exact source-clock/native-frame deltas.
- Complete independent canonical/effect windows [599,662], [1111,1530],
  [1879,2410], [2647,3600] matched. Native apply, undo, render/cache witnesses,
  host verification and automatic continued replay all passed.
- Final read/head 10093/10096 at age 14 ms; 2506 rows consumed after the final
  snapshot (600 beyond comparison), with a rolled 600-row cache. Producer reached
  generation 17/tick 3927; terminal attempt frame 10659 was unconfirmed, not passed.
Evidence: port/build/tag-online/whole-clock-chain-ten-7 reports, comparisons,
source-generation copies and -export logs;
port/build/checkpoint-probe/whole-clock-chain-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-clock-chain-ten 3600 10 standing-smash --live --periodic --repeat --stream --entry=4

The shared verifier was also rerun successfully against prior single-entry
artifacts whole-late-entry-four-1 and whole-late-entry-ten-7. This is verifier
compatibility evidence, not a new native run of those earlier cases.

Limits remain controlled same-host stock scenes, single epoch, prepared producer
and matching neutral receiver resource warmup, with deliberate spectator slowdown.
This proves a later FIRST entry and subsequent wire-clock recoveries together;
it does not prove arbitrary attacks/effects, indefinite sessions, internet loss,
round/map transitions, active-player/custom-character admission or server UI,
console, bots/scoring/respawns. It is not a playable launcher server release.

Final-build whole-clock-chain-v1 regression exited 0 with wire-clock/streaming
flags absent. The existing v1 path retained two recoveries, ticks 87 / 343 / 855,
independent state/effect matching through 1800, native undo/cache/render witnesses,
host verification and 600 additional consumed rows after comparison. Final cache
was 600 rows; 2490 rows were consumed after its final snapshot. No wire-clock
pacing or entry witness was required. This verifies compatibility on the new
compiled build, not on a reused earlier executable.
Evidence: port/build/tag-online/whole-clock-chain-v1-1 reports, comparisons and
-export logs; checkpoint-probe/whole-clock-chain-v1-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-clock-chain-v1 1800 4 dash-smash --live --periodic --repeat

git diff --check passed. Release checkout remains at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844. No GitHub/launcher publication.
The next integration work remains reducing prepared resource/source bootstrap
requirements and extending supported actual battle coverage before active-player
admission. All development files and test artifacts remain on D:.

## Descriptor-driven receiver animation resources (2026-12-21)

One fixed prepared-setup dependency is removed behind the private
BT3_CHECKPOINT_SELF_PREPARE_TEST flag: the receiving prototype no longer needs
the source-action diagnostic flag to preallocate animation layers at tick 25.
Its source-action diagnostic accessor is disabled. Any unexpected call to the
scripted layer-preparation entry point fails this test mode instead of silently
warming the storage. Source clients and ordinary paths retain existing behavior.

Before fresh native apply, actual local roster descriptors now drive layer-cache
preparation. All descriptors validate before allocation, both layer slots are
resolved locally, existing buffers are reused, and real RNG snapshots bracket
preparation. This happens before the native restore transaction; process-local
cache allocations are intentional and are not transferred game addresses or
simulation writes. The normal typed snapshot/resource preflight and full native
undo/application checks remain in place. Neutral scene initialization and matching
stock roster/stage assets still must exist; this does not replace those systems.

An actual-code ASan/UBSan test with low-address local memory and a controlled
animation allocator passed: 15 local descriptors / 30 cold layer allocations,
idempotent reuse without more allocations, invalid late descriptor/reserved/work
bounds refusal before allocation, disabled source-action dependency, scripted-path
refusal, legacy isolation and unchanged local native memory. This tests the real
preparer with a mock allocator, not native animation decoding. Native RNG and
render/decoder behavior are covered separately by live runs.

Nine resource-result verifier tests, twelve clock-chain tests, thirteen
continuation tests and thirteen publication-accounting tests passed (47 total).
The resource verifier requires real newly allocated storage on the first load,
zero scripted calls, complete actor/layer counts, allocation reuse on subsequent
loads, one unchanged-RNG witness per preparation, and source/receiver sync.
The earliest whole-generation entry must have independently observed active
effects; idle-only storage preparation cannot satisfy that case.

Windows build identity:
c3381d8f8f570ff71e829f757020a1e9fbf4074d5e93a33e1877b208d86f8e88.
whole-resources-active-four exited 0 on this build:
- Four native fighters with standing-smash companion, game view and damaged
  stage state. First received whole generation 2 at source tick 87 / boundary
  2439, local warmup frame 1093; no source-tick override was used.
- Local storage: four existing layers -> eight layers, four actually added,
  zero scripted preparation calls; RNG unchanged before native transaction.
- The source tick-87 effect summary contained three emitters and three particles.
  Independent canonical/effect observations matched through 3000; both native
  spectators auto-verified and continued without diagnostic release files.
- One TCP snapshot, no recovery; 6426 input rows consumed after that snapshot,
  including 600 beyond comparison, with a rolled bounded 600-row cache.
- Periodic publication continued through generation 15/tick 3415 with no
  unconfirmed terminal attempt.
Evidence: port/build/tag-online/whole-resources-active-four-1 reports (including
receiver-resources-verification.json), comparisons, source-generation diagnostic
copies and -export logs; checkpoint-probe/whole-resources-active-four-result.txt.
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-resources-active-four 3000 4 standing-smash --live --periodic --stream --entry=2 --resources

whole-resources-active-ten exited 0 on the same build:
- Ten native fighters, dash-smash companion, free view and falling-stage state.
  First whole generation 2 was tick 87 / boundary 2467 / local frame 1121.
- First preparation grew 10 existing layer slots to 20 (10 actual additions).
  Each of the three later preparations found/reused all 20 slots with zero
  additions. All four preparations reported zero scripted calls and unchanged RNG.
- Source tick-87 effect inventory had nonzero activity (aggregate six emitters /
  particles). Independent windows [87,150], [599,1011], [1367,1881], [2135,3600]
  matched all canonical/effect observations. Both native spectators auto-verified.
- Three same-connection recoveries: generations 2 -> 4 -> 7 -> 10 at source ticks
  87 / 599 / 1367 / 2135; local loads 1121 / 1251 / 2079 / 3111; boundaries
  2467 / 3491 / 5027 / 6563. Every native apply/undo, input/render cache witness,
  wire-clock progression, recovery budget reset and live rearm passed.
- Rearm read/head pairs 4057/4065, 5791/5798, 7697/7704 (24 / 34 / 8 ms).
  After the final snapshot it consumed 3530 input rows, including 600 beyond
  comparison, with a rolled <=600-row cache and current live follow.
- Producer reached generation 17/tick 3927. Terminal attempt frame 10659 was
  explicitly pending tail confirmation, not counted as a published checkpoint.
Evidence: port/build/tag-online/whole-resources-active-ten-7 reports, comparisons,
source-generation diagnostic copies and -export logs;
port/build/checkpoint-probe/whole-resources-active-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-resources-active-ten 3600 10 dash-smash --live --periodic --repeat --stream --entry=2 --resources

This broadens receiver bootstrap coverage to independently observed active-effect
state at the first whole generation, with actual cold storage, plus repeated
restoration at the ten-fighter capacity. It does not add new beam/rush/ultimate
codecs or prove arbitrary effect classes. Exact entry-effect activity is reported
as unknown when that tick is not on the independent audit cadence.

whole-resources-late-ten exited 0 on the same build:
- Cold receiver first entered generation 6 at tick 1111. It allocated ten
  missing layer slots (10 -> 20), with zero scripted preparation calls and
  unchanged RNG. One snapshot, no directed recovery.
- Independent source/receiver canonical and effect observations matched through
  3000; native host verification and automatic continued replay passed. It
  consumed 4378 rows after the snapshot (600 beyond comparison), cache <=600.
- The exact entry tick 1111 is not on the independent audit cadence, so its
  entry-effect activity is explicitly null/unknown; no idle/active claim is made
  for that exact boundary from this audit.
Evidence: port/build/tag-online/whole-resources-late-ten-7 reports, comparisons
and -export logs; checkpoint-probe/whole-resources-late-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-resources-late-ten 3000 10 standing-smash --live --periodic --stream --entry=6 --resources

Final-build whole-resources-v1-regression also exited 0 with self-preparation
and wire-clock modes absent. It retained the prior fixed-warmup/v1 behavior and
two recoveries, generations 2 -> 3 -> 5 at ticks 87 / 343 / 855. Independent
canonical/effect observations matched through 1800; native rollback/render/cache
witnesses, host verification, 600 further input rows and bounded cache passed.
Evidence: port/build/tag-online/whole-resources-v1-regression-1 reports,
comparisons and -export logs; checkpoint-probe/whole-resources-v1-regression-result.txt.
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-resources-v1-regression 1800 4 dash-smash --live --periodic --repeat

git diff --check passed. Release checkout remains unchanged at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844. No GitHub/launcher publication.
All dev artifacts remain on D:. The next prepared dependencies include neutral
scene/stage-pool initialization and the prepared producer fixture; actual broader
attack/effect classes, active-player/custom-character admission and server
menu/console/bots/scoring/respawns remain incomplete. This milestone is one
specific prerequisite reduction, not arbitrary-battle or release readiness.

## Readiness-driven receiver scene without fixture seeding (2026-12-21)

The opt-in BT3_CHECKPOINT_MINIMAL_SCENE_TEST path now bypasses the receiver's
scripted first-tick pose placement/action request, tick-26 pose offset, artificial
shot creation and stage damage/debris fixture creation. Matching map/roster assets
still load through the engine. Instead of waiting for the diagnostic tick 30, the
receiver checks actual local roster, stage/navigation/debris, effects and render
bindings, native global-task eligibility and unchanged RNG. Readiness uses typed
read-only captures/preflight and does not apply incoming state. A finite 120-tick
fixture deadline refuses unsupported initialization rather than forcing readiness.

The on-demand animation-buffer preparation remains before native apply. Once
ready, the same complete checked snapshot transaction, input binding, render undo,
host verification and catch-up gates run. A separate opt-in clock helper permits
an earlier positive local anchor; old bounded/streaming helpers retain their
existing minimums. Independent recovery verification now reads the actual first
anchor instead of assuming 31. Minimal-scene tests require zero artificial
receiver history, an initially unchanged map/empty debris history, a genuinely
different incoming physics history, native RNG witnesses and complete sync.

The first build stopped before linking because the new native readiness check
needed the particle-manager type include. Adding battle/eft_u.h fixed it. The
partial build resumed only after checking the unchanged source baseline and that
only the three logged GS objects had changed; all changed native/GS modules were
then compiled and a complete new manifest linked. The helper's strict aggregate
object-digest guard was restored after successful build. No partial build was
used as passing gameplay evidence.

Final Windows build identity:
790169fa08f9a4ce424865881ff729a5475ff51350b1f30d7bc3cc39e083460d.
Nine new readiness-result tests passed; existing resource (9), wire-clock (12),
continuation (13) and publication (13) tests passed (56 Python tests total).
Early-anchor boundary/modulo and unchanged-output refusal tests passed ASan/UBSan.

whole-scene-unseeded-four exited 0:
- Receiver was ready at logical tick 1, first local anchor 2 / native frame 1035
  (former fixture anchor 31 / native frame 1093). This removes 29 diagnostic
  warmup ticks in the fixture; end-to-end wall-clock join time was not benchmarked.
- Its 17 map objects were unchanged; debris used/active counts were both zero.
  The source whole generation 2 at tick 87 / boundary 2439 contained four used
  debris slots (all inactive at that point), plus its prepared damage history.
- Cold animation storage grew 4 -> 8 with four actual additions, no scripted
  preparation calls, and unchanged RNG. First whole state had nonzero audited
  effect activity. Complete canonical/effect observations matched through 3000.
- One snapshot, no recovery; both native spectators auto-verified and followed.
  Newcomer consumed 6426 rows after the snapshot (600 beyond comparison), with
  bounded <=600-row cache. Periodic source publication continued through gen 15.
Evidence: port/build/tag-online/whole-scene-unseeded-four-1 reports (including
minimal-scene-verification.json), comparisons and -export logs;
checkpoint-probe/whole-scene-unseeded-four-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-scene-unseeded-four 3000 4 standing-smash --live --periodic --stream --entry=2 --resources --minimal

whole-scene-unseeded-ten also exited 0:
- Ten native fighters, two source input clients, dash-smash companion and the
  source falling/destruction fixture. Receiver again started ready at tick 1,
  anchor 2, native frame 1063 instead of prior 1121; unchanged 17-object map,
  empty debris history, no scripted pose/stage/shot preparation.
- The incoming tick-87 snapshot contained 20 used debris slots and one changed
  object state. Active debris count was ZERO at capture: this proves destroyed
  stage/free-list history reconstruction, not live falling-body restoration.
- Four received clocks / three same-connection recoveries: generations 2 -> 4
  -> 7 -> 10 at source ticks 87 / 599 / 1367 / 2135. Local loads were 1063 / 1193
  / 2025 / 3091; logical anchors 2 / 67 / 483 / 1016. Native apply/undo, binding,
  render/cache witnesses, rearm and wire-clock consistency all passed.
- Initial layer cache grew 10 -> 20, followed by three zero-allocation reuses.
  Complete independent windows [87,150], [599,1013], [1367,1898], [2135,3600]
  matched. Both spectators auto-verified and continued 600 rows beyond comparison;
  newcomer consumed 3530 rows after the final snapshot, cache <=600.
- Producer reached generation 17/tick 3927; terminal attempt frame 10659 was
  explicitly pending its confirmed tail, not a passed publication.
Evidence: port/build/tag-online/whole-scene-unseeded-ten-7 reports, comparisons
and -export logs; checkpoint-probe/whole-scene-unseeded-ten-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-scene-unseeded-ten 3600 10 dash-smash --live --periodic --repeat --stream --entry=2 --resources --minimal

Final-build whole-scene-v1-regression exited 0 with minimal-scene, self-resource
and wire-clock flags absent. Original scripted setup and two v1 recoveries stayed
intact (ticks 87 / 343 / 855). Independent state/effects through 1800, native
apply/undo/render/cache checks, host verification and 600 additional consumed rows
passed, with cache <=600. This is current-build regression evidence.
Evidence: port/build/tag-online/whole-scene-v1-regression-1 reports and -export
logs; checkpoint-probe/whole-scene-v1-regression-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-scene-v1-regression 1800 4 dash-smash --live --periodic --repeat

Scope: normal engine asset/scene initialization is still needed; the receiver
fixture seeding and fixed 30-tick wait are bypassed only in this tested private
path. Producer capture still depends on its prepared fixture. Arbitrary maps,
attack/effect classes, genuinely in-flight stage destruction, active-player and
custom-character admission, public menu/console, bots/scoring/respawns, multiple
rounds and internet-loss behavior remain incomplete. No playable launcher server
release is claimed. Release checkout is unchanged at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844; no GitHub/launcher publication.
All development files and test artifacts remain on D:.


## Native producer spawn poses (current isolated milestone)

Private BT3_CHECKPOINT_NATURAL_PRODUCER_TEST with boundary/disc gates now skips
only case-103 tick-one BtlChar_Place, ClearQueue and forced idle requests on
source clients. The normal engine starting pose/action remains. Importers and
observers cannot enable this source bypass. Receiver minimal-scene/resource
checks remain unchanged. Normal gameplay and earlier diagnostic modes keep their
existing paths when the flag is absent.

Removing the forced pose exposed an early eligible whole capture at logical tick
57, not the prior fixture's 87. Diagnostic checks now derive this mode's initial
clock from the publication and independently require its frame boundary to equal
initial input-history boundary + 2*(tick-30); wire clocks, canonical/effect state,
subsequent generation deltas and publication accounting still validate. Earlier
modes retain their tick-87 assertions. There is no fabricated tick-87 packet and
no change to live capture, confirmed history or transport for this clock change.

Build source bb273d145f36de3050237c365063a0cfb2c7a8e6ac0252ab50f4287cd414f0c5;
Windows identity d3f9192f79b9893d25ae8a543d5d4b07c3d8291a513fba86904cbcbc92e0584b.
The strict source/object manifest checks and Windows link passed.

Two exploratory four-fighter attempts did NOT pass: whole-native-producer-four
hit the original coordinator/runtime tick-87 assumptions; -four-v2 matched native
state and effects but still failed the final runtime tick-87 assertion. These
are retained failure evidence, not passing runs. Identical first-tick witnesses
may repeat under rollback; conflicting or missing witnesses are rejected.

whole-native-producer-four-v3 exited 0 with all native and independent checks:
- Both source clients retained four nonfixture native spawn poses; no initial
  fixture placement/idle request. This reports the initial spawn bypass only,
  not absence of later directed test actions.
- Whole generation 2: tick57, boundary2379. Effect activity count10 (four
  emitters and six particles); source stage has four used inactive rigid slots.
- Fresh receiver ready tick1/anchor2, local frame1035; untouched 17-object map,
  no fixture shots/debris/damage. Cold layer storage4->8 with RNG unchanged.
- Full source/receiver state and effect observations matched through3000;
  both spectators passed automatic host verification. Newcomer continued600
  consumed rows beyond comparison (6486 delta total), cache<=600.
- Periodic publications2..15, ticks57..3385; one terminal attempt9547 remained
  pending its confirmed tail and is explicitly not counted as publication.
Evidence: port/build/tag-online/whole-native-producer-four-v3-1 reports and
-export logs; checkpoint-probe/whole-native-producer-four-v3-result.txt (exit0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-native-producer-four-v3 3000 4 standing-smash --live --periodic --stream --entry=2 --resources --minimal --natural

This is a partial producer dependency reduction. Directed shot creation, attack
requests/layer warmup, artificial617-frame history, initial nine-sample archive,
scripted map changes and the current test mode are STILL required. No arbitrary
producer or active-player live join is claimed. Server menus, bots, scoring,
respawns and broad attack/map coverage remain pending. No launcher publication.


### Missing fighter FX requests exposed and repaired

The first ten-fighter native-spawn run (whole-native-producer-ten) exited 1 on a
real canonical mismatch at tick 57/group aura-glow/byte 140771 (second differing
byte 140780). Both source peers and the transmitted packet had actor 2 current and
previous effect-request bit 58 set; the restored receiver had zero. The combined
WholeAura adapter applied numeric aura/glow pools but omitted the 18 fighter
request bytes already present in the frame. This failure was not waived or
excluded from the comparison. Evidence includes aura-request-diagnosis.json and
retained source/receiver binary groups in whole-native-producer-ten-7.

Port_CheckpointWholeFx now validates the complete glow frame and every local
fighter descriptor, remembers all 18-byte ranges before writes, applies them
inside the enclosing undo transaction and verifies them before commit. It also
checks them on prepared-source round-trips. Invalid context/bindings reject;
apply outside an active undo transaction is refused. No packet schema, gameplay
FX generation or normal-room path changed. Glow task construction/metadata is
still constrained by the existing compatible local bindings; this does not
claim general unprepared task reconstruction.

The real adapter passed ASan/UBSan tests with 1/4/10/15 actors, current/previous
requests, no-undo rejection, late invalid descriptor/alias refusal without
writes, bad lengths/counts, rollback and commit. New diff diagnostics name the
actor, native offset, current/previous request byte and changed effect bits;
full byte comparisons remain intact.

Final build source 51e6250a845b26bbb975b46c424b28144f98d4069b0014c2b911d88f00336abc;
Windows identity 7e94e4facbba6e74cf5d66c1b008156bf93080fba053d4a0da613defcf3052ff.
Strict manifest validation and Windows build/link exited 0.

whole-native-producer-ten-fx exited 0 on this build:
- Both producers retained 10 native spawn poses and starting actions. First
  whole generation 2 was tick 57/boundary 2407; cold receiver ready 1/anchor 2,
  local native 1063; no receiver pose/stage/damage/shot fixtures.
- Incoming source had 20 USED and 20 ACTIVE rigid bodies at tick 57, unlike
  the older tick 87 fixtures with zero active bodies. Complete supported rigid
  observations matched through the first replay window; no arbitrary-stage
  destruction claim is made. Source effect activity was 10.
- Three same-connection recoveries: generations 2 -> 4 -> 7 -> 10; source ticks
  57/569/1337/2105; boundaries2407/3431/4967/6503. Local load frames
  1063/1193/2049/3159. Independent windows[57,120],[569,995],[1337,1890],
  [2105,3600] matched all seven canonical groups and effect inventories.
- Both native spectators automatically verified; undo/fault, bindings, render
  queue, clock chain and recovery rearm passed. First layer cache 10 -> 20;
  subsequent three loads allocated zero, with unchanged RNG throughout setup.
- 600 more consumed rows after the final comparison; delta 3590 after the final
  packet, cache<=600. Publications 2..16 reached tick 3641; terminal attempt 10087
  was pending its confirmed tail, not counted as a successful publication.
Evidence: port/build/tag-online/whole-native-producer-ten-fx-7 reports/-export
logs and checkpoint-probe/whole-native-producer-ten-fx-result.txt(exit0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-native-producer-ten-fx 3600 10 dash-smash --live --periodic --repeat --stream --entry=2 --resources --minimal --natural

Final-build whole-native-producer-four-fx also exited 0. It reproduced native
spawn retention on both clients, active effect count 10 at tick 57/boundary 2379,
receiver readiness tick 1/anchor 2 and cold layers 4 -> 8, with unchanged RNG.
All supported state/effect observations matched through 3000; both spectators
verified automatically and continued 600 more consumed rows with cache <=600.
Periodic generations 2..15 published; terminal attempt 9547 remained unconfirmed.
Evidence: whole-native-producer-four-fx-1 reports/-export logs and
checkpoint-probe/whole-native-producer-four-fx-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-native-producer-four-fx 3000 4 standing-smash --live --periodic --stream --entry=2 --resources --minimal --natural

All 75 Python verification/diagnostic tests passed, alongside the real FX adapter
sanitizer test. The initial source pose requirement is removed in the private
path, but scripted shots/stage/actions, initial archive/history setup and matching
local aura/glow task bindings still limit coverage. No public dedicated server or
active-player admission is claimed. The released checkout remains at
6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844; no GitHub or launcher publication.

Final-build whole-native-producer-v1-regression exited 0 with the new producer,
minimal-scene, receiver-resource and wire-clock flags absent. The original tick87
capture, prepared scene and v1 clocks remained intact; both source clients and
spectators passed native verification and full supported comparisons through
1800, including two recoveries and 600 subsequent consumed rows, cache <=600.
Evidence: whole-native-producer-v1-regression-1 reports/-export logs and
checkpoint-probe/whole-native-producer-v1-regression-result.txt (exit 0).
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py whole-native-producer-v1-regression 1800 4 dash-smash --live --periodic --repeat

Next producer work: remove the artificial history/initial archive dependency and
replace directed scene construction with read-only normal-battle capture, while
retaining independent state/effect comparisons and safe unsupported-state
refusals. No tests remain running after these completed milestone checks.


## Direct producer: no initial archive or artificial history prerequisite

The private BT3_CHECKPOINT_DIRECT_PRODUCER_TEST path now starts a confirmed input
ring from the running battle at logical tick 1. Its separate origin context has
no snapshot hash and is never published as a packet. The first eligible complete
post-update whole packet becomes real wire generation 1 only after normal schema,
hash, confirmation and 256-row tail checks. No synthetic generation, generic
initial snapshot, nine-sample archive or 617-frame source lead-in is required.
The existing first-capture lower bound is still logical tick 31; this is not a
claim of zero load time, immediate joining or a measured end-to-end latency gain.

The native source branch bypasses directed shot creation, roster/action/layer
warmup, stage damage/destruction setup and initial archive export. It captures
normal loaded stock scenes. The minimal-scene receiver and descriptor-driven
resource preparation remain in use. Prepared/v1 startup stays available with the
new flag absent. Input history is initialized once for the current epoch, then
retained monotonically across whole publications. These tests cover one battle
and epoch per run; multi-round/map-change restart lifecycle is not proven.

Periodic publication now accepts generation 1 in this path while retaining the
old minimum generation 2 in the prepared path. Source tick derives from the live
origin, rather than an assumed tick-30 initial archive. The diagnostic watermark
continues describing the first real published whole generation and waits until
its actual history range satisfies the existing watermark contract; the marker
is not used as a native admission/restore gate. Later receiver clocks come from
the verified v2 wire metadata, not an environment tick or archived future state.

New independent driver: port/tests/tag_checkpoint_direct_producer.py. It starts
an actual host, guest and fresh spectator, archives publications only for later
comparison, and supplies no source archive to the game. It checks publication
serials starting at 1 and their native-frame/logical-tick correspondence, all
seven supported canonical groups, effect inventories, native automatic host
verification, continuing source advancement and 600 further consumed rows with
cache <=600. The input variant must show nonzero rollbacks on BOTH original
clients. A passing result is written only after the native harness exits 0.

Final Windows source f36443c180f2d20299877db4135928d3a5103982c2d74e34966af1af3201ddf0;
build identity 033ccda411d8c7c7f3e1af876f0d220708c27dbab2962f491eca0693011df571.
Strict source/object manifest validation and the Windows build/link passed.

Native evidence on this build:
- direct-producer-four exited 0 (idle input baseline). Both source origins were
  native frame 1033 / logical 1, archive=0/history_wait=0. First whole generation 1
  was native 1093 / logical 31. All 97 state and effect samples through 1200
  matched on source peers and the new spectator. Generations 1..6 published;
  newcomer consumed delta 2938, including 600 beyond comparison, cache 600.
  Source advanced 588 native frames after comparison. This baseline did NOT
  exercise rollback, because its inputs remained unchanged.
- direct-producer-four-inputs exited 0 with changing input tags and delayed
  delivery. Same real first generation/tick/frame, exact state/effect matching
  through 1200, native automatic verification, cold local layer setup and no
  initial source fixtures. Each original peer recorded 36 rollbacks. Six periodic
  publications, consumed delta 2938/cache 600, source advanced 589 frames after
  comparison. Changing tags exercise input correction/rollback; they are not a
  claim of active movement, attack or effect coverage.
- direct-producer-ten-late-long exited 0. Ten fighters and two input clients;
  origin native 1061/logical 1, first real generation 1 at native 1121/tick 31.
  New spectator arrived after generation 4 at native 2657/tick 799. All source
  observations from 31 through 2400 matched; recipient observations from the
  next scheduled sample 810 through 2400 matched all seven groups and effects.
  Native host fingerprint verification passed. Both source peers recorded 36
  rollbacks. Generations 1..10 published, first/last ticks 31/2335; newcomer
  consumed delta 3802, 600 beyond comparison, cache 600; source advanced another
  588 frames after comparison. No damage, active projectiles or stage debris
  were deliberately prepared in these new direct-source runs.

A shorter direct-producer-ten-late attempt exited 1 and is retained as failure
evidence: joining from tick 799 with the endpoint at 1200 reached restore but
failed the existing live-freshness check (target next=3460, head=3824). The longer
run extended the observation horizon to 2400; no freshness, ring size, timeout or
native admission guard was relaxed. It is not treated as a completed join pass.

Evidence directories: port/build/tag-online/direct-producer-four,
direct-producer-four-inputs, direct-producer-ten-late-long; each has command.json,
runtime.log, direct-verification.json, source-generation packets, and clients
native logs. direct-producer-ten-late contains the rejected short-endpoint run.
Commands: python port/tests/tag_checkpoint_direct_producer.py --data port/build/checkpoint-probe/editor-data --label direct-producer-four-inputs --end 1200 --fighters 4
python port/tests/tag_checkpoint_direct_producer.py --data port/build/checkpoint-probe/editor-data --label direct-producer-ten-late-long --end 2400 --fighters 10 --entry 4

Scope remains a private source-room stock spectator experiment. Asset loading,
matching local effect/resource bindings and the current diagnostic entry mode
are still required. Arbitrary attacks/effects, multi-round/map changes, loss and
internet coverage, player/custom-character live admission, server menu/console,
bots, scores and respawns remain incomplete. No launcher build is claimed or
published; the released gameplay checkout is untouched.

Final-build direct-producer-legacy-regression exited 0 with the direct-producer,
wire-clock, self-resource and minimal-scene flags absent. Original prepared/v1
first whole tick 87 and both same-connection recoveries remained intact. All
seven canonical groups and effects matched through 1800 (recovery windows
[87,87], [343,406], [855,1800]); native continued replay consumed 600 further
rows, cache <=600. Evidence: port/build/tag-online/direct-producer-legacy-regression-1
reports/-export logs and checkpoint-probe/direct-producer-legacy-regression-result.txt.
Command: python port/build/checkpoint-probe/run_whole_native_receiver.py direct-producer-legacy-regression 1800 4 dash-smash --live --periodic --repeat

All 85 Python verification tests passed. All four completed native runs exited
0; the shorter rejected ten-fighter attempt remains recorded separately. The
release checkout is still 6299e7bb8e2caaf3cbe9dfb0156ef4b49af25844. No GitHub or
launcher publication. All development artifacts stay on D:. No tests are left
running after these completed checks.

## Direct producer with combat inputs

Use the direct producer driver with --combat. Two stock players send scheduled
side movement, Triangle and Square over ordinary delayed input packets. Other
fighters stay parked, although they can be hit. The spectator receives only
the confirmed controls. Case 103 used to force neutral input even for humans.

The ordinary EftKiBlast tasks in per-actor lists 1 and 2 are separate from the
global EftDisc pool. Effect audit type 5 records actor, list, slot, life, flags,
position, direction, radius and mask. Summary value 8 counts these records.
The verifier compares complete inventories and requires positive remaining
life in at least one spectator sample. Unsupported live EftKiBlast and
EftKiBomb tasks block capture. A join can replay shots fired after a safe
boundary. This does not serialize those active pools at arbitrary boundaries.

Development failures under port/build/tag-online were retained. combat-live-a
showed parked inputs. combat-live-b captured attacks but the disc-only counter
missed them. combat-live-c matched through 1200 but failed final log checks.
Standalone emitter inspection rejected a combined impact graph even though
whole packet preflight and staging succeeded. Direct mode now checks the
pending packet context and rehashes the previous published generation in
this case. The runtime still rejects FAIL logs.

Windows build identity 19067d50a296aca0385567c5baec977015c206d967a104278b63285ab4c97ee9.

- combat-live-d (--combat --fighters 4 --end 1200) exited 0. Generation 1
  at tick 31. All 97 state/effect samples matched, with 13 positive-lifetime
  shot samples from tick 49 to 960. Host/guest reported 47/46 rollbacks.
  The combined staging check passed at frames 2629 and 3141. At 3653
  capture was refused with generation 5 intact, then generation 6 published
  at 3683. Continued 600 additional rows, cache 600.

### Later combat entry and fighter history

- combat-ten-late (--combat --fighters 10 --entry 3 --end 2400) failed closed
  after replay from 543. All seven previously measured groups agreed at 600
  but the new shot observation found different position and direction. The
  fighter manager has its own BtlChar_Rand sequence, used in BtlFx_FireKiBlast.
- combat-ten-roster added the fighter manager frame and RNG. The shot at
  600 matched exactly. The next hit still diverged by 630. BtlActB_NextVariant
  cycles animations based on previous hits, independently of the RNG.
- TCCTRL03 stores the 30-bit frame, random state below 150889 and two bits
  per fighter for that reaction cycle in header words 36, 40 and 44. Checked
  before apply, restored within existing whole undo. Old diagnostic streams
  remain readable offline. Native participants require a matching build.

Build ddbe1dabdf3be8f3a907e80a3eb348937d1ed7a8cca5931a3cc31ae678b95b31
passed combat-ten-cycle, identical options to combat-ten-late. Generation
3 arrived at source tick 543. Packed reaction cycles matched at 600 (88)
and 630 (92). All 137 source pair and 62 spectator state/effect samples
matched through 2400, with 11 spectator samples containing live shots.
45 rollbacks per source, 10 publications, 4314 input frames consumed with
a 600-row cache, including 600 frames after verification. Exit 0.

Reproduce with the matching Windows executable and local editor data

    python port/tests/tag_checkpoint_direct_producer.py --data port/build/checkpoint-probe/editor-data --label fresh-combat-ten --combat --fighters 10 --entry 3 --end 2400

The 113 Python checks and the ASan/UBSan control codec test passed.
Scope is one machine, two scripted pad producers, other actors parked,
a fresh read-only spectator and one stock stage. No human input handoff,
custom asset admission, arbitrary attacks or internet play proven here.

Final build regression combat-four-cycle (--combat --fighters 4 --end 1200)
exited 0. All 97 observations agreed through tick 1200, including 13 with
positive-lifetime shots. Generation 1 entry, six publications, 47/46
rollbacks, 2938 input frames consumed and 600 rows retained.

## First verified remote control of a reserved fighter

Private case 103 only. Run the direct producer script with --seat and
--fighters 10 --entry 3 --end 2400. BT3_CHECKPOINT_SEAT_TEST reserves
the host's existing fighter zero. The host still owns the normal input
stream. Only after checkpoint proof acceptance can the one bootstrap
connection receive a ticket. Control starts 60 native frames after offer.
The newcomer sends six pad bytes per frame up to 24 frames beyond the
feed head. Host filters pause/select, rejects old or excessive frame
leads and wrong tickets, and supplies neutral input on missing frames.
BT3_CHECKPOINT_SEAT_SCRIPT on watch0 supplies Triangle and movement.
Manual controller sampling has not been tested.

Build 8fd30749ef9149c98ffaa7a1b9e75e7ddb325aacefc7da7fd907e2ffd69229c5.
relay-ten-b exited 0. Generation 3 tick 543, 62 spectator samples through
2400 before handoff. Activated at 5927, first Triangle 5937, 60 Triangle
frames. Host and newcomer matched 50 unique action 0xAE frames on the
source clock. Continued 600 confirmed frames after verification.
relay-four-a passed but logged feed rejection after the harness killed
the host. Direct harness now closes watch0 first and checks final logs.

Scope is separate processes on one machine. Post-handoff comparison
covers the ki action frame set, including logged rollback observations.
Full state comparisons stop at pre-handoff verification. No new player
mask bit or actor spawn. Needs independent seat allocation, repeated
departures, real controller latency and full post-handoff state tests.
relay-four-final exited 0 with 97 pre-handoff samples, start 3497, first Triangle 3507 and 46 matching action frames. Both final runs passed the shutdown check.

## Independent third controller

The private --independent option preallocates controller 2 on the first
unowned stock fighter in the battle setup copy. The two-player lobby stays
unchanged. The host supplies neutral input outside the verified window and
forwards the third stream through the existing confirmed history. Scripted
Select releases control after 360 frames. The reader stays connected.
No dynamic spawn, arbitrary seat selection or disconnect/rejoin proof.

independent-four-a passed on the initial build. All three processes matched
20 newcomer and 13 host action frames. The initial implementation discarded
queued inputs on receipt of an early release. Build 4601a58630225623 delays
release to the requested frame. independent-ten-final (--independent
--fighters 10 --entry 3 --end 2400) exited 0. 62 newcomer samples matched
before control. From 5930 to release at 6290, 36 Triangle inputs were relayed.
Post-handoff observations through 6459 matched across three processes
(30 newcomer and 10 host ki action frames, guest independently checked
from retained logs). These are action observations, not full world proof.
independent-four-final passed the automated three-process check on the corrected build. Start 3498, release 3858, 173 further input frames, 20 newcomer and 13 host action frames.

## Abrupt disconnect and fresh re-entry

rejoin-four-c (--rejoin --end 2400, four fighters, build 4601a58630225623)
exited 0. The harness terminated watchEarly during a ki attack. Host detected
departure at 3651, retained the original match and accepted watch0 from
generation 5 tick 1055. All 45 replacement samples matched through 2400.
Ticket 2 activated at 5901. Three processes matched 30 remote and 10 host
attack frames. Released at 6261 with 170 further frames. Earlier runs a/b
failed harness assertions on finishing animation and connection log scope.
This exercises existing relay behavior on one PC, not a menu-driven return,
edited character reload, identity recovery or general repeated admission.

### Ticket-scoped custom package staging (standalone)
Linux ASan/UBSan tag_live_warrior.cpp passed with one Slot 01 mixed-body
fixture (editor-data mods copied into temporary BT3_DATA, mod.txt white=Slot 01,
BT3_WARRIOR_MODELS and BT3_WARRIOR_NATIVE_{HEAD,BODY}_TEST enabled).
Link like warrior_net_recipe.cpp plus tag_live_join.c. The initial rebuild
matched byte-for-byte. A simulated rename in the exported package on ticket 2
rejected the old recipe and stale chunk, then accepted exact fallback bytes.
No live registration or transport yet. Keep the room manifest separate, verify
all peers before admission, and run expensive generation outside simulation.

### Custom selection confirmation before admission
Standalone sanitizer fixture with three simulated acknowledgements, a synthetic
checkpoint and synthetic proof passed through scheduled input activation.
Require a fresh ticket whenever membership changes, including replacement in
the same slot. The transport must derive peer indices from connections.
Live seat_offer remains stock-only. No live fighter replacement tested here.

### Live confirmation probe with preloaded custom packages
Three Windows processes on one PC, separate local files. Run
port/tests/tag_checkpoint_direct_producer.py --data port/build/checkpoint-probe/editor-data
--independent --warrior port/build/checkpoint-probe/slot.wnp --label <new-label>
using a local WarriorNetPack_ExportLocal package (form 0 costume 0).
Add --fighters 10 --mismatch port/build/checkpoint-probe/edited.wnp for
a second valid package (first Slot 01 name changed to Slot 02).
Files stay outside git. Both runs compared 97 supported state and effect
samples per receiving process through tick 1200 before takeover.
- ffa-ack-four-a: challenge 3438, both replies confirmed 3439, third
  controller active 3499, 20 matched action frames, release 3859.
- ffa-mismatch-ten-a: host denied at 3467, continued 601 frames with
  no seat offered. Host and guest rolled back in both tests.

Opt-in test only. Digest agreement is a compatibility check, not proof of
honest clients. Uses fixed bundle/generation 1 and a fresh offer serial.
Admission still drives an existing stock fighter. Package distribution,
retry after mismatch, coordinated resource registration and activation,
and post-activation full state checks remain open.

### Live recipe relay and reserved custom fighter
Private case 103, single newcomer, one recipe packet (up to 4032 bytes),
form 0 costume 0. Use the independent direct producer driver with --warrior
<package> --recipe <recipe>. Only watch0 supplies the upload. Receivers
rebuild on a worker, request ordered full chunks on mismatch, validate the
full digest and selection, then allow checkpoint delivery. --fallback
asserts that both hops needed the fallback; it does not force the request.
--reserved separately installs the same trusted local package into each
temporary session before simulation. The replayed roster is immutable;
a different incoming digest cannot take over the reserved fighter.

Windows localhost, three processes, two original players, four fighters:
- live-recipe-a: 1198-byte recipe reconstructed 5597218 bytes on host and
  guest while advancing 39 and 38 frames. Stock relay passed.
- live-fallback-a: exported name edit, old recipe, both full transfers
  verified, newer snapshot at tick 543, stock handoff passed.
- live-reserved-a and b: mixed Slot 01 with extra SS2 body effect failed
  the proof. First run matched tick 31 then RNG differed at 32, aura at 33,
  fighter at 50. Host and guest agreed. Do not suppress these checks.
- live-simple-a: generated a temporary copy without the bodyfx field,
  1165-byte recipe, real reserved session character 512, 97 supported
  samples through tick 1200, control at 3500, 30 matching attack frames,
  release 3860. Host/guest rollbacks 47/46.
- live-simple-fallback-a: same reserved package with stale 1198-byte
  recipe, full transfer on both hops, newcomer matched 22 samples through
  1200 from later checkpoint, control at 3499 and 30 matching attack frames.

The scripted harness terminates the clients and can leave session folders
in isolated editor-data. No arbitrary hot swap, multiple simultaneous offers,
retry after disconnect, large recipe fragmentation or remote WAN proof.
Next investigate bolt task RNG continuation and dynamic roster activation.

### Lightning continuation and fresh-process rejoin
Private Windows --reserved runs enable BT3_CHECKPOINT_BOLT_TEST. The aura
section now includes bolt task state, pool cursor and index-linked joints
when enabled. Existing matching task topology and local node pairs required.
Standalone ASan/UBSan low-address fixture passed relocation, undo, local
texture preservation and invalid chain rejection. Original lightning Slot 01
now passes the same test that diverged at tick 32 (lightning-one).
lightning-rejoin-b (--independent --reserved --warrior slot.wnp --recipe
slot.wnr --rejoin --end 2400): same host/guest, first controller killed
mid-attack at 3533, second connection accepted 3564. Recipe rebuilt twice.
Generation 5 tick 1055 restored, 45 supported samples matched through 2400.
Second admission frame 5903, 30 matching custom attack frames and 10 host
frames, host/guest rollback 47/46. Localhost only. The preinstalled fighter
was unchanged; no proof of live replacement with a different model yet.

### One edited fighter on reconnect (private Windows probe)
changed-fighter-c, build 8f571cbab7d1e1b8, --reserved --independent --rejoin
--end 2400 --original slot.wnp --warrior simple.wnp --recipe simple.wnr.
Controller 2 loaded 513 on source frame 5909 across all three processes,
before activation 5939. Reverse changed-fallback-c used --original simple.wnp
--warrior slot.wnp --recipe simple.wnr --fallback (deliberate mismatch).
Host and guest rejected the stale recipe and verified 5597218 bytes.
All bound at 5907 before activation 5936. Each test matched 30 new attack
frames and 10 host attack frames. State/effect comparisons through tick
2400 precede the swap. The original slot remains registered for catch-up.
One replacement only. Fixed lead is experimental, not a loading barrier.
Still need cold registration, repeated edits, post-swap checkpoints,
slow loader handling and testing across physical machines.

### First live custom fighter from a stock seat
Private --cold --independent --end 1200 probe, no --reserved. Only watch0
has the package. cold-seat-a (4 actors, slot.wnp and slot.wnr) loaded
character 512 on pad 2 at 3507, admission 3536. cold-ten-b (10 actors,
slot.wnp with stale simple.wnr --fallback) loaded at 3575 across all
three processes, admission 3604, departure 3964, 121 more frames.
Both matched 30 attack frames. The cold probe waits for the post-leave
window even if transfer delays activation beyond the original endpoint.
Localhost only, one new custom package, fixed lead and scripted controls.
Rebuilding this changed roster on a subsequent fresh connection remains open.

### Stock room, first live fighter and one edited reconnect
cold-edit-final (e9c3750e4074e356), --cold --independent --rejoin --end 2400
--original slot.wnp --warrior simple.wnp --recipe simple.wnr. Local Windows
processes. Prior swap replayed on frame 3537, 45 newcomer state/effect samples
matched through 2400, edited fighter loaded at 5937, control 5962, 30 matching
attack frames. Match continued 125 frames after release. Refresh the gauge
table from common data during live load to avoid indexing stock-only rows.
One historical recipe only. It must rebuild exactly. No historical full-file
fallback yet. Current swap scheduling assumes the test sampling cadence.

Ten actors with reversed edit and forced fallback remain experimental.
cold-edit-ten-d prepared 512 before restoring boundary 4193. Offline state
comparison matched through 2400 but receiver lagged by 280 at the endpoint
and admission failed. cold-edit-ten-e lost feed history during warmup.
Next handle stale warmup by restarting from a newer verified generation.
Do not loosen freshness checks.

### Expired custom rejoin feed during local warmup
Private native build a2090861400be89f. Reserve one last input request until
frame 900. On explicit expiry before native commit, use the bounded refresh
exchange on the existing socket. Require one admission window of margin
inside retained history. Fail closed on late transitions across a roster swap.
warm-edit-e: --cold --independent --rejoin --original simple.wnp --warrior
slot.wnp --recipe simple.wnr --fallback --fighters 10 --end 3600 --warm-delay.
11 s induced request stall on returning process. Generation 7 -> 10 at
local frame 902. 43 samples matched through 3600, live shot at 3510,
513 bound at 8365, active 8395, 30 matching attack frames, continued 120.
warm-normal-a: 4 actors, no stall, slot to simple, generation 5 only,
45 samples through 2400 and 30 matching attack frames. Both localhost.
Earlier warm-edit-b used generation 9 outside the new margin. Temporary
pose and gauge differences converged by 2730. The root cause of those
differences is open. Do not equate endpoint equality with full history.
One prior recipe and one edit only. No general post-commit recovery proof.

### Repeat connection with a returning package
third-edit-f, Windows localhost 2750cbf6c9e86760, --cold --independent
--rejoin --third --original slot.wnp --warrior simple.wnp --recipe simple.wnr
--end 3600. Three connections, two abrupt disconnects. History contains
up to eight chronological selections. A previously verified digest reuses
the same resource ID. Every historical recipe must still rebuild exactly.
Host and guest bound 512,513,512 at 3537,5937,8337. Final receiver prepared
512 at boundary 5731 then applied both later swaps on matching frames.
42 matched state/effects samples, 30 matched action frames, continued 126.
No new input from a detached seat in either gap.
Intermittent failure on same build third-edit-c and third-edit-e:
first sample tick 2370 differs at aura byte 7144 (active flame slot 10,
owner 0, tiny float differences). Later samples converged in c. Do not
claim repeatable deterministic recovery. No tolerance added to tests.

### Reconnecting flame direction
flame-trace-a reproduced the tick 2370 difference in active flame 10,
owner 0 part 3. At source 5755 the side term differed while spark, drag,
out and aura inputs matched. Facing diagnostics found matching random
weights and low-bit differences in BtlCharApi_GetDir. The private cold
seat path rounds the local X/Z copy to 1/65536 before flame normalization.
Movement and validation are unchanged. Upstream direction drift remains open.
aura-final-a and aura-final-b (5e5592ad9924d507) both passed third-edit-f
settings on localhost. 42 exact newcomer samples through 3600 and 30
matching attack frames each, 47/48 rollbacks, 126 frames after departure.
The first run included the previously failing owner and part in slot 10.
No claims about arbitrary floating-point boundaries or remote machines.

### Three sequential arrivals and fallback under load

Windows localhost build 1c05bd58add8ed2f, independent cold rejoin through
tick 3600. third-ten-f passed 512 -> 513 -> 512. With --third-package
edited.wnp --fallback (original recipe deliberately stale), third-distinct-ten-f
and third-distinct-four-f passed 512 -> 513 -> 514, matching 26 and 25
newcomer state/effect samples. All three matched 30 controlled attack frames
and continued at least 120 frames after disconnect.

Previously the ten-fighter full resend missed freshness by arriving 320
and 276 frames behind. Bound reads to eight per pump only while receiving
a requested full FFA package. After a full resend on rejoin, require a
capture after distribution before pinning. Preserve recipe-only selection.
Open: serial 11 boundary 6241 in third-distinct-ten-d diverged at tick 2610
(actor 7 blink) then effects at 2640. The newer capture avoids that case,
does not resolve its cause. Verification still rejects mismatches.
Historical entries still need reproducible recipes. No fourth arrival after
a fallback, separate machines or arbitrary battle coverage established.

### Fourth arrival after full fallback and post-swap RNG regression

Build a81b89c558037513, scripted Windows localhost. fourth-ten-h and
fourth-h passed --fourth --third --third-package edited.wnp --fallback
--end 4800 with 10 and 4 fighters respectively. Sequential seat history
512 -> 513 -> 514 -> 512. The fresh process verified the historical file
for 514, prepared 514 from generation 16 and switched to 512. All 105
newcomer snapshots and effect inventories matched, including active shots
in the denser volley samples. 30 matching attack frames, host continued
126/128 frames after departure. Host retains full fallback bytes only for
session history within a separate WNT_ROOM_BYTES ceiling.

draw-audit-a at generation 11 showed BtlObjFace_Step consuming a host-only
random draw at 6257 before HUD draws and the later actor 7 blink mismatch.
Private cold independent seats alternate talk patterns without touching
shared RNG. Fresh sprite layers initialize both jitter fields before use.
mouth-h --post-swap --fighters 10 restored the original 6241 boundary and
matched all 34 newcomer samples through tick 3600 with 46/46 rollbacks.

Open: older generation 15 before the third swap showed low-bit secondary
motion drift at tick 3750 on ten fighters. Full history resends now wait for
a capture after distribution. This avoids that path without resolving
arbitrary old checkpoint drift. No multi-machine or concurrent joins tested.

### Overlapping arrivals for the single independent seat

Windows localhost build 2679b6ce95332e8f. Cold independent recipe clients
wait in hello order before BOOT/START. While queued, only ping, pong and
leave are accepted. Socket teardown drops the order with the peer. There
is still just one active newcomer input stream. A wait can last as long
as the seat stays occupied, separate from actual checkpoint loading time.

queue-four-a and queue-ten-a (--overlap --rejoin --end 2400) passed 45
newcomer state/effect samples and 30 matching attack frames each.
queue-three-ten-a (--overlap --third --third-package edited.wnp --fallback
--end 3600 --fighters 10) queued two clients at 1430 and 1453 before
first distribution completed at 1485. Promotions at 3624 and 6020 matched
the disconnect frames. Host and guest bound 512, 513, 514 together.
26 final newcomer samples and 30 attack frames matched, host continued
120 frames. No proof of separate simultaneous player seats, queued
disconnect recovery, mid-upload cancellation or remote network timing.

### Two simultaneous stock player admissions

Private Windows localhost build b3462f1bdd12a65c. Run the direct producer
with --independent --dual --end 1200 and --fighters 4 or 10. Add
--drop-second to terminate the second joining process after both have
sent attacks. Host-allocated controllers 2 and 3 have separate ticket,
owner, pad ring, activation and leave frames. A socket close clears its
lane and subsequent unpublished input is neutral. The mask stays 15.

dual-four-b and dual-ten-b matched 97 state/effect samples per newcomer
and distinct attack histories. Both controlled from frame 3498 or 3528
respectively. Staggered departures 360 and 480 frames later. drop-ten-a
lost controller 2 at 3603, with 30 subsequent verified attack frames for
controller 3. drop-four-a lost controller 3 at 3576, with 20 subsequent
verified attack frames for controller 2. Host and original guest rolled
back in each run. queue-regress-a passed the separate custom queue.

Ten fighters here means four connected player processes plus six other
fighters. This is a test-only stock path. Separate custom transfer
contexts, reuse after abrupt loss, silent timeout and LAN/WAN remain
unverified. Ordinary Host/Join does not enable the new test flag.

### Stock player replacement after process loss

Build 855418c05534b639, local Windows processes. Run the independent dual
direct producer with --reclaim --end 2400. After both clients fire, terminate
the seat 3 process (seat 2 with --vacate-first), then launch a fresh client.
Its first input is preceded by off-script fire packets bearing the expired
ticket and the surviving player's ticket. Neither produced extra fire.
The survivor kept firing across the replacement's scheduled start and exit.

* reclaim-ten-b (10 fighters, seat 2) dropped at 3600 and resumed with
  ticket 3 at 5926. Host/guest rollbacks 46/47.
* reclaim-four-b (4 fighters, seat 3) dropped at 3576 and resumed with
  ticket 3 at 5898. Host/guest rollbacks 47/46.
* Both matched 45 replacement state and effect samples through tick 2400.
* dual-regress-c (10 fighters) admitted both at 3528, with independent
  actions and separate scheduled exits. All 97 sampled observations matched.

The test waits for a scripted verification endpoint before admission.
Drop-to-control frames include this wait and fresh process startup. Measure
interactive join time separately. Silent connection loss, concurrent custom
transfers and physical LAN/WAN clients remain untested in this scenario.

### Earlier scripted replacement verification

--dual --independent --reclaim --end 2100 on build eb983a0ed6741f1b.
mid-ten-a (--fighters 10 --vacate-first) scheduled control 1723 frames
after disconnect, lag 1 at proof, first applied fire 30.031 s after spawn.
mid-four-a scheduled control after 1727 frames, lag 3, fire at 30.000 s.
Both matched 35 supported replacement state/effect samples and continued
through independent fire and exit. The timer includes process startup,
scripted waits, firing offset and log polling. A preliminary 1800 run
reached the endpoint 144 frames behind and correctly failed closed.
This tests a shorter fixed horizon only. Adaptive live verification remains
open. Retain 2400 for the longer regression.

### Adaptive replacement proof (stock dual prototype)

Use --independent --dual --reclaim --adaptive --end 2100, adding
--fighters 10 --vacate-first for the larger case. The replacement checks
a complete state/effect sample from the preceding frame once the confirmed
input head is within 60 frames. Existing host verification and admission
checks still apply. The later audit compares history without requesting
another seat. Initial clients still use the fixed verification path.

Local Windows runs adaptive-{four,ten}-{a,b}, final build 33d0ea341e3fda40:
four fighters 606/606 frames from drop to control, 11.265/11.422 seconds
from process spawn to applied fire. Ten fighters 1341/1350 frames,
23.766/23.797 seconds. All four matched 35 replacement observations and
effect samples, independent actions and scheduled departures. In a separate
fault injection (adaptive-reject-a, watch0 BT3_CHECKPOINT_VERIFY_BAD_HASH_TEST=1)
host rejected frame 4091, with only the two initial offers and no replacement
control. Timings include loading, scripted input and polling on one PC.
No custom, WAN or interactive menu coverage here.

### Receiver profiling and optional lean audit

Use --lean alongside --adaptive --independent --dual --reclaim --end 2100.
Only the replacement skips repeated synthetic restore trials on locally
sampled states. Keep preflight, incoming restore fault checks 1..8, live
proof and offline state/effect comparisons. Omit --lean for full diagnostics.

Local Windows elapsed seconds from replacement process spawn to log observation
(clock metadata / first fresh bind / proof / first applied fire):
- profile-ten-a (full diagnostics) 2.266 / 10.156 / 22.625 / 23.719
- lean-ten-a 2.078 / 8.641 / 17.391 / 18.422
- lean-ten-b 2.079 / 8.641 / 17.407 / 18.438
- lean-four-a 1.422 / 4.922 / 7.672 / 9.953

Ten-fighter runs use --fighters 10 --vacate-first. All matched 35 replacement
observations and effect inventories. Build 23f8b7081ea72006 for lean tests.
These include scripted waits and log polling. Remaining time is concentrated
in neutral warmup and replay. No change to normal lobbies or launcher.

### Shorter stock replacement preparation and replay

On top of --lean --adaptive --independent --dual --reclaim --end 2100,
--fast-prepare uses the intro bypass only during replacement preparation,
preserving scene readiness checks. --recent requests 300-frame capture
spacing and a 64-row confirmed tail on this stock host. Original defaults
are 512 and 256. Archive comparisons require the configured row count.
Ten fighters use --fighters 10 --vacate-first. All times below measure
local process spawn to first applied scripted fire.

Presentation-only prep-ten-a/prep-four-a 18.265/10.469 s. Skipping intros
(skip-ten-a/skip-four-a) moved local bind from frame 1063 to 605 and
gave 13.718/8.312 s. Final Windows build 8b73c521b82d1ec4:
- recent-ten-c 10.360 s, bind 5.750 s, 508 replay frames to proof.
- recent-four-c 6.656 s, bind 3.328 s, 268 replay frames to proof.
- baseline-four-c without either flag 9.687 s, 830 replay frames.

Both recent runs matched all 29 replacement samples through tick 2100,
8 restore fault checks, actions, stale input rejection and exit. Baseline
matched 35 samples. A single local timing is sensitive to when the player
drops relative to publication. Host rates 54.7/59.6 blanks per second vs
55.3/59.8 in lean-ten-b/lean-four-a. Test other offsets and sustained
capture costs before enabling more broadly. No LAN or custom result here.

### Two successive replacements and host measurement

Build cf5d15ecc5ea0cba. Use --independent --dual --reclaim --adaptive
--lean --fast-prepare --repeat-seat --end 3000, with --repeat-at 4700
for four fighters, or --fighters 10 --vacate-first --repeat-at 5300.
Compare with --recent added. After both newcomers fire, one is killed.
Ticket 3 plays then relinquishes the seat while still observing. After
the survivor fires past the requested threshold, ticket 4 takes over.
Both restores must pass independent checks through tick 3000. Run
port/tests/tag_checkpoint_repeat_metrics.py on paired output directories.
Host simulation rate uses frames 601..7200. Average cores use whole-process
CPU seconds divided by wall seconds. Local scripted Windows processes only.

Matched passing examples, first/second fire seconds, host cores, simulation
frames/s and published checkpoint boundaries in the comparison window:
- repeat-four-base-d 7.891/8.735 0.478 59.75 12
- repeat-four-e      6.594/7.453 0.478 59.60 20
- repeat-ten-base-d 13.469/17.500 0.676 56.49 12
- repeat-ten-d      10.344/10.906 0.684 56.17 21

Do not infer reliability or a stable performance cost from one passing pair.
Two of six final-build runs failed. repeat-four-d (same flags as four-e)
diverged after admission at tick 2130 on both replacements, including blink,
aura and random state. repeat-ten-e (--recent --repeat-at 4700) reproduced
repeat-ten-a's rejected second proof. Both used tick 1846, boundary 4751,
and first differed by tick 1860 on actor 0 action and projectile state.
Investigate the held Triangle to release transition near that boundary.
Earlier builds also saw sprite task index differences and small secondary
motion differences. The stock dual prototype now chooses the lowest free
sprite task slot and uses private presentation rules. No comparisons relaxed.
This is not safe for general admission yet.

### Repeat-seat fighter input history

TCFC0002 appends 716 bytes per fighter for record and gameplay counters,
button edges, stick history and the previous record buttons/commands.
Local controller assignment, mappings and ring storage stay local.
UBSan standalone fighter check passed including fresh Triangle release
inputs, local pad preservation and rejection of a nonfinite stick value.

Windows build 3c1878cc6d740792, direct producer --independent --dual --end
3000 --repeat-seat --reclaim --adaptive --lean --fast-prepare --recent
--repeat-at 4700, adding --fighters 10 --vacate-first for ten.
input-four-a/b and input-ten-a/b all passed. Both replacement observers
matched sampled host groups and effect inventories through tick 3000.
Four: starts 5088/5089, including the old failure timing, no observed
RNG difference at tick 2130. Ten: starts 5622/5613. All used tick 1711
for the returning receiver. Still need direct tick 1846 re-entry coverage
(repeat-ten-e), and RNG causality remains unproven. No RNG override.
Host frame window 1200..7200 averaged 59.59/59.52 and 55.84/55.81 fps
respectively. Second spawn to first fire 7.484/7.531 and 14.406/14.141 s.
Single PC, stock scripted battles only. No isolation of incremental cost.

### Ten-fighter release boundary regression and lean catch-up

Previous repeat-seat command with --repeat-at 4820 --fighters 10 --vacate-first
requires entry tick 1846. A test-only scheduling adjustment can shorten the
interval to align after a rejected capture, without forcing acceptance.
All three runs used the natural 300 interval at frame 4751 (generation 13).
These are new live captures at the old failure tick, not identical archives.
Both receivers matched supported state and effects through 3000 in every run,
including the returning player's first sample at 1860. Eight fault checks passed.

Lean adaptive receivers skip speculative local capture inspections when
over 60 frames behind before proof, after incoming restore. No host change
outside the targeted test. Repeat metrics now separate join stages.

Run / initial gap / outbound preflights during replay / replay frames /
catch-up through proof seconds / returning first fire seconds / host fps
- release-ten-a (baseline) 500 / 13 / 808 / 5.750 / 12.859 / 55.32
- release-ten-b 501 / 1 / 748 / 5.000 / 12.078 / 55.93
- release-ten-c 494 / 1 / 748 / 5.031 / 12.125 / 55.65

Single-PC test with scripted stock seats. Startup through bind still takes
about six seconds. No WAN speed claim or proof for arbitrary attacks.

### Early replacement intro decision

Separate intro eligibility from resource readiness on the experimental
ten-fighter fast adaptive observer. Keep readiness, restore, fault injection
and proof gates. Omit speculative outbound inspection in lean neutral
warmup. Repeat metrics include local preparation frame and inspection count.
The 4820 test reserves the last 255 frames before its target against retries
after warmtrim-ten-b received 1816 and failed the exact tick assertion.

Same repeat commands as above. warmtrim-ten-a/c/d received 1846, bound at
local frame 7 vs 605 and replayed 388 vs 748 frames. Returning first fire
5.875/6.047/6.047 s. Final build 311585a0ade058a3 warmtrim-ten-d loaded
in 2.297 s including startup, proof 4.813 s, host 55.95 fps. warmtrim-four-d
(4700, previous intro policy) received 1696, first fire 7.484 s. Both passed
through 3000 with all eight fault checks. Scripted local stock tests only.

Open: earlier four-fighter intro skip in warmtrim-four-a/b (4700) changed
the first seat timing and exposed a tick 1741 capture with two impacts and
five emitters. At 1770 aura and libc RNG differed, also actor 3 blink in b.
Both rejected before activation. warmtrim-four-c (5300) passed from 2056.
Keep the early decision limited to ten pending investigation. The final
four-fighter pass does not resolve the 1741 mismatch.

### Four-fighter impact RNG and accelerated rejoin

rng1741-d reproduced the admission rejection after tick 1741. At source
frame 4515, the first 237 libc draws matched. Host CamShake_Calc consumed
five draws absent from the receiver. Use shake-time-derived visual jitter
under TagNet_PrivateFfaPresentation only. Enable early intro skip for four
as well as ten in the fast adaptive observer.

Use the previous four-fighter repeat command (--repeat-at 4700) with
--trace-impact to target tick 1741 and compare the last executions of
4515..4539. A refused capture still fails the exact boundary requirement.
The comparator rejects rng1741-d at ordinal 238 and matches 4123 draws in
rng1741-f (13 steps). Capture timing can vary with the admission schedule.

Final Windows a3a7dc11696060f7, no draw tracing: camfix-four-a naturally
loaded tick 1741, verified at 2.500s, first fire 4.735s. camfix-ten-a
(--fighters 10 --vacate-first --repeat-at 4820) loaded tick 1846, verified
at 4.828s, first fire 5.875s. Both matched sampled state/effects through
3000 and passed eight restore fault checks. Same-PC scripted stock seats.
Other attack states, live custom swaps and WAN still need regression runs.

### Faster custom fighter rejoining and queued animation restore

Private cold FFA receivers using --fast-prepare skip the intro and wait for
the fighter in the received checkpoint to finish binding locally. They request
verification within 60 frames of the feed head once comparable state and effect
samples exist. Controls still require confirmation and the scheduled handoff.
TCFC0003 adds the requested animation and blend time. At tick 1311 the old
record kept the request flag but lost animation 38, diverging by tick 1320.

Windows build 224524facd1913d4, quickcustom-four-d and quickcustom-ten-c:
host and guest agreed on 512 to 513 to 514 to 512, including forced full-file
fallback. Supported state and effect checks passed through tick 4800.
Seconds from scripted arrival to first KI action, in sequence, were
7.11 / 6.77 / 17.28 / 17.30 with four fighters and
10.70 / 11.25 / 24.03 / 18.80 with ten. These are single local runs with
one reused seat. Internet latency and unrestricted attacks remain untested.
Profile the wait before checkpoint delivery after a fallback next.

### Recent checkpoints for private cold custom joins

Use --cold --fast-prepare --recent with the four-arrival direct producer
fixture to request a 300-frame capture interval and 64 confirmed input
rows. Keep the post-distribution freshness check. Larger file batches
alone did not help and were dropped. The regular schedule remains available.

The earlier recent-custom-ten-a run had 29 mismatching effect samples
starting at tick 1410. Only sprite task indices differed. Custom joins now
use the same lowest-free-index allocation as dual seats, preserving active
order and strict comparisons.

Windows 396051d6ad0b9d63, recent-custom-ten-b and recent-custom-four-a
passed through tick 4800. Seconds to first KI action for initial, edit,
forced fallback and return were 9.22 / 8.99 / 16.95 / 16.34 with ten
fighters and 6.25 / 6.59 / 16.95 / 10.09 with four. Ten-fighter host
waits totaled 5671 ms vs 5617 ms across 18 reporting intervals. Single
local scripted runs on one reused seat, not public network benchmarks.

### Coordinate recent captures with file delivery and test both stock seats

Private cold file transfers use at most 20 chunks per pump with a quarter
queue cap. A 300-frame recent capture can wait up to 160 additional frames
while a file is pending, without changing capture eligibility or pausing
simulation. Require a boundary after the last host model bind in recent
mode. This avoids replay across that load after recent-batch-ten-a rejected
an early recipe join with blink differences. It does not fix arbitrary old
checkpoint replay. Full transfers still require post-distribution capture.

Windows 82f812cad9d2af86, aligned-four-a and aligned-ten-a passed to tick
4800. Initial, edit, full fallback and returning first-fire seconds were
6.28 / 8.56 / 9.95 / 9.91 and 9.69 / 9.13 / 13.03 / 12.53 respectively.
Four-fighter edit was slower than before because it waited for a newer bind.
These custom transitions use one seat.

For --independent --dual --dual-sustain --reclaim --adaptive --lean
--fast-prepare --recent --end 2400, sustain-four-b with --vacate-first and
sustain-ten-a without it passed. Both stock seats fired across cycles before
disconnect. Seat 2 and seat 3 respectively were reclaimed, with surviving
inputs still active. Replacement first fire took 3.50 and 6.88 seconds.
Local scripted clients only. Simultaneous custom seats remain untested
and require separate package and model binding state.

### Two private custom fighter seats and an edited return

Windows localhost build 68cf54094ea858ac. In case 103 use --independent
--dual --dual-sustain --reclaim --adaptive --lean --fast-prepare --recent
--end 2400 --dual-custom port/build/checkpoint-probe with the existing
simple, slot and edited fixtures. The new path is opt-in. Admission is
serialized. Each seat retains its model history, and the previous entrant
also verifies the incoming package before a second fighter can take control.
Private roster and swap messages use the high frame bit for the seat.

Both newcomers fired on independent input streams before disconnect.
dualc-four-c and dualc-ten-a passed stale-recipe fallback at opposite
seats with first fire at 15.41 and 16.66 seconds. The stale package fixture
changes the slot display name. In dualc-ten-b the extended survivor check
matched 137 state and effect samples and first fire took 15.66 seconds.

--vacate-first --dual-edit starts simple first, then slot. Reconnect with
the lightning option and an updated name via a matching recipe. No file
fallback. dualc-edit-four-a and dualc-edit-ten-a passed through tick 2400
with 68 and 69 survivor samples and first fire after 7.45 and 11.41 seconds.
These are scripted file changes, not a manual editor or visual check.
Not yet covered: identical package choices, disconnect during transfer,
more than two custom input seats, remote internet clients or public UI.

### Three independent custom seats and interrupted incoming joins

Windows local build 45c44716a44ce5bc, triple-ten-b. Add --third-custom
--fighters 10 to the dual custom sustained reclaim fixture without
--vacate-first. Private clock now uses 30 bits, with two high bits for
the seat in history and swap frames. Transfers remain serialized.
Defer host and active client roster staging until the entrant proves
the running state. On sender loss during distribution, complete the
current ordered file stream without granting control or staging the file.

Two identical simple packages used resource 512 on pads 2 and 3 with
separate controls. The pad 4 candidate disconnected during upload
(737280 of 5597218 bytes), then during forwarding (245760 bytes queued).
Only the final retry was admitted. It used 513 and fired after 21.16 s.
Through tick 2400 the three clients matched 40, 30 and 30 action frames
respectively for the three seats against host and original guest. The
four-fighter dualc-edit-four-d recipe regression passed through 2400,
including 68 survivor state/effect samples and first fire after 7.64 s.

Coverage is incoming sender loss under scripted localhost conditions.
Recipient loss during forwarding, departure during final confirmations,
unchanged same-seat reentry, WAN and more than three custom seats remain
outside this test. No launcher exposure.

### Losing a file recipient and reusing the same active model

On Windows localhost build e914d832a4a2f503 all three direct producer
runs matched monitored battle state and effects through tick 2400.

* recipient-ten-a (--drop-recipient, --vacate-first): seat 2 left while
  the host was forwarding a 5,597,218-byte package. Skip the departing
  recipient and continue forwarding the verified selection to survivors.
  The newcomer took seat 2 and fired 16.781 s after process start.
* same-four-a (--unchanged, --vacate-first): returning to the same fighter
  on pad 2 reused model 512 at frame 2595. Advance the scheduled binding
  even when there is no reload callback. First fire took 7.469 s.
  Both runs matched 30 action frames per custom seat.
* triple-ten-c: two identical selections plus a third custom player
  retrying after upload and forwarding interruptions. All three observers
  agreed on 39, 40 and 30 action frames for pads 2, 3 and 4 respectively.

These scripted checks cover up to three custom seats. Final confirmation
disconnects, four or more custom seats and WAN play remain unverified.

### Final confirmation disconnect

ack-ten-a on Windows localhost build 906d8886790bdef5, same ten-fighter
recipient run with --vacate-first --drop-confirmation. Seat 2 withheld
ticket 3 and disconnected after challenge 3034. Compact the ready mask
with the member list, then check completion after freeing the relay.
All four remaining peers had confirmed at drop 3044. New character 514
bound on pad 2 at 3103, control started 3164, first applied fire 14.016 s
from launch. Both comparisons agreed on 30 and 40 action frames. Monitored
state and effects matched through 2400 (52 newcomer and 69 survivor samples).
Scripted case only. Human controller latency and WAN play remain unverified.

### Private relay input timing

Windows localhost build 4fa5adb6d66150db. Same four-fighter --unchanged
--vacate-first case with --pad-lead N. The audit records accepted rows
and arrival margin relative to the host's first uncommitted input,
and fails on any active frame lacking a pad. All monitored states and
effects matched through tick 2400 even in the failed timing case.

* pad-24-a: 5549 accepted, zero gaps, median margin 15 frames per ticket.
* pad-12-a: 5361 accepted, 152 gaps, median 3. Failed delivery check.
* pad-20-a: 5530 accepted, zero gaps, median 10-11, minimum 3.

Keep 24 as default pending jitter and WAN coverage. The manual branch
reads once per transmitted batch. These tests use scripted input and do
not measure physical controls or display latency. Check manual controls
and spectator camera input filtering before a playable demo.

### Rendered private player seat

From the prepared server checkout with Windows probe build fe64933c778ecba1
and its editor data, run with a fresh label each time:

    python -B port/tests/tag_checkpoint_direct_producer.py --data port/build/checkpoint-probe/editor-data --independent --manual-seat --end 2400 --port 19359 --label manual-local-01

The test starts a local host and guest and a rendered joining client.
It ends automatically. The assigned controller is local pad 0, seat 2.
The view follows its actor through the existing fusion mapping without
also using shoulder inputs to cycle spectator targets. Select leaves the
seat. This is a timed four-fighter stock fixture, not a menu or WAN demo.

The original slow setup fell behind (manual-a). With fast adaptive
preparation, manual-b passed through tick 2400 with 4760 neutral rows,
no gaps, camera actor 2 and 47/46 host/guest rollbacks. For manual-c use
--end 1200 --pad-probe to inject Triangle via BT3_PAD in the game input
reader. 2358 rows, 80 pressed, no gaps, 70 matching attack frames on
all three clients. HUD selector sanitizer checks passed. Physical pad
movement, camera feel and arbitrary battle states remain unverified.

### Double-click local demo and motion probe

Play Server Demo.cmd starts the prepared Windows developer build on
loopback port 19358. Wait for the seat active message, then focus the
game. WASD moves, J attacks, I fires, K dashes and L guards. Timed,
four stock fighters, no permanent server. Each run creates its own
port/build/tag-online/local-demo-* folder with logs and test saves.

Build c4aebd7e07d48d18 passed the launcher run through 2400 with 4744
neutral rows and zero gaps. manual-motion-b (--manual-seat --independent
--end 1200 --motion-probe) injected stick and Square into the relay after
polling. 500 movement rows, 2341 total rows, zero gaps. The last recorded
action and horizontal position (hundredths) matched across three clients
for 859 samples including rush action 0x44. No physical controller tested.

### Manual demo input delay

The local-demo-31808-15793 host log recorded 194 absent rows in groups
of 17, 29 and 148. The receiver logged late slow frames of about 535,
655 and 2675 ms. The last two were dominated by graphics submission.
These logs cannot establish end-to-end button latency or the cause of
the graphics stalls.

Play Server Demo.cmd now runs manual seats without synthetic network
lag and uses a 16-frame lead relative to the confirmed feed head.
--stress-lag restores the previous manual stress setup including a
24-frame default lead and mandatory rollback on both original peers.
--pad-lead overrides the lead. Non-manual tests retain their old defaults.

Rendered --motion-probe --end 2400, same prepared build:
manual-fast10-a failed with 29 gaps despite matching sampled state.
manual-fast16-a passed with 4761 inputs and zero gaps. The middle
arrival margin was 9 frames, minimum 3. The three processes matched
2069 pose/action samples. A real player still needs to judge response.

Keep dedicated hosting additive. Preserve normal Host/Join and support
both a standalone server and a player-launched server. Before release,
verify current gameplay options, synchronized rules and local graphics
mods against the release build. This controlled fixture still isolates
camera mods and does not establish full compatibility.

### Responsive input and early close in local demo

Build bcea4f2450d61aa6, manual-edge-a (--manual-seat --independent
--motion-probe --end 1200). Retain future pads as a cushion, but let
changes replace uncommitted samples from the next available host frame.
Separate close press/release edges by two ticks. Only the local demo
enables this path. All 41 advanced changes had zero extra host queue
margin, median 9 ticks saved. 2446 rows, zero gaps, 871 matching pose
and action samples. Physical controller and display latency unmeasured.

An unnamed Windows kill-on-close job contains the manual demo processes.
Killing the test coordinator freed 19358 and the motion test reused it.
Closing the rendered window after activation also removed all three
game processes and freed the listener (manual-window-ok). A clean
early exit skips verification and never generates a passing report.

### Local player presentation pacing

Build a38350e7a1c96a79. The responsive manual demo now uses --view-pacing
tight. Once verified it catches up above five buffered blanks and resumes
normal presentation below two. Use --view-pacing baseline for the previous
120/8 thresholds. Normal Host/Join and the stress fixture are unchanged.

Both timestamps use the joining process clock. Match each advanced pad
change to the first fighter input poll on or one blank after its applied
frame. This excludes hardware sampling and rendering. The initial attempt
only counted exact-frame polls and missed alternating frames.

* manual-view-baseline-b: 1200 ticks, 29 samples, median 223 ms, p95 241.
* manual-view-tight-b: 2400 ticks, 70 samples, median 124 ms, p95 150.
  All 4753 pad rows arrived without active gaps. 2070 matching movement
  and action samples. No additional catch-up after first device read.

These are individual localhost motion probe runs. Check visually for
stutter under load and measure physical controller response separately.

### Rendered joining with a prepared custom fighter

Play Custom Server Demo.cmd calls Play Server Demo.cmd custom. The
original shortcut still uses stock fighters. --manual-seat --independent
--demo-fighter slot uses the prepared slot.wnp and slot.wnr, not the live
library. This is still a timed, four-fighter loopback test.

Windows build a38350e7a1c96a79: manual-character-a with --motion-probe
matched 825 pose/action frames after recipe reconstruction. In
manual-character-b --demo-fighter edited --pad-probe, a stale recipe
triggered verified 5597218-byte fallback with 50 matching ki action
frames. Both passed through 1200. The double-click custom run passed
through 2400 with 4672 neutral inputs, no gaps, and matching character
binding at frame 1737 before activation at 1776.

## Saved library selection in the local demo

Build the exporter with port/tests/build_demo_export.py. Play Saved Warrior Demo.cmd
selects an enabled base fighter and exports a new private package per run.
Linked forms travel with the base. The local demo can offer just a manifest
when a recipe cannot be exported and request the verified full package.

Rendered four-fighter runs using --demo-fighter library:
- manual-lib-ice-a (ICEBURN Test, --motion-probe): full transfer, 175 positions,
  attack states 58 and 68.
- manual-lib-slot-a (Slot 01, --pad-probe): recipe, 60 matched attack frames.

Both matched supported state and effect samples through tick 1200 with zero
input gaps. Separate timed local runs, no same-host library edit/rejoin proof.

## Same-name library edits and returns (local Windows)
Run port/tests/tag_demo_rejoin.py after rebuilding demo-export.exe. Private
Slot 01 copy, forced disconnect, regenerated colour and Nail -> Burter,
disconnect again, original reselected. edit-demo-hse5_g5d matched scheduled
512/513/512 swaps, recipe rebuilds, 30 final action frames and supported
state/effects through tick 3600. Fixed schedule, last fire 39.985s from spawn.
Separate dual-edit-current-a (--dual-edit --vacate-first) matched both input
seats and 69 survivor samples through 2400, replacement fire 10.125s.
Scripted local cases only. No visual inspection or manual editor interaction.

## Adaptive same-name returns
tag_demo_rejoin.py [--fighters 10] uses existing fast preparation and
recent checkpoints. Timings are scripted local client spawn to first KI
action, excluding editor/export time. Original, recoloured Burter moves,
original again, one seat. Four fighters edit-demo-0qy668h2:
7.328/7.313/7.735 seconds (previous 37.469/39.546/39.985).
Ten fighters edit-demo-dtbe9ri7: 10.156/10.313/9.890.
Both passed through 3600. Cold seat reservation still requests 120 frames.
No change to game defaults or public hosting.

## Overlapping custom requests and swap-relative control
Run tag_checkpoint_direct_producer.py with --data port/build/checkpoint-probe/editor-data
--independent --dual --dual-sustain --reclaim --adaptive --lean --fast-prepare
--recent --end 2400 --dual-custom port/build/checkpoint-probe --verify-overlap
plus fresh --label and --fighters 4 or 10. Check second request queued before
first confirmation, ordered bindings before control, both firing, drop and
full fallback. Cold confirmed swaps reserve control at swap+49 (old minimum),
keeping the 120-frame fallback outside the supported scheduling window.

sim-handoff-four-a matched gameplay but diverged at tick 1860 in ki shot
pool slot. Pick lowest free ki slot in private FFA as for sprites. No change
to comparisons. Build 203c613cacc7baa4 four-b and ten-b passed through 2400.
Saved frames by ticket 42/13/45 and 42/50/58; all six binds 7 frames early.
Local fallback spawn to fire 17.562 and 16.406 s. Concurrent requests,
serialized activation, two custom clients and one replacement on localhost.

## Three concurrent custom requests and fallback forwarding
Windows local db26960885ba1768. Use the overlapping fixture with --fighters 10,
replacing --verify-overlap with --third-custom --concurrent-third. Three
distinct packages queued before first confirmation, serialized admission.
sim-handoff-trio-a passed 2400 with three independent firing streams.
Third client launch to first action 36.922s including queue. After host
verification, incumbent peers request full bytes directly and verify them.
Fallback profile rechecked against saved logs for trio-a (310 distribution
frames including 149 forwarding to three) and --verify-overlap runs full-a/b
(218/228 including 86/83 to two vs ten-b 306 including 187). Both passed
2400, first action 18.657/15.328s vs 16.406s. No reliable overall speedup
established. These are local scripted processes, not internet tests.

## Queued preparation (experimental)
Add --preload-queue to --third-custom --concurrent-third or --verify-overlap
on the ten-fighter fixture. Waiting clients can preload and offer a recipe.
One private worker prepares the next offer while the preceding transfer
or admission is active. Only promotion can consume the matching offer.
Checkpoint, roster, verification and control remain serialized.
First run q3-a timed out because queued readiness was lost. Retain the
epoch-matched loaded and request messages without sending a snapshot early.

Windows local 0d8ebcf22c13edc8 sim-handoff-q3-b passed through tick 2400:
prebuild started 1255/1647, promoted 1646/2126, verified recipe then full
fallback. Third launch to fire 36.125 s vs 36.922 s baseline. Control frames
unchanged at 1652/2132/2912. Snapshot to proof gaps 358/298/356 frames.
sim-handoff-q2-a passed disconnect and replacement through 2400 (17.609 s).
No demonstrated end-to-end speedup. Queued worker disconnect needs stress testing.

## Short confirmed tail and cancellation while building
Add --short-tail --rapid-capture to the ten-fighter --preload-queue
--third-custom --concurrent-third fixture. Add --drop-prebuild for two
queued disconnects, verifying each worker was running and retired without
promotion or consumption. Experimental only: 16 confirmed rows before
publication, up to 12 chunks per burst with queue headroom, interval 256.
During full transfers defer a due capture up to age 536, retaining eligibility
checks and the requirement for a post-distribution snapshot.

Windows localhost 17aa58a7f3583f39 rapid-b and stress-b passed through
tick 2400. Third seat post-transfer boundary wait 91 / 77 frames. Replay
238/146/188 and 238/176/180 frames by seat. Third spawn to first applied
fire 32.937 / 28.953 s (stress starts third later). Prior rapid-a wait
339 frames, 36.047 s. Prior q3-b replay 358/298/356, 36.125 s.
Single trials with different scheduling; no internet latency claims.
Earlier stress-a also passed two in-flight cancellations on de9cc126e888c9a9.

## Queued custom fighter fallback receive

With --early-upload (BT3_CHECKPOINT_EARLY_UPLOAD) on the concurrent
three-player short-tail fixture, a failed queued recipe rebuild starts
one room-budgeted receive during the preceding admission. Only the
matching queued connection can append sequential chunks. Promotion
moves ownership and continues any partial upload. Full verification,
forwarding, roster binding, and activation remain ordered.

Windows localhost, ten fighters, tick 2400. Early-a (ee04678358947127)
continued from 3637248/5597218 bytes and passed but did not improve
activation. Bounded reads during preload on 8253727154a86bff (early-b)
finished at frame 1615, verified at promotion 1946. Compared to rapid-b,
distribution took 156 vs 274 frames, activation 1532/1952/2492 vs
1532/1952/2612. Last spawn to first applied fire 30.360 vs 32.937 s.
Single runs, not internet benchmarks.

--drop-upload (early-drop-b) interrupted order 3 during upload. Host
retired it at frame 1513 without promotion. Order 4 uploaded anew,
verified at 1946 and took the third seat at 2432. All three players'
attack checks and supported state/effect comparisons passed.

## Prepare a checkpoint during full package distribution

Experimental --overlap-capture with --early-upload and --recent. Reserve
a capture around a queued swap. After the previous host bind, allow a
verified full package with recipe-only history to overlap capture after
80 frames of forwarding. Keep capture eligibility and the completed
distribution gate. Require the selected generation to start within this
admission and after the previous bind. The fixture requires actual
overlap, even though normal scheduling can fall back to a later capture.

Windows localhost 20d917946131d26c, ten fighters through tick 2400.
over-c: boundary 2027, distribution and selection 2111, third seat 2432,
first applied fire 28.281 s vs early-b 30.360 s at seat start 2492.
Replay 232 vs 174 frames. over-drop-c: retired interrupted upload,
replacement boundary 1967, distribution and selection 2034, seat 2372.
Supported state/effects and three attack histories passed in both.
Single trials. Earlier over-b failed the overlap assertion because
the previous swap marker persists until the next staging operation.

## Parallel full-file distribution

--parallel-files with --overlap-capture sends one immutable verified
fallback to existing peers using separate cursors and acknowledgments.
Budget up to two batches per pump across the group. Capture can start
after 42 frames. Keep normal distribution outside this experimental path.

Windows localhost 83aae3601f08192d, ten fighters, three concurrent arrivals,
supported state/effects and attack checks passed through tick 2400.
fan-b requests 1887/1888/1888, last ACK 1971, distribution 85 frames
vs over-c 165. Third replay 210 vs 232 frames, activation 2252 vs 2432,
first applied fire 23.234 vs 28.281 seconds. Single trials.
fan-drop-b dropped a queued uploader before forwarding. Replacement
distribution 82 frames, replay 210, activation 2252. Neither test
disconnects an incumbent during parallel forwarding or simulates WAN.

## Recipient departure during parallel delivery

--drop-parallel with --parallel-files terminates seat 2 after all three
streams start. Require a partial cursor, both remaining ACKs, no ACK
from the departed connection, reuse of seat 2, and matching attacks.
Windows localhost 0ea0eda4bea04316 fan-loss dropped at 491520/5597218
bytes. Both remaining recipients confirmed. The new fighter took seat 2
at 2312. No host shots recorded in the checked vacancy after 60 frames.

Trial: cap aggregate parallel writes at three batches, eligible capture
after 30 frames. fan-fast and fan-repeat each took 63 distribution
frames vs fan-b 85. Replay 222/162, activation 2372/2312, first shot
26.891/25.953 s vs 23.234 s previously. No demonstrated end-to-end
gain. Investigate scheduling and time before promotion. All three
ten-fighter trials passed supported state/effect checks through 2400.

## Earlier custom fighter activation

--swap-window with --parallel-files enables BT3_CHECKPOINT_SWAP_WINDOW.
Allow offsets 4,6,...14 in the 60-frame observation period for this
fixture. Preserve at least 12 frames of notice and 49 frames between
swap and input. Check earliest eligible scheduling, binding on both
original peers, and subsequent state, effects and attacks.

Windows localhost fbf104d78252a98e, ten fighters through 2400.
sim-window-a saved 54 and 50 frames for tickets 2 and 3 at their
observed confirmations. Seat starts 1532/1898/2262. Third first shot
22.782 s vs fan-fast/repeat 26.891/25.953 s. sim-window-loss saved 52
frames for ticket 2, dropped seat 2 at 737280 bytes and admitted its
replacement at 2252, first shot 21.281 s. Both passed. Observed
42-frame loads are fixture-specific. No WAN or arbitrary roster proof.

## Local server preview with on-demand player launch

On the prepared development PC open Start Local Server Preview.cmd.
Choose stock, prepared custom or saved warrior before startup. When
the first checkpoint is published, press J within 30s to spawn the
local player or Q to close. Focus the game when the seat activates.
This is the timed four-fighter fixture, one human and local supporting
processes, no remote hosting. Existing demo commands still auto-join.

Windows fbf104d78252a98e: preview-test1 requested the prepared slot via
clients/join.request after generation 2, received generation 3, passed
through tick 2400 with 150 matched attack frames and no input gaps.
preview-13909-28687 used the actual 1/J console path with stock,
received generation 3, passed through 2400 with no gaps (idle player).
Saved library selection was not exercised in this pass.

## Separate localhost host and player launchers

On the prepared PC open Host Local Preview.cmd. When ready, open
Join Local Preview.cmd on the same machine. Uses the prepared slot.
The server owns the host and supporting guest. The player process
creates its own output folder and connects to loopback port 19358.
No shared join marker, checkpoint folder or finish file between roles.
Keep one preview at a time. Host runs 90 seconds after publishing.
Press Q in the appropriate console to stop that role. The native game
reports connection loss at host shutdown. No LAN listener enabled.

split-host-a / split-player-a used a scripted player on Windows,
generation 4 tick 481, seat active 2344, custom bound 2337.
Separate post-run comparisons through 2400 matched 137 guest and
64 player samples for state and effects, 60 matching attack frames
in [2344,4000), zero host input gaps. The two .cmd entry points also
reached active and exited zero on timeout in an idle run.

### Persistent two-seat preview

The standalone preview uses two relay players in a four-actor free-for-all.
Q stops the coordinator. The startup timeout remains. A running match has
no demo countdown. Scores are per actor in the host console. Confirmed
frames commit kills and deaths. The respawn uses terrain and separation
checks and falls back to the current position if no candidate passes.

Run port/tests/tag_persistent_ffa.py --data port/build/checkpoint-probe/editor-data
on Windows with the local slot and edited fixtures. In ffa-81e92e3e43 both
custom player clients connected together, sent pad attacks, and agreed with
the two producers on forced damage respawns at source frames 3601 and 4801.
After both disconnected a fresh process verified frame 7871, activated at
8044 and sent attacks through 8884. The harness stopped at 9000. This covers
the earlier admission failure after the diagnostic tick limit. Live admission
proofs continue in memory while the large diagnostic tail output is disabled.

Remaining limits include eight selection history entries, two supporting
simulation seats, slot-based scores, and growing text logs. Verify actual
combat KOs and extended sessions on separate machines before shipping.

### Three-player standalone FFA, five actors

The preview starts two supporting producers and allows three joining players
in a 2+3 native layout. All fighters use the existing FFA rules. The earlier
four-actor forced-KO regression remains the default for tag_persistent_ffa.py.
Use --natural for sustained Triangle attacks or --mixed for charge and fire.
Both modes use three independent local client processes and no damage probe.

- ffa-9971296b4d reached 18000 frames. All three sent attacks. Actor 4 KO'd
  actor 0 at 11507 and the host logged actor 0 attacking again at 12653.
  Offers began at 2224, 3124 and 6904. Unsupported effect tasks delayed the
  next usable checkpoint from boundary 2879 until 6249. Keep the safety check.
- ffa-64aa2844e0 reached 18000 with each player dealing recorded damage.
  The original KO assertion failed because this spaced volley produced no KO.
  The reports were checked separately with check_session against saved logs.
  Mixed checks hits, natural still requires an actual KO.

These were local Windows development runs with scripted inputs. Three-device
testing, repeated natural KOs, long-session seat turnover beyond the selection
limit, and packaging the standalone preview remain outstanding.

### Opening group and late replacements on Windows

The five-actor private preview overlaps the file transfer and capture and
checks for a supported checkpoint every simulation tick while a receiver
is waiting. Opening seats can hold inputs while the rest of the initial
group pins its snapshots. The wait expires 900 input frames after the first
offer and cannot hold an already playing client. This trades some latency
for the first seat for a shorter wait for the last one. No change to
ordinary rooms. The third offer (queue to scheduled start, 60 input frames
per second) was 31-36 seconds in local runs compared with about 93 in
ffa-9971296b4d. This excludes client startup and is not a network benchmark.

- ffa-3faaa56c91 recorded a KO and then failed roster preflight on rejoin.
  Actor 0 had 75 pose nodes instead of 66 for character 3, costume 0.
  Suppressing battle damage costume reloads in persistent FFA only got
  later attempts past roster restore. Damage and respawn remain enabled.
- ffa-09f80e04b2 passed the default two-seat forced KO test including two
  respawns with matching coordinates, an empty room and a returning player.
- Three packaged loopback clients choosing the same saved fighter received
  seats and exited cleanly with all 14 files checked unchanged.
- port/tests/tag_persistent_ffa.py --turnover with --data pointing at the
  isolated test library uses actual combat inputs and two seat changes.
  ffa-231bdabc0f rejected a replacement after tick 7791 with active impacts.
  ffa-4ec0cb1b7a rejected after tick 7058 even without impacts.
  ffa-7335b12d23 loaded tick 7100. At 7110 the aura and libc RNG already
  diverged, with the host ahead by 97 draws. Blink diverged by 7170.
  The peers already in the room matched their common samples.

ffa-3e90cf9694 showed different aura draw ordering on the first tick
following boundary 15143. Normalize live aura task traversal by owner
before persistent FFA updates. Preserve native slots and all proof checks.
BT3_FFA_TRACE_JOIN=1 in the development driver collects bounded late
samples and a diagnostic RNG dump. Leave it off in ordinary play.

ffa-0ab92f96a4 passed --turnover through 24000 frames. Third admission
33.92 simulation seconds. Two natural KOs (9793 and 18363), verified
replacements (15491 and 19811), shots after both returns in seats 2 and 4.
511 matching canonical sections for return1 through tick 9180. Return2
joined after the diagnostic sample range and passed live proof only.
Three identical packaged fighter selections and clean exit passed again.
Single machine only. Separate computers, unrestricted sustained fire and
longer turnover remain unverified. No launcher publication.

### Persistent preview damage and preferences

The stock damaged costume is enabled again. The validated roster's gauge
variant drives the receiver's private reload job before live pose restore.
The game still rejects differing pose graphs or unverified snapshots.
ffa-9af17e3088 recovered the first seat, but the second snapshot had an
aura task mask of 30 instead of the receiver's 31. Requiring all five
during startup delayed the third connection in ffa-8e47946827. Only
defer incomplete aura snapshots after confirmed KOs on five-actor hosts.

ffa-d6e9fd6150 --turnover passed to 24000 on Windows loopback. Third
seat 35.98s from queuing. Actor 0 damaged model prepared at warmup 269
on both returns, proofs 15491/19691, seats 3 and 2 fired. Natural KOs
at 10511 and 22693. Both returns followed the first KO. This does not
exercise every model variant or indefinite absence of an aura task.

Standalone preview imports bounded combat and camera values from
settings.txt into private files. No arbitrary external mod loading.
Three packaged clients with the same saved fighter and enabled combat
flags connected and closed, 14 library files and settings unchanged.
test_ffa_preview.py covers command parsing and settings. With simulated
console input a real empty server restarted, became ready, then stopped.
Press ~ in the hosting terminal for players, scores, restart and stop.
Restart disconnects clients. No cross-PC or complete move coverage yet.

## Persistent preview standings and scripted fill

55cd52d8 added F6 standings and a short confirmed KO notice. In local
Windows ffa-c4cfb3ba9f the two joins saw both KOs, then a fresh client
received sequence 2 silently after the initial clients disconnected.

The ten-fighter baseline ffa-099eb28309 reached frame 18000 but failed
the natural KO assertion. The lobby rows are grouped by team while
actors are interleaved. For the persistent 5+5 case only, explicitly
assign the actor's pad to its matching index. Reserve three human relay
streams (2-4) as before. Record ten input lanes so all other fighters
can receive host-generated scripted inputs without enabling private AI
or reading the console on a remote machine.

ServerPreview choice 3 hosts ten fighters. Choice 1 still hosts five.
Use choice 2 for either join. Two scripts run by default. The terminal
accepts bots N, addbot, removebot, fill N (total including assigned
players), bots (status), difficulty easy/normal/hard (attack frequency).
These control pad activity. Uncontrolled fighters remain in the arena
and can be hit. Totals belong to slots. This is not native CPU strategy.
Human relay ownership takes priority even before a console refresh.

Windows loopback ffa-5182afe654 passed through 8400. Three player seats,
seven scripted opponents on hard, then zero, then two on easy. Hit logs
showed damage from all ten actors. Third seat scheduled after 57.02 s.
The staged ten-fighter executable accepted three clients using the same
saved Slot 01 via Join. All four processes exited 0. Fourteen library
files and settings matched. No public network or launcher test here.

ffa-9668206372 ten fighters with hard fill after all three offers:
the third seat was scheduled after 36.87 simulation seconds. Passed
through frame 18000. At 13625 actor 2 knocked out actor 8. Each client
showed that KO exactly once. Actor 8 dealt damage again after recovery.
These were local processes. Rejoin under full bot load remains unproven.

## Expanded persistent FFA preview and turnover

Standalone host choice 3 supports four input lanes on ten actors.
The high two bits of the roster schedule allow four replacement lanes.
Further expansion requires a revised roster encoding. Host choice 1
retains three player seats on five actors. One additional read-only
viewer (choice 4) joins via verified roster history and the checkpoint
proof. The host includes that viewer in later fighter distribution and
confirmation, without accepting controller messages or fighter uploads.
Hard scripted opponents now choose between melee and ranged attack by
target distance. Console map 1 and map 2 restart the session, disconnect
players and clear scores. Stage 2 is the better-tested default.

Windows local evidence, separate runs:
- ffa-69151e3536 two live bot takeovers and two replacements completed
  with manual bot control intervention. Capture was blocked by active
  gEftKiBlastClass tasks. These remain outside the transferable state.
- ffa-bb8f779741 --turnover --ten passed unattended through 24000.
  Two natural KOs at 18141 and 20471, both replacements attacked.
  Second return queued at 19129, control scheduled at 23612. This
  preceded the spectator changes. The coordinator now also rearms on
  distribution completion if the snapshot preceded the final file.
  That rearm is unit-tested, not yet timed under a second long run.
  Bots use melee briefly during stale captures without changing player
  commands. Maximum three seconds per window, at least 480 frames
  between starts. No forced acceptance of unsafe state.
- ffa-212fcdf7ab on stage 1, continuous fire prevented fourth capture.
  ffa-0898a029d9 stage 1 with spaced attacks rejected a proof for the
  third join during parallel load. Do not assume either is fixed.
- ffa-59540b7e2d --viewer passed including second fighter, scoreboard
  and viewer departure. ffa-ff5b48ab54 --four passed on stage 2 with
  mixed inputs to 6600. Fourth queued 1312, scheduled 4532.
- Staged Windows runtime with scripted terminal input changed from
  stage 2 to stage 1 on restart and published on both. Packaged Windows
  run with four identical Slot 01 fighters plus a spectator verified
  the final bind on the viewer. All processes exited 0, settings and
  fourteen library files unchanged. All tests used loopback.

## Dedicated Server menu and joins under fire

The Windows preview adds Dedicated Server (Preview) to both online home
pages. The entry starts the adjacent ServerPreview.exe once in a separate
console. Host, Join, Watch and Back retain their existing IDs. The regular
game can stay in its lobby. The separate FFA Preview.cmd starts the test
engine without replacing Play.exe or TagTeam.exe. Run on trusted LAN/VPN
only. Use matching builds because the preview roster format changed.

Two simulation peers retain controllers 0 and 1. The ten-actor preview
allows up to eight remote inputs using a three-bit lane and 29-bit scheduled
frame. Character history is bounded to 16 selections and the existing
19 session resources including linked forms. Five-actor hosting stays at
three seats. The initial ten-fighter group shares one 60-second simulation
deadline. It can wait up to eight seconds after the last scheduled swap for
a confirmed post-load checkpoint within that deadline. Active players
never enter this waiting state again.

A ten-fighter join can reuse a snapshot from the current roster taken
before character distribution. Snapshot age at selection is limited to
1,800 frames. Additional feed batches use a 600-frame window reconstructed
from the original stamped, confirmed inputs within 2,400 frames of the
live head. The receiver still needs a current matching state proof before
control. The fixed diagnostic endpoint moved to tick 4800 on this path
while the ongoing 30-tick samples and freshness requirement remain.
The bot assist also watches frame progress when a capture fails eligibility
before it produces a refusal report. This does not serialize unsupported
live effects. Continuous fire beyond the retained window can still block
a new join.

Windows loopback evidence
- ffa-1115ff33df five concurrent custom clients through frame 7200 on
  stage 1, before the subsequent late-join changes.
- ffa-166a48cb8a and ffa-59fc240ff3 reproduced a timeout during fire.
  ffa-e6cf5bc8e4 backfilled but failed the old tick 2400 deadline.
- ffa-9eb6d89dbb passed --four --late --continuous --map-id 1 to frame
  8400. All three prior clients shot during admission. The fourth used
  snapshot 3377, backfilled from 3394 at head 4328, verified at 6159 and
  fired at 6276 after queue promotion at 3600 (44.60 simulation seconds).
- Five console tests, backfill ring wrap and rejection checks, rendered
  dedicated-launch, dedicated-party, host and address checks passed.
  The lobby opened the packaged coordinator. No multi-PC tests or full
  regular online match regression in this pass.
- ffa-6cdf10c446 passed --four --players 6 on stage 2 through frame 8400.
  All six clients attacked with independent seats, including repeated
  character packages. The last 600 frames took 14.735 seconds with
  eight game processes on one PC. Seats seven and eight remain untested.


## Beta 59 experimental private LAN candidate

Windows local loopback, map 2, ten actors. The game hash for the second
candidate (PreviewGame.exe, SHA-256) is e9e7b5f3ae854c76a105287ff70deeafba2709339cc2f28aef9b199891158945.
The normal game is byte-identical to Beta 58. The optional entry points
are engine/FFA Preview.cmd and engine/ServerPreview.exe.

The preloaded receiver queue now allows 210 seconds on ten actors, with
a 225 second outer deadline. Transfer stalls still time out independently.
Initial groups of seven or eight can wait for up to 7200 simulation frames,
sharing one deadline. Once active, players cannot be paused by later joins.
Do not publish incomplete aura task masks to fresh FFA receivers. This
defers capture, so sustained attacks can still delay joining. During
earlier turnover tests the state check rejected replay across active
combat. The exact cause of intermittent divergence remains open. A rejected
pre-admission verification can start one clean client session. No proof
check is skipped and the rejected process never receives control.

Evidence with port/tests/tag_persistent_ffa.py and local imported data

- ffa-d947d92d36 --four --players 8 through 9600, all eight entered
  together at 7343. Last 600 frames took 16.728 seconds on one PC.
- ffa-becf31d8bd --four --players 7 through 9000. Both runs checked
  independent controls, repeated custom packages, attacks and progress.
- ffa-38774fcf70 --ten --turnover --gameplay through 24000. Both bots
  took over, two replacements verified at 16299 and 20379 and attacked.
  Natural scores at 18327 and 22817. No retry required on that run.
- retry-8717a4403 forced BT3_CHECKPOINT_VERIFY_BAD_HASH_TEST on the
  first watch0 only. Rejected serial 3 at 2259, accepted serial 8 at
  3219, controlled seat 2 at 3332, confirmed a shot.
- Seven preview console, preferences and retry checks. Signed archives
  verified locally. The upgrade preserved 169 test files. Upgraded preview
  passed native charge guard, transformation burst, four Blast 2 checks
  and menu launch, party, host and join address checks.

Not published. Confirm actual cross-PC play on a trusted private LAN or VPN.
External scripts, unrestricted effects and public internet exposure are
outside this test. Bot removal leaves the fighter inactive. Map changes and
restarts clear scores, bot configuration and all connections.


## Dedicated server setup and empty fighter slots

The new Online Lobby > Dedicated Server (Preview) screen supersedes the
earlier console-only launch and inactive fighter limitation. Use matching
builds on a trusted private LAN or VPN. The preview uses TCP 19358. Do
not forward it publicly.

- Set Server IP to the host's private IPv4 address on both computers.
  For a solo test leave it at 127.0.0.1. Save favorite stores one IP in
  the saves directory. Load favorite restores it without connecting.
- Choose Set up a server, cycle the five or ten fighter limit, map 1 or 2,
  starting bot count and each bot's behavior. Select Start server.
  Leave that console running. The host may also join from the lobby.
- Join opens the normal fighter picker. Select a saved custom base fighter
  or a stock form. Stock selections are generated as temporary single-form
  fighters using the matching roster source. This preview does not transfer
  picker equipment or alternate costumes. Spectate skips character selection.
- In the server console press ~ and enter bots to list the actual active
  slot numbers. Use difficulty 2 idle, difficulty 2 easy, difficulty 2 normal
  or difficulty 2 hard for slot 2. Global difficulty resets overrides.
  These are scripted opponents. Idle keeps a targetable fighter on the field.
  Use removebot 2 to vacate slot 2, bots 0 to remove all bots, addbot for
  another bot or fill 5 to maintain five fighters including humans.
  Slots remain allocated internally for reuse. Map 1, map 2 and restart
  disconnect players and reset the session to its launch settings.
  Q outside command mode stops the preview.

Windows local checks on the development machine:
- Three independent players and seven bots. The host, simulation peer
  and all three clients recorded vacant actor masks 0, 995 and 992 as
  seven bots were removed and two were added back.
- Packaged loopback host with an idle and a normal bot. A stock selection
  reached Player seat active. A separate run drove the native setup screen
  and custom picker through to relay input on seat 2.
- Eight console/setup tests, native menu captures, favorite save/load,
  party navigation, normal stock selection and single-form custom reopen.
  The legacy linked-form reopen test expects a different fixture and
  did not pass with the single-form library.

Local preview only. Physical cross-computer testing and signing are pending.

## Beta 59 dedicated preview loadouts

The dedicated preview now carries the chosen linked form, alternate costume
and eight equipment IDs from the same team selector as regular rooms. For
non-default selections, the dedicated-only TTWFFA01 package includes the
selection in its verified bytes. Default selections keep TTWPK001. Choose
a costume available on every linked form. Stock picks remain single-form
temporary fighters. Changing equipment consumes another session selection.

The two-form Windows fixture used reciprocal transformation slot 0 links.
Regular host and guest verified both forms, transformed, returned to base
and preserved saved libraries. Menu-only tests check deferred selection and
reopening, since actual sharing begins when all players ready up.
Packaged local five-fighter FFA tests verified a two-form fighter with
costume 1 and item IDs 1 through 8 on all three processes before relay
control. A separate controller-scripted menu run selected costume 1 with
default gear and reached the same control point. The full native combat
effects of every item and physical cross-PC play remain unverified.
The signed update was applied to a separate Beta 58 test copy and
preserved all 22 checked personal files.

## Beta 60 preview — form-aware late join

The regular Online Lobby now starts the separate preview from the setup page.
Built-in fighters use the native roster, including the normal R3 conditions.
A private receiver loads the active model and costume from the inspected
checkpoint, keeping the selection and item bindings. Custom form changes are
restricted to the same verified package. Warmup reconciles missing aura tasks
and body lightning using local resources before full battle preflight.
An unsupported sample cannot supply a seat proof. The persistent receiver
continues past the offline trace endpoint and still requires a matching
fresh host proof before forwarding input.

Run port/tests/tag_ffa_stock_forms.py DATA PORT INDEX COSTUME with a
matching preview build. The fixture expects a neutral R3 target one ID above
the selected base. This convention is test-only. -4 selects roster ID 3,
-30 selects 29 and charges first, and 0 selects the reciprocal linked pair
from the test library. The fixture waits for publication after the change,
then starts a separate client and checks its model, proof, second seat and
continued play. Local Windows runs passed for IDs 3 to 4 with costume 1,
29 to 30, and linked session IDs 512 to 513 with default and alternate
costumes. Packaged menu hosting and custom joining also passed. Coverage
is representative. Testing on separate PCs and other form paths remains.
