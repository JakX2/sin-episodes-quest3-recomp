# Phase1830: original server Init final tail and both real success exits

Windows-first SiN Episodes (2006) client.dll/server.dll reconstruction. The original source server GameDLL Init method VA 0x221E7640 is 875 bytes long, and ends with exactly three mandatory earlier success gates: AutoGameSystem, scene cache and model-sounds cache. Phase1829 reconstructed the file-absent success branches for both caches. This phase recovers the original post-cache tail, including its two success-return sites.

## Exact source control flow

After the third required BOOL gate passes, the unchanged original 875-byte server Init executes:

1. Query the ORIGINAL first engine factory for optional VDebugOverlay003 at call instruction VA 0x221E7949; store its pointer (which MAY BE NULL) to original global 0x225721CC.
2. Allocate exactly 0x510 bytes using original allocator VA 0x2226E790 at call site 0x221E7955.
3. If the allocator returned a nonzero allocation, pass it in ECX to original constructor 0x220CB5D0 at call site 0x221E7963 and store returned EAX into source global 0x2254B888.
4. If the allocator returned NULL, store zero to source global 0x2254B888 and SKIP the constructor.
5. In BOTH cases, call previously required ServerUploadGameStats001 interface saved in original global 0x22572194 through native x86 vtable byte offset +0x04. Source instruction VA 0x221E7975 for allocation success, 0x221E7994 for allocation null.
6. The original method returns native AL=1 at original return sites 0x221E7978 and 0x221E7997 respectively, with original RET 0x10 four-DWORD argument cleanup. Original common failure exit is 0x221E79A1.

**Important:** The original allocation NULL branch is NOT failure. The original debug overlay interface is optional. Returning false on either would deviate from the original source.

## Source proof

Read-only owner-original auditor research/tools/audit_sin_original_server_init_final_tail_phase1830.py pins entire original 2006 PE32 server.dll SHA256, complete 875-byte ServerGameDLL003 Init SHA256, every instruction window for both branch-specific returns, the actual original 0x510 byte allocation constant, exact 0x2226E790 and 0x220CB5D0 original CALL rel32 targets, and literal VDebugOverlay003 source string at 0x224428B8.

The original proprietary game DLL bytes remain private, never uploaded to GitHub or hosted CI.

## Reconstructed host ABI and startup composition

New source-reconstructed portable C++17 header include/sin_compat/original_server_init_final_tail_phase1830.hpp uses injected callbacks for original engine factory query, writes to source-labeled global fields, native allocation, native constructor and original required stats vtable slot1. Original source VAs are inert 32-bit tokens and are never dereferenced or executed.

Standalone regression runs 512 exact source success scenarios: optional debug pointer null/non-null crossed with allocation null/non-null, preserving the original sequence and both return sites. Additional fail-stop tests explicitly cover invalid factory/stats input, host query/store/allocator/constructor/stats failures, and prevent any false original game-boot claim.

The Phase1824 native x86 joined startup harness was further extended: after source-ordered original interface queries, CPU/math tables, context state, first event, ConVar registration and required sv_cheats, explicit test-only registration bypass, second event, actual Phase660 AutoGameSystem, and Phase1829 two missing-cache true branches, the injected source tail now models optional overlay/allocator/constructor/stats and can reach the source original final TRUE return. The test verifies both allocation branches. This is a reconstruction of selected SOURCE CONTROL FLOW under synthetic providers, not the original engine running the reconstructed client/server code.

Critically, the combined harness preserves originalInitReturnedSuccess=false and originalModuleRunnable=false unconditionally. Only syntheticSourceSelectivelyReachedOriginalTrueExit can be true under a special host-only opt-in. The original registration object's static construction, Source ABI external services, original x87 byte equivalence and the full independent client Init have not been proven.

## Native Windows hybrid boot connection

Phase1828 separately changes ACTUAL compiled Win32 client.dll/server.dll proxy binaries to log original engine-driven native Init returns with source-verified SHA and 48/31 vtable slot locations. That original-backed proxy is the first owner-testable real Windows game DLL boot boundary, but is not a standalone original-free game recompilation.

This Phase1830 is progress toward a reconstructed independent server.dll, since the ORIGINAL 875-byte Init source entry-to-final-return sequence now has selected source models for every major stage, and the final allocation NULL and optional debug outcomes no longer require false guesses. The outstanding work is to replace synthetic callback providers with native original Source 2006 ABI adapters and fill in the parts of static object construction and cache parsing not proven by the source models.

## Verification commands

Public original-free source audit: python3 research/tools/audit_sin_original_server_init_final_tail_phase1830.py --self-test
Private unchanged owner original evidence: python3 research/tools/audit_sin_original_server_init_final_tail_phase1830.py --server PRIVATE_ORIGINAL_SERVER_DLL
Portable CMake: cmake -S research/tests/phase1830 -B build-phase1830 -G Ninja ; cmake --build build-phase1830 ; ctest --test-dir build-phase1830 --output-on-failure
Native Win32: cmake -S research/tests/phase1830 -B build-phase1830 -G "Visual Studio 17 2022" -A Win32 ; cmake --build build-phase1830 --config Release ; ctest --test-dir build-phase1830 -C Release --output-on-failure

No original executable, retail Windows map/player spawn, Android or Quest 3 boot is established by these original-free tests.
