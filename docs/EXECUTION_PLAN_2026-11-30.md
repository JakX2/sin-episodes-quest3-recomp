# SiN Episodes executable-independence and Quest feasibility execution plan

**Adopted:** 2026-11-30  
**Canonical, editable task tracker:** [GitHub issue #1874](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874)  
**Applies to:** Original `server.dll`/`client.dll` recovery, native Windows reconstruction, Android/Quest 3 feasibility, and mainline integration.

> This document is a durable engineering handoff. **The goals below are not completed gameplay/port milestones.** Keep detailed acceptance checkboxes, evidence and status updates in issue #1874. For historical milestones see `research/phases/`, especially [Phase1856 PR #1873](https://github.com/JakX2/sin-episodes-quest3-recomp/pull/1873).

## Project objective

Recover *the actual gameplay behavior* of 2006 SiN Episodes: Emergence into independently compiled and increasingly **independently state-owning** game code. Establish Windows correctness using the original compatible Source engine, then prove a usable ARM64/Quest engine integration path. This is not a game rewrite with similar mechanics.

**A successful subsystem removes original DLL behavior/state dependencies for a scoped runtime path** and demonstrates that path actually executing under an engine. Independent compiled wrappers that still read original mutable state are intermediate results, not full independence.

## Work order (priority, not fake timelines)

| Priority | Track | Near-term deliverable | Acceptance evidence |
|---|---|---|---|
| P0, immediately | **Quest engine source/ABI feasibility** | Evidence-backed engine candidate matrix and build/modify decision | Android engine source/permissions/build/test-hook proven, or exact blockers recorded |
| P1, engine-dependent | **Original SiN content smoke test** | One owner-held original SiN map + dependency/compatibility report | Runtime log of map/asset load and explicit limits; geometry ≠ gameplay |
| P2, in parallel | **Native Windows Magnum vertical slice** | Coherent fire, ammo, hit/damage and associated *owned state* through native compiled code | Real-engine invocation traces and zero retail game-DLL calls/reads/writes **inside that scoped implementation** |
| P3, after engine access | **ARM64 game module integration** | Engine actually invokes custom ARM64 callback, then Magnum path on device | Reproducible build, target-device run, verified callback/gameplay path |
| P4, parallel | **Safe repository convergence** | Tested integration branch and mainline migration plan | Merge-base audit, 29 diverged main commits accounted for, tests pass, no history loss |
| P5, later | **Campaign reconstruction** | Other weapons, player/entity systems, active network/serialization, HUD, save/load, Grunt/AI, scripted campaign, VR input/performance | Reproducible gameplay on real targets; no synthetic-only completion claims |

### First hard gate: the Android engine must actually be available

[SourceVR](https://github.com/tinsarfal/SourceVR)'s public README currently supports **content mods**, not drop-in custom `client.dll`/`server.dll` code; its publicly browsable root does not supply an engine source tree (checked 2026-11-30). [Valve's Source SDK 2013](https://github.com/ValveSoftware/source-sdk-2013) has game code but is **not proof** of an Android-ready compatible SiN engine. Find source availability/license/build details first. Do not write a speculative ARM64 loader for an unverified engine interface.

Record evidence in `research/quest/ENGINE_FEASIBILITY.md`, including engine revision, permitted use, ABI/module mechanism, Android build reproducibility and blockers. If there is no modifiable engine, keep Windows native recovery moving and record Quest as blocked instead of claiming it's on track.

### First meaningful gameplay target: Magnum

Use the original retail Windows game as a behavioral oracle in a **disposable owner test copy**, with independently compiled code plus a reversible SHA-gated compatibility harness. Track the entire firing path: input → state/ammo/timing → trace/hit → damage → network/client feedback. Integrate in coherent groups, not isolated single-byte getters.

Acceptance has separate gates:
- **W1:** real engine invokes owned Magnum behavior/state; within the scoped implementation, no original `server.dll`/`client.dll` calls, reads, or writes remain. Scope and unrelated runtime dependencies must be enumerated precisely.
- **W2:** active network/prediction/client feedback is exercised, not just copied metadata, and compared to original behavior.
- **Q2/Q3:** an Android engine **actually invokes** independent ARM64 game code and later executes the corresponding path on device. Loading assets alone is not enough.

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
2. Choose the **highest-priority unblocked gate**. Engine feasibility first; otherwise independently executable Magnum code/tests. Do not stall unrelated Windows work solely because Quest engine source is unavailable.
3. Produce an actual deliverable: code + test, verified engine candidate/build, owner test kit, or written compatibility experiment with negative results. Keep scope finite and reversible.
4. Record original vs owned dependency boundary, test/CI outcomes, exact branch and commit, and what remains **unproven**.
5. Update issue #1874 with a concise evidence-backed session log and next unblocker. Only check off criteria with actual acceptance evidence. The issue is the persistent memory across separate chats and autonomous runs.

**Next immediate actions:** establish modifiable Android engine availability and document Q0; independently test Phase 1856 `IsRestoring()` actual real-game invocation during save/load; trace the Magnum path and select the first owned state/function cluster; inventory integration conflicts between main and the cumulative branch.
