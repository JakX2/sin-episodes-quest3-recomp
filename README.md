# SiN Episodes: Emergence | public reverse-engineering research

## Current native integration baseline (2026-12-01)

The [execution plan](docs/EXECUTION_PLAN_2026-11-30.md) and [master issue #1874](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874) govern active work. Exact baseline [dc9f078](https://github.com/JakX2/sin-episodes-quest3-recomp/commit/dc9f0780ac71f593adf551953acc248feea6156f) passed all three [cumulative CI jobs](https://github.com/JakX2/sin-episodes-quest3-recomp/actions/runs/46541251258): Win32 independent client/server DLL compilation and seven focused CTests; full-header portable Magnum (70 cases), inventory (8), lifecycle (18); and original-free client metadata regressions. These are **experiment-verified controlled tests**, not an original-engine gameplay boot. Live input, tracing/MultiDamage, outer life-state, active serialization/HUD and Quest engine integration remain outstanding.

This branch is a reviewable convergence candidate incorporating the separately reviewed main-only history. See [main reconciliation ledger](research/phases/2026-12-01-main-reconciliation.md) and [Quest engine feasibility](research/quest/ENGINE_FEASIBILITY.md). Candidate-specific validation is pending at creation. The historical research summary below is retained for provenance.

> **Current decompilation-first research (21 November 2026):** recover
> original 2006 `server.dll` and `client.dll` behavior before implementing
> native Windows, Android or Quest gameplay. Server Phase537 authenticates
> 944 bytes of original Grunt fallback and assault helper logic.
> The client sequence includes:
> Phase538 original 1,220-byte VClient011::Init (interface prefix mapped),
> Phase539 five additional game-system helpers (525 bytes),
> Phase540 four original VGUI/HUD bootstrap helpers (239 bytes),
> Phase541 complete VGUI factory resolver (586 bytes),
> Phase542 four token-converter registry methods (638 bytes),
> Phase544 eight converter red-black insertion/rotation functions (2,528 bytes),
> Phase545 eight distinct 12-byte string-token tree methods (2,678 bytes),
> and Phase546 eight original string-comparator, constructor and casefold helpers (827 bytes), including the HUD converter's static casefolded default. Phase547 adds nine distinct original node/index, array-growth, and string-page methods (615 bytes). Phase548 authenticates another six original global token-table lifecycle and symbol/string resolver methods (553 bytes). Phase549 authenticates five VClient011 level startup/shutdown and owned-global cleanup methods (646 bytes). Phase550 separately authenticates four CVoiceStatus update/bitfield methods (635 bytes). Phase551 adds eight distinct CVoiceStatus 32-byte-key hash and blocking-toggle functions (657 bytes). Phase552 adds 13 more native CVoiceStatus vtable, singleton, callback and timer methods (749 bytes), including its authenticated MSVC RTTI. Phase553 verifies the exact voice_ban.dt V1 binary persistence methods (3 more methods, 322 bytes). Phase554 authenticates four original bit readers (232 bytes) and VoiceMask's 32+32+8 field ordering. Phase555 independently proves the matching original server 9-byte VoiceMask sender, zero-byte RequestState, and eight new native server methods (855 bytes), with a 0.3-second original timer. Phase556 authenticates nine additional CVoiceGameMgr server command/bitfield/compare functions (890 bytes), including original class RTTI and the native vban/VModEnable parsing branches. Phase557 traces the original VoiceMask recipient path to five complete CRecipientFilter/player-resolution helpers (318 bytes), with original IRecipientFilter RTTI. Phase558 pivots to SiN-specific Grunt combat speech: five distinct original server CAI_Sentence dispatch, policy, queue and diagnostics methods (877 authenticated bytes), with an original-free C++17 reference and SHA auditor. Phase559 authenticates another five complete original server gameplay methods (1,828 bytes), including the 1,327-byte Grunt prioritized combat selector, target handle and linked-entity eligibility/group-count rules. Phase560 authenticates nine more complete original methods (1,124 distinct server bytes) and recovers linked-group condition admission, shared bitmap reservations, filtered member iteration, and group identity checks. Phase561 authenticates four more complete bitmap-cache methods (855 native bytes): original strict time deadline at group +0x74, 30.0-second maintenance, record cache +0x5C/+0x60/+0x6C, and bit set/clear/test wrappers. Phase562 adds seven original group-constructor and membership methods (917 native bytes), verifying 120-byte allocation, the 16-member cap, prior-group detachment, owner linking, notification paths and record-index updates. Phase563 adds five complete original group-handle helper methods (402 distinct native bytes), proving forced eviction is handle-array compaction only, append has no intrinsic bounds or duplicate check, and membership search compares serial-resolved entity pointers (including null/null). Phase564 adds ten native Grunt virtual/group methods (376 distinct original bytes), confirming group +0x690 sets owner +0x9C4, virtual +0x154 resolves the +0x8A0 handle into an entity-keyed reservation, and +0x750 chooses real GRUNT_LAST_OF_SQUAD/GRUNT_MAN_DOWN dialogue based on eligible remaining members. Phase565 authenticates nine more native Grunt speech selector/getter methods (432 server bytes): event-based GRUNT_FLANK, GRUNT_DIE vs GRUNT_MUTANTDEATH, and GRUNT_PAIN vs GRUNT_TAUNT with native x87 thresholds and one-second cooldown. Phase566 authenticates five full original route-distance methods (259 server bytes), proving GRUNT_FLANK's original >240.f metric measures cached cumulative waypoint distance with per-segment 2D/3D metric and native x87 fsqrt. Phase567 authenticates nine more original component/route methods (783 code bytes), tracing Grunt virtual +0x40C to original +0x8F8 navigation allocation, +0x24 waypoint-chain initialization and the GRUNT_FLANK metric getter. Phase568 authenticates six original route-mutation methods (390 native bytes): first waypoint replacement, ordered advancement and pool-release, last-distance cache invalidation, additional external segment distance, and old-state-dependent engine-time flag. Phase569 authenticates seven additional original methods (389 native bytes) identifying navigator +0x28 candidate-holder transfer into +0x24 active route, original 0->4 route state sequence, nullable candidate regeneration and serial-checked navigation handle resolution. Phase570 authenticates five original node-pool methods (437 native bytes): actual forward-chain pool release, holder reset, 48-byte waypoint allocation/prepend, and a distinct matching-ID splice branch deliberately kept unresolved in host code. Phase571 resolves that previously incomplete matching-ID splice, proves it releases the incoming waypoint and reconnects only its successor, and authenticates four new waypoint construction/tail-access methods (206 original code bytes), including REP-STOSD overwrites. Phase572 resolves navigator virtual +0x54 as the original 894-byte route-candidate generator, authenticates an adjacent 5-byte vtable method (899 new server bytes total), verifies 11 native call edges and original 0.1/0.01 double gates, and bounds the remaining opaque spatial predicate. Phase573 authenticates the original 612-byte four-way waypoint-kind spatial dispatcher at 0x22071C50, its native 4-pointer table, eight E8 calls, unsigned out-of-range status -4, and signed nonnegative result admission. Phase574 adds four authentic complete original Grunt waypoint-kind-0 clearance methods (656 native bytes), including x87 XY-only distance, native -2 rejection, navigation entity-handle metric scaling of exactly 1.0/2.6/10.0 and the optional second clearance wrapper. Phase575 verifies the shared original 549-byte 0x2206EF20 dual-trace clearance method, its conditional second 0x2206E730 call, candidate state 6/virtual +0xF4 gate, original 0.1 and 0.0625 constants, and distinct source-vs-trace return-point semantics. Phase576 authenticates three original methods (2,633 native server bytes), including 2,523-byte post-clearance candidate filter 0x22071040, its mutable 2D normalize/length helper 0x22027C30 and original candidate virtual+0xF4 pointer gate 0x22139F60. Gameplay Phase580 authenticates nine additional original Grunt-specific speech methods (307 native bytes), the 0x50..0x54 NPC animation-event jump table, GRUNT_GO_ALERT/ANNOUNCE/REFIND/LOST_* original token dispatch, and queue-dependent 5-15s lost-speech versus 10s alert cooldown. Gameplay Phase581 authenticates the 1,330-byte original Grunt-specific animation-event override at 0x22351C20 with 122 entry dispatch table and 44 CALLs; nine event IDs have dedicated branches while 113 delegate to generic NPC event dispatch. Event 0x8C gates GRUNT_GO_ALERT on a 1-in-4 native random draw before independent post-event callbacks. Gameplay Phase582 authenticates two additional complete original gamecode methods (241 native bytes): common numeric NPC signal dispatch (0x22049C20), x87 16-bit angular quantization (0x22028200), and bounded Grunt event 0x8D and 0x92 timing/side-effect chains without duplicating the Phase581 method bytes. Gameplay Phase583 authenticates two more complete original gamecode methods (431 native bytes), revealing 0x22049A60's numeric request-to-schedule mapping (0x0F special, translated 10->6 fallback) and 0x22049B50's current-action gate before 0x220417D0 state transition. Phase584 authenticates three original gamecode methods (932 native bytes): the five-round request virtual normalization 0x22049870, context-sensitive registered lookup 0x220EEBD0, and callback-order-preserving state transition 0x220417D0. Phase585 authenticates the complete original 241-byte weighted registration selector 0x220EB1C0, preserving null-list zero versus empty-list -1, record key/flag/weight fields, negative weight early return, and per-entry random replacement. Phase586 authenticates five original registry/accessor methods (472 native bytes), verifying a 212-byte direct record stride, revision-min refresh, string-to-ID resolution through original native converters, fallback token Unknown, and whole-list refresh before weighted selection. Phase587 authenticates four new original Grunt private activity-resolution methods (855 server bytes), proving Grunt vtable +0x338/+0x33C map shared ACT_RANGE_ATTACK1/ACT_RELOAD/ACT_IDLE to kneeling or low variants, ACT_RUN/ACT_WALK to aiming variants, and weapon_grenadelauncher special-case to runtime activity values. Phase588 authenticates the original 274-byte Jetpack Grunt ACT override (including 78 original jump-table bytes), eight exact Grunt/Jetpack NPC RTTI class identities and ACT_JETPACK_IDLE/MOVE/RELOAD (208/213/218) selection by strict three-vector length >50. Phase589 authenticates six additional complete original functions (618 bytes) tracing Jetpack Grunt +0x1024 serial-handle initialization and acquisition by native ai_base_physics_flying name, reciprocal flying-entity +0xC50 owner handle, and original owner +0x36C to attached +0xC24 vector copy, without asserting what the attached +0xC18 vector represents physically. Phase590 authenticates the complete original 1,146-byte Jetpack animation-event override at vtable +0x444, including 178 native jump-table bytes, 9 Jetpack-specific animation IDs, 133 generic fallback entries and 26 E8 native calls. Source-verified IDs 0x9F/0xA0 alter +0xFEC; event 0x54 uses the attachment-aware Grunt fallback. Phase591 authenticates the entire original 560-byte flying-attachment event filter 0x2238B3C0 with 52 event IDs and 72 bytes of embedded tables. Four special IDs return true; 0x38/0x3C return false with side effects, and all other IDs including 0x54 return false. This proves Jetpack event 0x54 continues into inherited Grunt 0x2235BFD0. Phase592 authenticates the 3,340-byte inherited Grunt event switch plus 72-byte intermediary (3,412 new original bytes), all 156 table entries, 100 original direct E8 calls, and reveals the optional owner+0xC18 component marker gate that may consume event 0x54 before shared NPC+0x5A8 and GRUNT_FLANK. Phase593 authenticates the 360-byte original CNPC_EliteGrunt-specific +0x444 override: event 0x03 has a distinct strict >3.0-second voice/timer/request gate, 0x43 uses owner+0xFDC serial-handle predicate and +0xFD9 result before optional forwarding, 0x47 uses Elite callbacks and 1.0f timer, while event 0x54 forwards directly to Phase592 Grunt. Other activities delegate to the Phase587 original Grunt converter. Exact names are verified against 16 actual original shared ACT registrations. A supplemental SHA-pinned original common activity initializer identifies literal shared names such as code 6 ACT_WALK, 10 ACT_RUN, 15 ACT_SCRIPT_CUSTOM_MOVE, 25 ACT_FLY, 30 ACT_HOP, and 154 ACT_DO_NOT_DISTURB; the generic 921-entry initializer is not counted as new Grunt gameplay source bytes. Native flag/budget gates, 16-pass bound and statuses -3/-2/-1 verified; the already-authenticated 0x22071A20 caller ignores the callee's AL and resets report status/entity/vector/delta when the reported entity matches its direct or derived identity (original post-call source witnesses and host tests added). Engine-dependent candidate scan remains explicitly unimplemented.
> These method counts are distinct where noted; whole-function hash
> authentication is **not** equivalent to complete source translation.
>
> [Decompilation evidence and priorities](docs/DECOMPILATION_FIRST_PRIORITY_20261121.md)
> | [Original Grunt fallback](research/phases/2026-11-21-original-mobgrunt-combat-fallback-844-decomp.md)
> | [Client Init prefix](research/phases/2026-11-21-original-client-vclient011-init-interface-decomp.md)
> | [Client Init tail](research/phases/2026-11-21-original-client-init-tail-and-game-system-lifecycle.md)
> | [VGUI/HUD bootstrap](research/phases/2026-11-21-original-client-vgui-hud-bootstrap-decomp.md)
> | [VGUI factory resolver](research/phases/2026-11-21-original-client-vgui-factory-array-resolver-decomp.md)
> | [Type-converter registry](research/phases/2026-11-21-original-client-hud-type-converter-registry-decomp.md)
> | [Converter red-black insertion](research/phases/2026-11-21-original-client-converter-red-black-insertion-decomp.md)
> | [String-token tree](research/phases/2026-11-21-original-client-string-token-red-black-tree-decomp.md)
> | [Native string comparator modes](research/phases/2026-11-21-original-client-token-comparator-variants-decomp.md)
> | [Native token storage and string pages](research/phases/2026-11-21-original-client-token-storage-sentinel-capacity-pages-decomp.md)
> | [Global symbol token lifecycle and string ownership](research/phases/2026-11-21-original-client-token-lifecycle-global-table-reset-and-string-ownership.md)
> | [VClient011 level lifecycle and shutdown](research/phases/2026-11-21-original-client-vclient011-level-lifecycle-shutdown-decomp.md)
> | [Original CVoiceStatus player bitfields and server commands](research/phases/2026-11-21-original-client-voice-status-players-and-server-commands-decomp.md)
> | [Original voice blocked-key hash and toggle](research/phases/2026-11-21-original-client-voice-block-identity-hash-and-toggle.md)
> | [Original CVoiceStatus RTTI and lifecycle](research/phases/2026-11-21-original-client-cvoice-status-vtable-construction-messages-and-periodic-tick.md)
> | [Native voice_ban.dt V1 persistence format](research/phases/2026-11-21-original-cvoice-status-voice-ban-dt-persistence.md)
> | [Original VoiceMask 72-bit wire payload](research/phases/2026-11-21-original-client-voicemask-72-bit-message-layout.md)
> | [Original server VoiceMask/RequestState producer](research/phases/2026-11-21-original-server-voicegame-voicemask-requeststate-producer.md)
> | [Original CVoiceGameMgr commands and bitfields](research/phases/2026-11-21-original-server-voicegame-clientcommand-and-bits.md)
> | [VoiceMask recipient filtering and player resolution](research/phases/2026-11-21-original-server-voice-recipient-filter-and-player-resolution.md)
> | [Original Grunt sentence policy and queue chain](research/phases/2026-11-21-original-grunt-sentence-dispatch-and-queue-phase558.md)
> | [Original Grunt combat selector and linked target-group gates](research/phases/2026-11-21-original-grunt-combat-target-group-phase559.md)
> | [Grunt linked-group admissions, bitmap reservation and filtered iteration](research/phases/2026-11-21-original-grunt-group-admission-and-iterator-phase560.md)
> | [Original Grunt 30-second group bitmap refresh and bit access](research/phases/2026-11-21-original-grunt-linked-group-bitmap-refresh-phase561.md)
> | [Original Grunt group constructors and membership lifecycle](research/phases/2026-11-21-original-grunt-group-construction-membership-phase562.md)
> | [Original fixed group handle-array eviction and serial pointer equality](research/phases/2026-11-21-original-grunt-handle-array-eviction-phase563.md)
> | [Original Grunt group pointer virtuals, reservation release and squad speech](research/phases/2026-11-21-original-grunt-group-virtuals-and-squad-voice-phase564.md)
> | [Original Grunt flank, death, pain and taunt speech selection](research/phases/2026-11-21-original-grunt-pain-flank-death-sentence-phase565.md)
> | [Original Grunt flank trigger's 240-unit cumulative waypoint distance](research/phases/2026-11-21-original-grunt-flank-waypoint-distance-phase566.md)
> | [Original Grunt +0x8F8 navigation component, route owner and waypoint initialization](research/phases/2026-11-21-original-grunt-navigation-component-construction-phase567.md)
> | [Original Grunt route first-waypoint replacement, advancement and cache invalidation](research/phases/2026-11-21-original-grunt-route-first-advance-phase568.md)
> | [Original Grunt candidate-to-active navigation route promotion and ownership](research/phases/2026-11-21-original-grunt-navigation-candidate-promotion-phase569.md)
> | [Original Grunt 48-byte waypoint pool, route-chain free and identity-aware splice](research/phases/2026-11-21-original-grunt-route-waypoint-pool-splice-phase570.md)
> | [Original waypoint matching-identity splice, release sequence and constructor last-writes](research/phases/2026-11-21-original-grunt-waypoint-identity-splice-phase571.md)
> | [Original Grunt 894-byte navigation candidate route generator and native admission gates](research/phases/2026-11-21-original-grunt-navigation-route-candidate-generator-phase572.md)
> | [Original Grunt route waypoint-kind four-mode spatial dispatch and signed result](research/phases/2026-11-21-original-grunt-navigation-spatial-mode-dispatch-phase573.md)
> | [Original Grunt waypoint-kind-0 clearance, -2 status and nav scale selection](research/phases/2026-11-21-original-grunt-mode0-spatial-clearance-phase574.md)
> | [Original Grunt dual-trace clearance return points and x87 status decisions](research/phases/2026-11-21-original-grunt-two-trace-clearance-phase575.md)
> | [Original Grunt post-clearance candidate selection, 2D normalization and bounded entity scan](research/phases/2026-11-21-original-grunt-postclearance-candidate-filter-phase576.md)
> | [Original Grunt animation events 0x50..0x54 and native announce/alert/lost speech rules](research/phases/2026-11-21-original-grunt-animation-events-speech-phase580.md)
> | [Original Grunt-specific 122-entry animation event override and 0x8C alert gate](research/phases/2026-11-21-original-grunt-animation-event-override-phase581.md)
> | [Original Grunt events 0x8D/0x92, numeric NPC signals and quantized angle conversion](research/phases/2026-11-21-original-grunt-animation-numeric-signals-phase582.md)
> | [Original Grunt numeric request mapping, action admission and raw schedule-state routing](research/phases/2026-11-21-original-grunt-numeric-action-routing-phase583.md)
> | [Original Grunt five-round action translation, registry query and transition ordering](research/phases/2026-11-22-original-grunt-action-translation-phase584.md)
> | [Original weighted Grunt action registration and record-index selection](research/phases/2026-11-22-original-grunt-weighted-action-registry-phase585.md)
> | [Original Grunt named action registration, record access and revision refresh](research/phases/2026-11-22-original-grunt-named-action-registration-phase586.md)
> | [Original Grunt ACT remapping virtuals, kneeling/aim activities, entity-handle and weapon delegates](research/phases/2026-11-22-original-grunt-activity-virtuals-phase587.md)
> | [Original Jetpack Grunt activity override, eight RTTI classes, jetpack movement/reload ACT IDs](research/phases/2026-11-22-original-jetpack-grunt-activity-phase588.md)
> | [Original Jetpack Grunt flying attachment acquisition, serial handles and reciprocal owner/vector link](research/phases/2026-11-22-original-jetpack-flying-attachment-phase589.md)
> | [Original Jetpack Grunt virtual +0x444 event override, 142 event IDs and attachment-aware Grunt fallback](research/phases/2026-11-22-original-jetpack-grunt-event-dispatch-phase590.md)
> | [Original flying-attachment 52-ID event filter, six special cases and confirmed Grunt 0x54 forwarding](research/phases/2026-11-22-original-flying-attachment-event-filter-phase591.md)
> | [Original inherited Grunt event switch, 156 cases, optional component consumption and precise GRUNT_FLANK event route](research/phases/2026-11-22-original-grunt-inherited-animation-parent-phase592.md)
> | [Original Elite Grunt event 0x03/0x43/0x47, 3-second voice gate and inherited 0x54 forwarding](research/phases/2026-11-22-original-elite-grunt-animation-event-phase593.md)
> | [Phase 594: cross-class Grunt/Elite/Jetpack event 0x54 handoff regressions and optional-component consumption](research/phases/2026-11-22-original-grunt-family-event-integration-phase594.md)
> | [Phase 595: SHA-gated original Grunt +0xC18 component assignment/callsite probe, synthetic-only test](research/phases/2026-11-22-original-grunt-c18-component-probe-phase595.md)
> | [Phase 596: original retail Grunt +0xC18 candidate-address triage and Ghidra provenance handoff](research/phases/2026-11-22-original-grunt-c18-candidate-triage-phase596.md)
> | [Phase 597: Grunt current AI behavior pointer and override-marker structural correlation (hypothesis, no new native bytes)](research/phases/2026-11-22-original-grunt-active-behavior-host-correlation-phase597.md)
> | [Phase 598: SHA-gated retail Grunt eight AI behavior vtable +0x60/+0x7C native target probe](research/phases/2026-11-22-original-grunt-eight-behavior-vtable-target-probe-phase598.md)
> | [Phase 599: authenticated eight original Grunt event handler targets and Ghidra function-boundary handoff](research/phases/2026-11-22-original-grunt-eight-behavior-event-targets-phase599.md)
> | [Phase 600: self-validating Ghidra headless runner for 13 original Grunt behavior targets (no new native method claims)](research/phases/2026-11-22-original-grunt-ghidra-headless-original-provenance-phase600.md)
> | [Phase 601: nine authenticated original Grunt event methods (7,925 native bytes), event 0x54 clears active behavior marker](research/phases/2026-11-22-original-grunt-behavior-event54-native-phase601.md)
> | [Phase 602: five authentic original Grunt behavior activity methods (792 bytes), Takecover remaps and precise Standoff boundary](research/phases/2026-11-22-original-grunt-behavior-activity-virtuals-phase602.md)
> | [Phase 603: native RTTI proves CAI_BehaviorHost<CAI_BaseNPC>, 86-byte constructor initializes +0xC18 null and vector zero](research/phases/2026-11-22-original-grunt-behavior-host-rtti-ctor-phase603.md)
> | [Phase 604: four complete original Grunt behavior selection/transition methods (331 bytes), current +0xC18 pointer proven](research/phases/2026-11-22-original-grunt-active-behavior-selector-phase604.md)
> | [Phase 605: original Grunt +0xA4 corrected to Savegame Restore; AI_Behaviors version 2, three whole methods (652 bytes)](research/phases/2026-11-22-original-grunt-ai-behaviors-save-restore-phase605.md)
> | [Phase 606: actual MobGrunt runtime first-eligible behavior priority, three whole methods (240 bytes), C++ host parity test](research/phases/2026-11-22-original-mobgrunt-runtime-behavior-priority-phase606.md)
> | [Phase 607: all eight original Grunt behavior eligibility +0x18 methods (659 bytes), one-INT3 Assault and Follow boundary corrections](research/phases/2026-11-22-original-grunt-eight-eligibility-methods-phase607.md)
> | [Phase 608: source-authenticated Follow +0xE4 serial-handle/bit15 eligibility continuation (115 bytes), safe host tests](research/phases/2026-11-22-original-grunt-follow-eligibility-handle-phase608.md)
> | [Phase 609: four original Assault handle resolver/missing-target helper methods (204 bytes), dual guard state reset](research/phases/2026-11-22-original-assault-serial-handle-guards-phase609.md)
> | [Phase 610: original Assault x87 timing, zero/four-second threshold and marker +0x26 finite-state host parity (no duplicate native body count)](research/phases/2026-11-22-original-assault-timer-eligibility-phase610.md)
> | [Phase 611: original Assault +0x20 shutdown and entity relationship unlink (two complete methods, 220 native bytes), safe host tests](research/phases/2026-11-22-original-assault-deactivate-link-phase611.md)
> | [Phase 612: end-to-end host regression for Grunt priority, Assault timer eligibility, same-pointer lifecycle and owner-safe shutdown](research/phases/2026-11-22-original-grunt-assault-lifecycle-integration-phase612.md)
> | [Phase 613: loadable, versioned Grunt behavior C ABI with real Linux shared-library and Win32 x86 LoadLibrary host tests](research/phases/2026-11-22-grunt-behavior-loadable-native-host-c-abi-phase613.md)
> | [Phase 614: attach loadable Grunt behavior sessions only to confirmed existing engine-owned NPCs; generation-safe detach/reuse, Win32 x86 regression](research/phases/2026-11-22-original-grunt-native-npc-attachment-phase614.md)
> | [Phase 615: opt-in Win32 original server proxy loads Grunt C ABI bridge while preserving original CreateInterface, four real x86 loader regressions](research/phases/2026-11-22-windows-proxy-optional-grunt-bridge-probe-phase615.md)
> | [Phase 616: owner-only retail process Grunt bridge preflight with x86 PE32 gate, inherited opt-in flag and PID-specific trace verdict](research/phases/2026-11-22-owner-only-grunt-bridge-retail-preflight-phase616.md)
> | [Phase 617: authenticate original Assault +0x1C RET/+0x24 behavior bridge virtual0/+0x28 RET, fix live Grunt C ABI no-op activation (3 methods, 9 bytes)](research/phases/2026-11-22-original-assault-lifecycle-activation-vslots-phase617.md)
>
> These are original-binary-authenticated research artifacts, **not playable
> replacement DLLs**. Historical Phase56 scaffold sections below are retained.


**Status:** Phase 56 starting scaffold. Builds and runs as a **standalone native C++17 test library**. **Not a playable game, Source engine DLL, Android APK, or functional Quest 3 port.**

This repository begins turning the project's earlier assembly-driven research into one accumulative implementation with a host boundary. The original 2006 `server.dll` and `client.dll` are **not** included, nor are Half-Life 2 DLLs, proprietary models, maps, scripts or game assets.

## Preserved reverse-engineering research

The public [research index](research/README.md) includes Phase 44–55 original research reports, original verifier scripts where retained, provenance hashes, and partial earlier enemy/difficulty/vehicle notes. Archived findings are **not** automatically playable functionality.

## Welcome, contributors

This independent, unofficial project is designed to be **forkable and maintainable**.
If the original organizer steps away, start with [the handoff guide](docs/HANDOFF.md)
and the [contributing guide](CONTRIBUTING.md). Source code is provided under
[MIT](LICENSE); **the original games and engine are not**. See
[assets and rights guidance](docs/IP_AND_ASSETS.md).

## Try it

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The current CMake project builds `sin_weapon_runtime` and a `sin_weapon_runtime_tests` executable. The tests use a fake host and **synthetic fixture ammo capacity/model/FOV values**; they demonstrate integration behavior but do not establish live gameplay accuracy.

## What works in the prototype

- Source-style zoom button edge recognition (`0x00080000`) and a guarded ADS toggle/restore reference.
- Shared animation activity selection including assault-rifle unzoomed recoil activity mapping.
- Sequencing of activity-to-sequence lookup, model/offset bind and animation playback; missing sequences do not trigger a bind.
- Explicit no-HMD-FOV-change behavior in VR mode. Flatscreen FOV transitions are available to a host.
- Engine-event-driven ammunition transfer; ammunition is *not* refilled immediately upon beginning reload.
- Conservatively modeled single-round reload **only if externally enabled**. The original runtime enabling path is unproven.
- Holster flow that exits ADS and cleans up reload state before requesting holster animation.

## Not yet implemented

- Real SourceVR or Android/ARM64 engine hookup; no VR runtime bindings, headset position or motion controller interaction.
- Weapon models and animation sequences, real `ZoomFOV` settings, aim poses or reliable gun-specific script values.
- A complete state machine for all original reload timings, owner checks, and attack gates.
- Enemy AI, dynamic difficulty, vehicles, map scripts and campaign integration.
- Original game execution validation.

## Project layout

```text
include/sin_compat/     Public host-agnostic weapon API
src/                    Compatibility prototype implementation
tests/                  Mock-host integration tests
third_party/research/   Unmodified clean-room behavioral reference headers from earlier research
docs/                   Roadmap, status and evidence limitations
.github/workflows/      Linux CMake build/test CI (activates when hosted on GitHub)
```

## Connecting to a game engine

Implement `sin_compat::IWeaponHost` for the selected SourceVR branch. This requires correct engine lifecycle integration for resolving weapon activity sequences, viewmodel binding, animation playback, and *flatscreen-only* FOV changes. The engine is responsible for deciding the authoritative reload transfer event, ensuring a valid owner/weapon, providing per-gun settings, and storing game state.

This prototype deliberately does **not** claim to be a drop-in replacement for Ritual's compiled gameplay modules. See `docs/STATUS.md` for evidence and integration gaps.

## Repository hygiene

Never commit original `server.dll` or `client.dll`, extracted maps, models, assets, game archives, or personal game installation files. The `.gitignore` excludes common formats; review every file before publishing.

## Quest 3 headset-testable tech slice (not the native game)

A small, independently authored WebXR dock encounter is available under [docs/quest3-prototype/](docs/quest3-prototype/). It can be hosted over HTTPS and tried in Quest Browser with Touch controllers. **This is not an APK, SourceVR adapter or the original SiN game**, and cannot substitute for real native client/server integration. See its [acceptance criteria](docs/quest3-prototype/MILESTONE.md).
