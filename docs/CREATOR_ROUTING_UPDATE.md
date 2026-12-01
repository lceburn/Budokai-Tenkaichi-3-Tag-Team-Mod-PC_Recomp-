# Creator routing and spectator controls

## Targeted creator separation

The menu now calls `moves` Melee moves, `style` Stats and `effects` Ki blasts. Recipe keys and donor choices are unchanged. Stats remains the existing stats/template donor; Melee moves remains the baseline for fighting behavior and inherited techniques. Charging and the other supported animation selectors replace their existing motion groups without becoming stat or effect selectors.

Ki blasts supplies Triangle projectile effects. Charging aura (`chargefrom`) independently selects the animated L2 charge effect; Charging body animation selects the L2 body motion. Each of the five special attacks keeps effects from its explicitly selected technique, otherwise Melee moves. An explicit per-attack effect choice has highest priority. Camera selections and aura colour are reapplied independently. Both complete generation and incremental editing/reset use this precedence. Builder 51 refreshes older native resources on an unchanged Save all, preserving recipe identity and routed filenames.

Effects (`bodyfx`) independently selects extra body lightning. Default inherits Melee moves; an explicit donor supplies its lightning flags, including no lightning for donors such as Burter. Only parameter bits `0x0c` are copied, matching the runtime lightning enable/frequency checks. Other parameter flags, stats, motions, Aura Source, L2 charging, projectile and special-attack resources are preserved. Complete generation and incremental saves apply the same operation to every intact/damaged costume; reset restores the current Melee moves donor. The legacy recipe key `effects` continues to mean Ki blasts.

Transformation animation (`anim_transform`) replaces the R3 body-motion clips independently of Melee moves. Default keeps the complete inherited motion pack. The eight supported slots cover native lead/loop/end tracks and BT4's additional lead-in at motion 420. Form targets, costs, sequence behavior, aura and attack resources remain unchanged. BT4 embedded models validate scaling ranges against 440 motions; BT3 models retain their 414-motion bound.

Character donor lists support left/right paging through seven visible rows, preserving the row where possible and clamping a short final page. Up/down retains its single-row behavior. L1/R1 selects special-attack slots and form costs; accepting/cancelling a donor retains its existing behavior.

PC shared billboard and ribbon task pools now hold 60 effects each, with the ribbon node bank increased proportionally from 500 to 750. Task and node allocation, exhaustion, cleanup and repeated reuse are checked together. These are visual capacities; projectile counts, hit simulation and damage are unchanged. This adds headroom under heavy effect load, but does not establish a fix for every mid-flight projectile visibility report.

Aura Source controls the runtime aura preset used for flames, model lighting and ki trails. The reference also leaves the shared character effects pack unchanged when only Aura Source changes; that pack contains ki/charge effects and loop cameras and must not be reassigned wholesale. Black aura colour is now accepted by the body-light tint, matching particle and model tint handling. Native ability inheritance still applies when Aura Source is Default.

The reference's controlled `anim_melee` example accepts the recipe but produces the baseline animation pack. This does not establish a safe animation-only melee transplant. That native control remains unavailable; copying attack events from another fighter as a cosmetic override would change gameplay and is outside this targeted correction. The sword-dependent attack issue is deferred.

Photo Mode exit keeps the selected camera mode and existing local pose/zoom without resetting the camera. Game camera resumes normal tracking. Frozen-photo input restrictions, manual-view button passthrough on/off, analog camera controls, Select cycling, overlay/rollback guards and battle cleanup retain their behavior.

Explicit Aura Source takes priority over inherited aura abilities. Default keeps native Move Set aura behavior. The choice is carried in the model's animation metadata, including when that model is shared online. Aura black (`000000`) is a valid color.

Default stance uses Move Set animations and standing stream, scaled to the body. An explicit Stance donor replaces those animations and its standing stream. Body geometry stays independent. Effects changes and aura-color edits preserve camera choices; both Blast 2 loop-camera selectors now override their attack donors.

Twelve saved custom characters/forms are supported. Existing IDs remain stable; slots six through twelve use 256 through 262 to avoid the game's 255 no-character sentinel. Linked families longer than seven occupy multiple roster cells instead of suppressing the custom roster. Four direct transformation links per fighter and the nineteen-form room budget are unchanged. The saved library pages eight rows at a time using Left/Right. Saved slots hold disk resources and registry metadata, not twelve simultaneously resident fighter models; per-model texture-table and checked shading-bank limits remain enforced independently.

Whole-head assembly keeps ordinary body texture bindings separate from auxiliary fade uploads and relocates fade indices and aliases. Retained material pixels and palettes were compared against original body uploads across twelve Zangya, Broly and Caulifla head swaps. The 241-donor compatibility matrix retained its prior 230 successes and eleven unsupported combinations.

After updating, select an existing affected character and use Save all to rebuild its older generated resources without changing its recipe or selected identity. The refresh marker is published atomically with those resources. New characters use the updated builder immediately. Surface-color choices require saving pending part changes first.

F1 > Spectator offers Button passthrough while in spectate mode, off by default. In manual Free, Follow or Overview views, enabled passthrough forwards fighter buttons while analog sticks remain camera inputs. Select remains reserved when camera cycling is enabled. Shoulder buttons, triggers and stick clicks no longer also manipulate the camera. Game camera restores normal input. Frozen Photo Mode and automatic death-spectator views retain their existing input rules.

Verification covers production override assembly, runtime aura precedence, all exposed animation groups, loop-camera preservation, twelve-slot routing/export/install/cleanup, sanitizer-backed room lifecycle, saved-character refresh, spectator controls and live Windows rendering and transformations. These checks do not establish support for every donor combination.

## Surface recoloring

Recoloring reads original palettes and shading ramps rather than transforming shared resources repeatedly. Surfaces with different edits receive independent shading bindings; identical results share one upload. Unchanged assignments preserve the complete original model. Mesh and facial-animation geometry is preserved while shading references can change.

The first displayed surface retains its saved recipe key. Additional palettes using the same pixel pattern receive distinct keys, allowing independent edits without repurposing the original selection. Auxiliary fade uploads are no longer listed as editable surfaces. Facial-expression palettes receive the exact color transform selected for the assembled face slot.

Existing generated resources from builder versions 47 through 49 refresh to version 50 when the selected character is saved, including an unchanged Save all. Recipe content, routed filenames, form links, selected identity and unrelated library entries are preserved. Capacity failures reject the edit before publishing any model data.

PC recolouring supports up to 64 shading rows when their actual address ranges fit. The stock bank remains at GS block `0x3D00`; larger banks grow down from `0x3D40`, leaving the normal 64×64 CLUT tint target and every normal/facial/fade palette upload intact. Creator validation and runtime binding share the same layout calculation, and both mesh and CPU seam references use the selected base. Indexed fade uploads inside some native shading ranges do not contribute to the shading-address cursor. The 128-entry texture-table limit and transactional rejection of genuine address exhaustion remain enforced.

The PC renderer uploads a complete shading range once per draw instead of once per row; per-row lighting substitutions retain their original ordering. Expansion tests compare all recoloured mesh/facial ramps against isolated edits across mixed Zangya/Kefla SS/Chi-Chi/Pan, Broly/Goku, Caulifla/Goku and Kibitokai/Vegeta assemblies. They also protect texture windows, CPU seams and fade-only ramps, test order independence and reject invalid addresses without changing the model.

The sanitizer regression checks byte-exact identity edits for all 241 donor models, single-surface edits for the 240 donors with structurally valid upload tables, and distinct material identities for all 23 palette-alias donors. One pre-existing malformed upload table remains rejected for actual edits. Multi-surface tests compare each material's mesh and facial-animation shading against an isolated edit and verify request-order independence and unchanged geometry. Costume/damage generation and a mixed Broly/Goku head are also covered.

### Blink and speech replacements

All alternate eye and speech textures are uploaded into the assembled model's `faceTex` slot. Their stored donor addresses do not identify their destination after head assembly. Facial recoloring now follows that same runtime slot, including replacement textures whose addresses still name their original donor. Unrelated body palette edits leave those facial sets untouched. The actual face selector is tested for default, both blink frames and all four alternate speech sets; mixed-head palette regressions cover Kefla, Kefla Super Saiyan, Goku (End), Zangya and Kibitokai across intact/damaged costumes. Builder version 50 refreshes saved resources from versions 47–49 on Save all.
