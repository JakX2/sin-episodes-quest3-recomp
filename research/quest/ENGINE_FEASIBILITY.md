# Android and Quest engine feasibility / Q0 — 2026-12-01

**Decision: BLOCKED.** The project has no verified, authorized and reproducible
Android/Quest Source engine build that accepts an independently built SiN
game module. Continue Windows W1 in parallel. This is a feasibility decision
and not a claim that SourceVR itself fails to run its supported games.

**End target:** original SiN campaign on Android ARM64, then Quest 3 VR using owner-held assets. Flat-screen Android is the preferred first milestone; a compatible VR-first engine is also acceptable if it can meet both product goals. Windows is the verification platform, not the primary product.

**Target pin:** intended family = Source SDK 2013-compatible singleplayer Source; preferred device runtime = SourceVR. Proposed desktop reference = Valve SDK `singleplayer` commit `77567eb4bce8d7b6b7f73e929fcde3a331c0216e`. Exact SourceVR-compatible SDK, ABI, build/toolchain and permissions remain unresolved. The current portable ARM64 library is not a game module linked to a verified engine.

## Existing interface evidence and reference selection

The owner describes SourceVR as derived from the Android Shield HL2/Portal implementation. This lineage is owner-reported; the exact upstream source revision is not independently established.

| Evidence | Client | Server | Scope |
|---|---|---|---|
| Original SiN 2006 | VClient011 | ServerGameDLL003 | Archived original PE32 evidence |
| SourceVR 0.5.5 (seven archived profiles) | VClient017 | ServerGameDLL010; engine tries 010–004 | Archived SHA-pinned AArch64 registration/loader evidence, not a new binary scan |
| [SDK 2013 singleplayer eiface.h](https://github.com/ValveSoftware/source-sdk-2013/blob/77567eb4bce8d7b6b7f73e929fcde3a331c0216e/src/public/eiface.h) and [cdll_int.h](https://github.com/ValveSoftware/source-sdk-2013/blob/77567eb4bce8d7b6b7f73e929fcde3a331c0216e/src/public/cdll_int.h) | VClient017 | ServerGameDLL009 | Proposed desktop reference; names fit archived request range, not verified ABI |
| [SDK 2013 master eiface.h](https://github.com/ValveSoftware/source-sdk-2013/blob/3e957b70b167929f120360115d359d1ecb4c1699/src/public/eiface.h) and [cdll_int.h](https://github.com/ValveSoftware/source-sdk-2013/blob/3e957b70b167929f120360115d359d1ecb4c1699/src/public/cdll_int.h) | VClient017 | ServerGameDLL012 | Current public header revision is not a direct version match |

Existing [factory evidence](../phases/sin-sourcevr-055-native-game-factory-abi.md), [loader evidence](../phases/sin-sourcevr-055-native-engine-module-loader.md), [vtable topology](../phases/sin-sourcevr-055-real-game-vtable-topology.md) and [native probe limitations](../../docs/SOURCEVR_NATIVE_MODULE_PROBE_NOV07.md) establish the archived module boundary and explicitly do not establish authorized custom module deployment. No new APK extraction is needed to answer the historical interface-name question.

The singleplayer [license](https://github.com/ValveSoftware/source-sdk-2013/blob/77567eb4bce8d7b6b7f73e929fcde3a331c0216e/LICENSE) describes modified Valve games. Confirm applicable permissions for SiN integration before incorporating/distributing SDK-derived code. Do not equate matching interface names with binary compatibility or permission.

The desktop test bed should validate the actual SDK Base 2013 Singleplayer engine, owner map compatibility, and entity registration before attempting an ARM64 game module. The 49-classname/43-server-class [HL2 runtime crosswalk](../2026-11-04-original-dll/reports/SiN_Original_Missing_Entity_Code_Crosswalk_DeepDive_17.md) is a useful first backlog; it is not the complete SDK class gap. No complete class-gap count is newly verified here.

## Pinned upstream evidence

| Candidate | Checked revision and evidence | Android/ARM64/custom module | Permission and decision |
|---|---|---|---|
| SourceVR | [f34b0c8 README](https://github.com/tinsarfal/SourceVR/blob/f34b0c878cc55c402e9ffea5c498dd65ebbe11b2/README.md), public root at that revision contains only .gitignore and README | Existing Quest/PICO APKs and content mods; README expressly excludes mods with their own client.dll/server.dll. No public engine build tree, custom native module ABI or build instructions found there. | No engine-source license or authorized build access established. Ask maintainer for supported custom-module API and permission. **No-go until verified.** |
| Valve Source SDK 2013 | [3e957b7 README](https://github.com/ValveSoftware/source-sdk-2013/blob/3e957b70b167929f120360115d359d1ecb4c1699/README.md), [license](https://github.com/ValveSoftware/source-sdk-2013/blob/3e957b70b167929f120360115d359d1ecb4c1699/LICENSE) | Public game-code SDK with Windows/Linux Steam build instructions, not a verified Android engine, and not the original 2006 SiN branch. | Source 1 SDK license restricts use/distribution; do not assume permission for a standalone SiN Android engine. Desktop reference only subject to applicable terms. **Not Q0.** |
| Publicly described leaked Source engine forks | [Repository's own description](https://github.com/nillerusr/source-engine) identifies 2017 code leaked in 2020; Android/ARM support is claimed | Claimed build availability is not authorization, compatibility or a tested SiN module. No source was downloaded, used or built. | Exclude unless independently established lawful provenance and permission; no use in this project. |
| Existing project WebXR encounter | [Prototype](../../docs/quest3-prototype/README.md) | Browser-based synthetic encounter; not Android-native game code or Source engine. | Separate tech demo, not Q0/Q1/Q2 evidence. |

The exact SourceVR and Valve revisions, root inventories and README/license
content were inspected through the GitHub connector on 2026-12-01. No
authorized engine source access, external build, APK installation, headset
execution or new retail binary analysis was performed. No proprietary engine
or game bytes were imported.

## Required proof before native adapter work

1. Obtain a maintainer-supported, legally usable engine source revision or
   documented native custom-module SDK, with explicit Android ARM64 build
   permissions and distribution terms.
2. Pin toolchain/NDK, engine revision, module lifecycle and factory signatures,
   threading/ownership, native pointer width and platform layout, supported
   BSP/VPK/material/asset versions, and VR/runtime constraints.
3. Build the authorized engine and one tiny independently authored ARM64
   callback against its actual headers; prove invocation with versioned
   device logs (not merely dlopen in an unrelated test process).
4. Mount an owner-held SiN map in a disposable local environment and separate
   geometry/content loading from entity/gameplay, with a dependency report.
5. Only then port the scoped Magnum path through verified engine services.
   Existing PE32 object layout and vtable indices are not ARM64 ABI.

If the SourceVR maintainer can provide an authorized integration path, revise
this decision on new evidence. Otherwise assess further lawful Android engine candidates; do not assume that a publicly available fork is authorized or compatible. Windows recovery remains an intermediate verification and portable-code workstream, not a substitute for Android/Quest delivery. See [master plan](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874).
