# Q0 | Android / Quest Source engine feasibility

Checked 2026-11-30. This is the first evidence-backed investigation for [master execution issue #1874](https://github.com/JakX2/sin-episodes-quest3-recomp/issues/1874).

**Gate Q0: NOT PASSED.** No candidate has yet been shown to provide *both* a suitable, authorized, modifiable Android/Quest Source engine and a reproducible engine-to-**custom SiN game-code** invocation. We have not built an Android engine, loaded an original SiN map, or invoked game code from a Quest process. Do not equate public source availability, a game SDK, or an APK with a completed port.

## Pinned public evidence (2026-11-30 snapshot)

| Candidate | Checked revision and direct evidence | What it establishes | What it does *not* establish |
|---|---|---|---|
| [SourceVR](https://github.com/tinsarfal/SourceVR), Quest/PICO | [main f34b0c878cc5](https://github.com/tinsarfal/SourceVR/tree/f34b0c878cc55c402e9ffea5c498dd65ebbe11b2); root contained only README and .gitignore. README explicitly states that mods with their own client/server DLL game code are unsupported. | Existing native Quest APK supports several Source titles and content-only mods. | Public buildable engine source, modifiable custom-game-code loader, custom SiN module ABI, permission to alter engine. |
| [Official Source SDK 2013](https://github.com/ValveSoftware/source-sdk-2013), Valve | [master 3e957b70b167](https://github.com/ValveSoftware/source-sdk-2013/tree/3e957b70b167929f120360115d359d1ecb4c1699); README, LICENSE and src/game inspected. | Source game code and documented Windows/Linux compilation path, subject to Source 1 SDK license. | Complete engine, official Android build path, SiN Episodes 2006 binary ABI compatibility, Quest VR. |
| [nillerusr/source-engine](https://github.com/nillerusr/source-engine) | [master 9f9a2053b7a4](https://github.com/nillerusr/source-engine/tree/9f9a2053b7a449ec8389c3eeaad693aa113396ec); README; game/{server,client}/wscript; workflow build.yml. | Public engine source tree with Android support claimed; waf game/client and game/server **shared-library** targets, including Android-specific install-path logic. Published workflow includes Android **armv7a** build job. | The README says the code derives from a 2018 TF2 leak, so lawful redistribution/use rights for a public project are **not established by including a Source SDK license file**. Neither an ARM64 Quest build nor SiN compatibility was demonstrated. Do not vendor or compile leaked engine code into this public repo without verified authorization. |
| [kanapitsas/source-recomp](https://github.com/kanapitsas/source-recomp) | [main 44192e1438ea](https://github.com/kanapitsas/source-recomp/tree/44192e1438ea48bc29dc19afd1d4c01509cd561b); README and GPLv3 license inspected. | Research route: generated native ARM64 code from **owner-supplied Linux ELF x86** Source game modules; Mac/iPhone targets. | It does not claim support for Android/Quest, SiN's 2006 Windows PE32 DLLs, or a ready-to-use 2006 Source/VR engine. |
| Xash3D/FWGS | [xash3d-fwgs](https://github.com/FWGS/xash3d-fwgs) | Cross-platform **GoldSrc**-compatible engine. | Different engine family, not a drop-in Source 1 runtime; not selected for Q0. |

**Critical distinction:** the nillerusr fork shows that Android Source engine and custom module builds are technically plausible. Its admitted source provenance prevents declaring it an authorized foundation. SourceVR's release proves standalone Quest execution of supported games, not the necessary buildable custom game-module integration point. Neither closes Q0.

## What we implemented now (original-free contract probe)

Files:
- [include/sin_compat/engine_probe.h](../../include/sin_compat/engine_probe.h)
- [src/engine_probe.cpp](../../src/engine_probe.cpp)
- [tests/test_engine_probe_loader.cpp](../../tests/test_engine_probe_loader.cpp)
- [CMakeLists.txt](../../CMakeLists.txt)

The independently authored C ABI exports one function, `sin_engine_probe_handshake_v1`, with a versioned sized host structure, callback, challenge and result. This **is our own proposed diagnostic interface**, not an extracted Source engine/game DLL ABI.

A test host dynamically loads the module using Windows `LoadLibrary` or POSIX `dlopen`, resolves the symbol, passes two different challenges, and verifies the module calls back exactly once per successful invocation. It verifies refusals for incompatible version, truncated structs and missing pointers/callbacks. No game DLL, copyrighted game data, SDK headers or Android APIs are used.

Local original-free isolated build (Linux Clang/GCC compatible CMake) on 2026-11-30: the module linked and `ctest` reported **1/1 passed**; dynamic symbol enumeration showed only the intentional exported handshake symbol. This is a **hosted synthetic module-loading test**, not an engine load, real SiN gameplay witness, ARM64 build, or Quest result. The pull request's own CI must also pass.

### Reproduce

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R sin_engine_probe_dynamic_load
```

Expected: an executable test host loads `sin_engine_probe` from its built path and reports a pass. A later legal engine adapter should load/call the same handshake from actual engine code, logging a revision identifier and challenge. **Do not mark Q0/Q2 complete** based on these synthetic calls.

## ARM64 compile-only evidence (2026-11-30)

The same independently authored probe now has an isolated [Android CMake target](probe/CMakeLists.txt) and a [dedicated GitHub Actions workflow](../../.github/workflows/sin-quest-arm64-probe.yml), requiring **no** SiN game binaries, engine source, game assets or SDK game-code headers. [Android ARM64 CI run #46503675300](https://github.com/JakX2/sin-episodes-quest3-recomp/actions/runs/46503675300) succeeded using the GitHub-hosted Android NDK **27.3.13750724**, `arm64-v8a` and Android API 26; compiler output and checks established:

```text
libsin_engine_probe.so: ELF 64-bit LSB shared object, ARM aarch64
Machine: AArch64
T sin_engine_probe_handshake_v1
PASS: compiled Android arm64-v8a shared module. No Android engine or Quest game-code callback was executed.
```

For a local Android NDK installation (the NDK directory may differ):

```bash
cmake -S research/quest/probe -B build-quest-arm64 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26
cmake --build build-quest-arm64 --parallel
```

This closes a **toolchain/compiler** subtask, not any Source/Quest engine loading or gameplay gate. Q0 is still **NOT PASSED**. The resulting library is a host-agnostic test export, not a usable SiN `client.so` or `server.so`.

**Adjacent VR reference (not an Android engine):** [RototRobot/SiN-Episodes-VR-Port](https://github.com/RototRobot/Sin-Episodes-VR-Port) documents a Windows SteamVR/OpenVR SiN Episodes mod with an injected DLL and DXVK, published under an Apache-2.0 repository license. Its PCVR input/muzzle/HUD findings may inform later SiN VR controls, but it does not supply a Quest-native Source engine or independent retail game-DLL replacement. Keep PCVR and Android compatibility evidence separate.

## Next bounded experiments

1. **Authorized engine path:** identify whether the SourceVR maintainers publish or provide access to an engine codebase and a way to modify/link custom game code. Record source URL, exact revision, license and custom-module interfaces. If unavailable, keep Q0 blocked rather than inventing a loader.
2. **Alternative rights-verified base:** evaluate licensed SDK + separately permitted engine integration. Do not lift copied headers/source from forks of a leaked engine merely because they are on GitHub. Seek permission/legal review for ambiguous provenance before public redistribution.
3. **Target engine invocation:** Android ARM64 compilation-only is now CI-verified. To pass **Q0**, a lawful **actual Android Source engine process** must load the module, invoke the callback and return its challenge, with build/target logs.
4. **Map smoke, only after an engine is selected:** use the owner's legally acquired original SiN map/assets, enumerate BSP/material/model/script compatibility, and record game-specific entity initialization failures separately. A rendered map is **not** functioning SiN gameplay.
5. **Fallback:** if engine source remains inaccessible, continue Windows native Magnum function **and owned-state** reconstruction, preserving the existing SHA-gated/rollback original-game harness. Never halt useful Windows work on Quest access.

## Explicit non-achievements

This work did not load SiN assets, replace any retail `client.dll`/`server.dll` implementation, run source engine callback functions, produce an APK, or prove VR rendering. Neither Q0 nor Q1/Q2/Q3 in the master issue are met. Preserve separate metrics for (a) original behavior recovery and (b) **actually executing owned behavior** and retail DLL dependencies removed.
