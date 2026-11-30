# Phase1840: observe original server class ID assignment AFTER initialization, without game DLL modification

## Proven baseline and the unresolved ID state

On 2026-11-30 the owner reported smooth original SiN Episodes Windows gameplay and explicitly exited through the game menu, with no observed in-game crashes. The owner real engine Phase1839 PID 17216 executed FOUR independently compiled client/server methods and recorded exact source-matching independently copied native class metadata snapshots: 191 client names and 164 server names. Both original Init calls returned TRUE. The original game retains ownership of class pointers and network tables.

The same initial snapshot reported class_ids_sequential=False. That is not evidence of malfunction. The original engine CGameServer::AssignClassIds (engine.dll original VA 0x201534E0, 111 bytes SHA256 51c6e11312b74b03284d87adda44f564aa4ef7c48171147ed29a5ae432b9466b) first calls server GetAllServerClasses to get the class head, THEN assigns the index 0..N-1 into each ServerClass+0x0C. The Phase1839 snapshot fires on the first getter, and may see the state before IDs are assigned. Phase1840 checks the LATER runtime IDs without changing any game DLL.

## External read-only monitor architecture

The new separately compiled Windows x86 executable pc/windows_x86_proxy/src/owner_server_class_id_observer_phase1840.cpp is a separate process, not a loaded game DLL. It does NOT use injection, virtual hooks, original virtual calls, suspended threads, code patching or process writes.

- Opens only the owner game PID with PROCESS_VM_READ | PROCESS_QUERY_INFORMATION.
- Locates the already loaded sin_original_server.dll with Toolhelp32 and requires its FULL loaded module path to exactly match the locally staged original path.
- The owner launcher first runs its existing original SHA-pinned staging Check, which hashes the unmodified original DLL siblings.
- Uses ReadProcessMemory only on relocated source server global (module base + RVA 0x589050), then the actual original ServerClass 20-byte linked-list name(+0), next(+8) and signed classId(+12) fields.
- Uses Phase1839 source-authenticated bounded name/order scanner; the exact reference source name-order fingerprint is 0x3149c2365e39f4fe for 164 sorted names.
- Uses new portable source server_class_id_lifecycle_phase1840.hpp to verify EVERY classId equals its linked-list position, 0..163, and requires TWO CONSECUTIVE complete matching 164-class snapshots before claiming post-assignment success.
- Only counts, matching/mismatched IDs and status bits are printed. No source names, original pointer addresses, game memory contents or raw commercial DLL code are persisted or uploaded.

Partial or early assignment is reported as not_yet_sequential_or_unknown, not a gameplay regression. No exact post-assignment proof from the owner game has occurred yet.

## Tests

Pure synthetic host test tests/test_server_class_id_lifecycle_phase1840.cpp validates zero, -1, partial 92/164, exact final 164/164, mutated class IDs, forged hash, wrong count and missing snapshots.

Source auditor research/tools/audit_sin_owner_postassign_classids_phase1840.py validates read-only OpenProcess rights, module-path and SHA gate, two consecutive matches, owner opt-in and Win32/Linux CI dependencies. It forbids memory write, remote thread, DLL injection, suspension and any source-byte file dump APIs in the observer.

The production CMake builds this as a separate owner-only PE32 x86 helper and builds the synthetic verifier on Win32. Linux runs portable source verification. The existing independent native game proxy DLLs are unchanged from the owner-proven Phase1839.

## Owner real Windows verification, after CI (pending)

The existing game stays where it already works:

    D:\SiN-DisposableTest\SE1\bin

Unlike preceding phases, Phase1840 requires NO game DLL upgrade or reinstall. Unzip the Windows owner kit into the existing PowerShell working folder at C:\Users\Dav\Desktop\sin-episodes-quest3-recomp-main to replace launcher scripts and add the external observer inside proxy.

The owner launch is unchanged except for ONE new switch, ObservePostAssignmentServerClassIds:

    .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -RecompileServerTickInterval -CaptureClassRegistry -ObserveEngineModules -ObservePostAssignmentServerClassIds -DisposableTestCopyConfirmed

After the initial original engine module observation, the read-only helper samples the SAME game PID 20 times at 750ms interval while the owner plays. It then returns control to the launcher, which continues waiting for owner voluntary menu exit. Two consecutive 164/164 source-ordered ID matches produce:

    SERVER_CLASSID_POST_ASSIGNMENT_CONFIRMED: pid=... classes=164 sequential_ids=164 source_manifest_match=True; read-only external verification, game modules unchanged

If not observed, a bounded SERVER_CLASSID_POST_ASSIGNMENT_UNPROVEN verdict is printed with no claim of gameplay failure. No game files or memory are modified by this observer. A repeated unusual signed process exit status AFTER deliberate game-menu exit has not been diagnosed, but the owner reports no gameplay crashes.

## Owner real Windows verification: SUCCESS, 2026-11-30

The owner ran the unchanged, gameplay-proven Phase1839 proxy DLLs using the new **external read-only** Phase1840 Win32 observer in their fixed disposable Windows copy. The user explicitly reports that gameplay worked smoothly, no in-game crashes were experienced, and **they deliberately exited the game themselves**.

**Same actual game process, PID 7792:**

- `PHASE1840_SERVER_CLASSID_MONITOR: pid=7792 samples=20 interval_ms=750` followed by `SERVER_CLASSID_LIFECYCLE: pid=7792 sample=1 classes=164 source_order_match=True ids_matching_index=164 ids_mismatched=0 ids_negative=0 stage=sequential_after_assignment`.
- `SERVER_CLASSID_POST_ASSIGNMENT_CONFIRMED: pid=7792 classes=164 sequential_ids=164 source_manifest_match=True`. The external helper only emits that marker after **two consecutive** full 164-class name-order and class-ID snapshots.
- The separate, earlier in-process class-list getter still reports `ORIGINAL_SERVER_REGISTRY_IDS_SEQUENTIAL ... False`, consistent with the previously source-proven original engine order: GetAllServerClasses provides the class head *before* CGameServer::AssignClassIds writes IDs 0..163.
- `ORIGINAL_CLIENT_REGISTRY_OWNED_SNAPSHOT: pid=7792 class_count=191 source_manifest_match=True`; `ORIGINAL_SERVER_REGISTRY_OWNED_SNAPSHOT: pid=7792 class_count=164 source_manifest_match=True`.
- All four existing independently compiled game-interface methods were invoked in that same process: server GetTickInterval, server GetAllServerClasses, client GetAllClasses, client GetSpriteSize. Both original client and server Init returned TRUE.
- The monitor did **not** modify either native game DLL or original engine memory. The original source server/client classes, creators, RecvTables/SendTables and original gameplay remain original-owned.

**Conclusion:** Phase1840's exact 164-class post-assignment ID lifecycle is now verified in the original Windows game. This resolves the apparent pre-assignment/nonsequential Phase1839 diagnostic. It does **NOT** verify an independently reconstructed class registration mechanism: it documents and externally observes the original engine's assignment.

The launcher still issues `ORIGINAL_ENGINE_MODULES_UNPROVEN` from its separate early module-enumeration attempt, but verified same-PID native code and external read-only source-class sampling provide stronger affirmative evidence. The owner-initiated quit is accompanied by signed Windows process exit `-1073741819` (`0xC0000005`); the reason for that status has **not** been diagnosed and must not be described as a reported in-game crash. It may still merit separate shutdown investigation.

## Broader port status

Original decompilation/research has recovered many useful binary contracts, but independent gameplay still depends on the original engine-owned client/server structs, creators, Recv/Send tables and most executable methods. The project is still in hybrid original-backed Windows execution. Porting to native Windows, Android or Quest3 requires substantial additional independent source, entity lifetimes, networking and game-state work. Phase1840 verifies the server class-ID runtime lifecycle, not engine-publication or independent class registration.
