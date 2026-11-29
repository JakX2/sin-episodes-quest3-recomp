# Phase1829: two original source server cache Init gates, file-absent success path

Original Source 2006 PE32 875-byte ServerGameDLL003 Init contains two late required BOOL callbacks after AutoGameSystem:

- Call site 0x221E7930 -> wrapper 0x221AD8A0 (10 bytes) -> reader 0x221AD3E0 (576 bytes), source static owner 0x22503EE0, file scene.cache, version 3.
- Call site 0x221E7939 -> wrapper 0x22149B60 (10 bytes) -> reader 0x221498C0 (576 bytes), source static owner 0x224F0388, file modelsounds.cache, version 2.

Both readers check initialized byte owner+0x3D, set it to one, check the source filename, invoke the optional callback at +0x40 when present, then use original VFileSystem012 virtual byte offset +0x08 with file mode rb and path ID MOD. If Open returns NULL, each reader sets needsRebuild at owner+0x3C and returns AL=1. A nonempty cache instead enters a format parser that this phase does not implement.

The complete 576-byte methods, both entire 10-byte wrappers, exact source strings and versions, original missing-file AL=1 branch and invalid-name AL=0 branch were directly authenticated against the SHA-pinned unchanged original server.dll. The private audit script also verifies the original whole GameDLLInit method.

## Source behavior and implementation

The new host-neutral C++17 model keeps the source object addresses inert and uses an injected host callback that reports whether the original filesystem Open would return a handle. It never opens or changes an owner's actual cache files. The model captures the source order, flag writes, optional callback field, cache-absent AL=1 success, already-initialized early return, and fail-closed behavior for cache-present parser paths.

The existing native x86 Phase1824 cross-phase Init composition now has a strictly synthetic opt-in for these two missing-cache success branches after the actual reconstructed Phase660 AutoGameSystem model. Both BOOL returns can be modeled as true when the injected test filesystem says both files are absent. It then stops at original Init 0x221E7942, which starts the remaining VDebugOverlay/factory/allocator/stats tail. This is not a successful independent GameDLL Init or playable Windows game.

## Verification

- Portable standalone tests run 513 dual cache-absent source passes, preinitialized/no-open behavior, invalid filename AL false, optional callback value, cache-present parser refusal, and filesystem-provider failures.
- Native Win32 x86 tests also link the existing Phase658 factory prefix, CPU and math table, Phase1821 ConVar, Phase1820 event, Phase1825/1826 registration and Phase660 AutoGameSystem models into one source-ordered startup fixture.
- GitHub CI runs GCC, Clang address/undefined sanitizers, standalone CMake CTest, and Microsoft MSVC x86 cross-phase CTest without original proprietary DLL bytes.
- The owner-only original source auditor is research/tools/audit_sin_original_server_dual_cache_gates_phase1829.py. Run with --self-test for synthetic-only authentication checks or --server followed by a private original server.dll path for exact source SHA and instruction audit.

## Windows boot implications and limits

This removes one significant original source boot ambiguity: an absent scene.cache or modelsounds.cache is a legitimate original success condition, not automatically a failure. It does NOT mean deleting files is a recommended boot strategy, or that the original retail installation actually lacks either file. The native original file parser is still unknown.

The Phase1828 actual Win32 client.dll/server.dll hybrid proxies are a separate deliverable that may load original owner-held DLLs and observe actual original engine Init on a disposable Windows game copy. They still depend on original game code. The reconstructed source model in this phase is NOT compiled as the standalone game-server DLL and no original-free Windows map/player spawn, Android or Quest 3 boot has been established.
