# SiN Episodes Android and Meta Quest 3 execution plan

**Adopted:** 2026-11-30 · **Objective clarified:** 2026-12-01  
**Canonical, editable task tracker:** [GitHub issue #1874](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874)  
**Applies to:** Original `server.dll`/`client.dll` recovery, native Windows reconstruction, Android/Quest 3 feasibility, and mainline integration.

> This document is a durable engineering handoff. **The goals below are not completed gameplay/port milestones.** Keep detailed acceptance checkboxes, evidence and status updates in issue #1874. For historical milestones see `research/phases/`, especially [Phase1856 PR #1873](https://github.com/JakX2/sin-episodes-quest3-recomp/pull/1873).

## Project objective

**Objective:** Run the original SiN Episodes: Emergence campaign on ARM64 Android and Meta Quest 3 using each player's lawfully owned retail assets. Deliver a flat-screen Android gameplay build as the preferred first device milestone, then Quest 3 VR with native controller input, stereo rendering and usable performance. Flat-screen Android is a deliberate engineering milestone, not an absolute technical prerequisite to a VR-first engine path.

**Means:** Recover actual 2006 game behavior into independently compiled, independently state-owning client and server code. Windows and the compatible original Source engine are the behavioral verification platform, not the final product. Engine availability and custom ARM64 module invocation are the critical path. This is not a remake with similar mechanics.

**Target to pin:** record the authorized engine revision, SDK/header set, compiler/NDK and module ABI in `research/quest/ENGINE_FEASIBILITY.md`. The intended engine family is Source SDK 2013-compatible single-player Source, with SourceVR as the preferred Android/Quest runtime. Pin Valve's public `singleplayer` revision `77567eb4bce8d7b6b7f73e929fcde3a331c0216e` as a **desktop reference candidate**, not as a verified SourceVR ABI or granted license. The exact Android SDK/ABI remains UNVERIFIED and Q0 is BLOCKED. Keep portable game logic separate from engine and platform ABI adapters.

**A successful subsystem removes original DLL behavior/state dependencies for a scoped runtime path** and demonstrates that path actually executing under an engine. Independent compiled wrappers that still read original mutable state are intermediate results, not full independence.

## Work order (priority, not fake timelines)

| Priority | Track | Near-term deliverable | Acceptance evidence |
|---|---|---|---|
| P0, immediately | **Android engine source/ABI feasibility (critical path)** | Evidence-backed engine candidate matrix and build/modify decision | Android engine source/permissions/build/test-hook proven, or exact blockers recorded |
| P1, engine-dependent | **Original SiN content smoke test** | One owner-held original SiN map + dependency/compatibility report | Runtime log of map/asset load and explicit limits; geometry ≠ gameplay |
| P2, in parallel | **Native Windows Magnum vertical slice** | Coherent fire, ammo, hit/damage and associated *owned state* through native compiled code | Real-engine invocation traces and zero retail game-DLL calls/reads/writes **inside that scoped implementation** |
| P3, after engine access | **ARM64 game module integration** | Engine invokes custom ARM64 callback, then Magnum path on flat-screen Android and Quest 3 VR | Reproducible device builds, verified callback and gameplay, measured VR input/performance |
| P4, parallel | **Safe repository convergence** | Tested integration branch and mainline migration plan | Merge-base audit, all divergent main commits accounted for, tests pass, no history loss |
| P5, later | **Campaign reconstruction** | Other weapons, player/entity systems, active network/serialization, HUD, save/load, Grunt/AI, scripted campaign, VR input/performance | Reproducible gameplay on real targets; no synthetic-only completion claims |

### First hard gate: the Android engine must actually be available

[SourceVR](https://github.com/tinsarfal/SourceVR)'s public README currently supports **content mods**, not drop-in custom `client.dll`/`server.dll` code; its publicly browsable root does not supply an engine source tree (checked 2026-11-30). [Valve's Source SDK 2013](https://github.com/ValveSoftware/source-sdk-2013) has game code but is **not proof** of an Android-ready compatible SiN engine. Find source availability/license/build details first. Do not write a speculative ARM64 loader for an unverified engine interface.

Record evidence in `research/quest/ENGINE_FEASIBILITY.md`, including engine revision, permitted use, ABI/module mechanism, Android build reproducibility and blockers. If there is no authorized modifiable Android engine, keep Windows game-code recovery moving as a parallel means to the Android/Quest objective, not as a substitute deliverable. Seek a maintainer-supported custom module path; if unavailable, evaluate other engines with lawful provenance. Do not equate ARM64 library compilation or WebXR with Android-native gameplay.

### Source SDK 2013 adaptation (desktop test bed, parallel to Q0)

The project already has archived SourceVR 0.5.5 static evidence: separate AArch64 game modules, native `VClient017` and `ServerGameDLL010`, server fallback through 004, and 47/78 server/client virtual entries. Original SiN exposes 003/011 with 31/48 entries. See the [factory report](../research/phases/sin-sourcevr-055-native-game-factory-abi.md) and [topology report](../research/phases/sin-sourcevr-055-real-game-vtable-topology.md). No direct ABI equivalence is established.

Valve's pinned SDK 2013 singleplayer headers advertise 009/017, unlike current master 012/017. Prefer the singleplayer reference, subject to permission and verified interface behavior. The intended artifact is an independently authored SiN gameplay integration against the chosen SDK base classes, not copied original PE32 objects or a mere factory alias. No complete SDK-based SiN mod tree was identified in the current repository.

- **S0 (new desktop adaptation subgate):** verify permission and exact SDK/engine build, then build and load a minimal independently authored client/server module on Source SDK Base 2013 Singleplayer, using its actual interfaces.
- **S1:** load an owner-held SiN map in that desktop engine; record missing entity factories, BSP/model/material/script compatibility and datamap/network differences. Prior user HL2 map logs are useful evidence, not proof of this exact SDK revision.
- **S2:** register the real Magnum/player/ammo entity path and connect recovered portable behavior to actual SDK base-class services; verify original behavior against the Windows 2006 oracle. Track each entity/class separately as evidenced, implemented, SDK-compiled, engine-exercised, original-parity tested, and Android/Quest-exercised.
- **ARM64 boundary:** keep platform-specific types, pointer layouts, calling conventions, engine lifecycle, save/network adapters outside portable gameplay. Verify selected ARM64 module interface and actual invocation independently under Q0/Q2. Desktop 2013 success does not prove SourceVR compatibility.

S0–S2 are additional adaptation checkpoints, not replacements for Q0–Q3 or W1/W2. Avoid treating every recovered RTTI class as a separately required entity; use map evidence, original factory aliases, and shared SDK base functionality to prioritize.

### First meaningful gameplay target: Magnum

Use the original retail Windows game as a behavioral oracle in a **disposable owner test copy**, with independently compiled code plus a reversible SHA-gated compatibility harness. Track the entire firing path: input → state/ammo/timing → trace/hit → damage → network/client feedback. Integrate in coherent groups, not isolated single-byte getters.

Acceptance has separate gates:
- **W1:** real engine invokes owned Magnum behavior/state; within the scoped implementation, no original `server.dll`/`client.dll` calls, reads, or writes remain. Scope and unrelated runtime dependencies must be enumerated precisely.
- **W2:** active network/prediction/client feedback is exercised, not just copied metadata, and compared to original behavior.
- **Q0:** authorized usable Android engine, documented custom module mechanism, pinned SDK/ABI and reproducible build.
- **Q1:** original owner-held map loads on the selected engine with an itemized compatibility report.
- **Q2:** Android engine actually invokes independent ARM64 game code on device, with versioned runtime evidence.
- **Q3:** the corresponding Magnum gameplay path runs on device; establish the flat-screen Android milestone first where practical, then verify the Quest 3 VR path. Record each separately. Loading assets alone is not enough.
- **Final acceptance:** the original campaign is playable on Android and in Quest 3 VR with owner assets, correct gameplay, save/load, input, audio/visual feedback and device performance. W1/W2 remain Windows verification gates, not final product milestones.

### Repo convergence: treat the branch history carefully

The 2026-11-30 compare between `main` and the Phase1856 feature branch showed **divergence** (+7,119 feature-side commits, +29 main-only commits, snapshot only). Don't treat the number of `feature/` branches as a count of unmerged patches. Find a cumulative tested tip and audit the merge base/main-only changes. Create a reversible integration branch; reconcile reviewed changes; run synthetic + owner-target gates; update the public README, roadmap, status, and handoff *only after* proving the candidate's actual capabilities. Do not force-push or mass-squash.

### Evidence and integrity rules

Report two different measures on every meaningful PR:
1. **Recovery coverage:** functions/class layouts/behavior characterized, with confidence and provenance.
2. **Executable independence:** which functions and mutable state are owned and actually invoked; original game-DLL functions, globals, constructors, callbacks, serializers, and network tables still borrowed.

Use `binary-verified`, `experiment-verified`, `reference-model`, `hypothesis` exactly as defined by `docs/HANDOFF.md`. A mock test, green CI, crash-free session, installed shadow vtable, or descriptor count is not evidence that the game executed recovered behavior.

Never publish retail executable bytes/DLLs, source disassembly dumps, licensed game maps/assets or private Drive material in public GitHub or hosted CI. Validate original behavior against owner-held copies; preserve SHA gates and rollback paths; respect engine SDK/port licenses.

## Instructions to the next contributor / scheduled engineering session

1. **Open [issue #1874](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874) first.** Review recent comments/checklist status, `main` and the latest active feature PR; avoid duplicate work.
2. Choose the **highest-priority unblocked gate**. Prioritize authorized Android engine access/ABI and real device execution; while Q0 is blocked, advance the Windows behavioral oracle and owned gameplay toward W1/W2. Count a test only as evidence for a named dependency/gate. Do not pursue perfect Windows independence as an end in itself or stall portable recovery solely because engine access is unavailable.
3. Produce an actual deliverable: code + test, verified engine candidate/build, owner test kit, or written compatibility experiment with negative results. Keep scope finite and reversible.
4. Record original vs owned dependency boundary, test/CI outcomes, exact branch and commit, and what remains **unproven**.
5. Update issue #1874 with a concise evidence-backed session log and next unblocker. Only check off criteria with actual acceptance evidence. The issue is the persistent memory across separate chats and autonomous runs.

**Next immediate actions:** request maintainer guidance on the custom Android game-module path and permitted access; evaluate lawful alternatives if unavailable; record the exact SDK/ABI only when verified. In parallel, use the validated owner-test package for the original Windows save/load invocation and progress the actual Magnum gameplay/active-networking ownership boundary. Preserve the tested main-reconciled integration baseline. Do not substitute new metadata counts for gameplay evidence.
