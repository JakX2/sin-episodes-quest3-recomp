# Phase1839: native owned READ-ONLY class registry metadata snapshots in the original Windows engine

## Why this follows the owner Windows gameplay milestone

On 2026-11-30, the owner confirmed normal smooth SiN Episodes Windows gameplay with Phase1838 source-built Win32 hybrid proxies; no observed gameplay crashes and the owner deliberately exited from the game menu. Original game PID 18048 executed FOUR independently compiled interface methods: client GetSpriteSize, client GetAllClasses, server GetAllServerClasses and server GetTickInterval, with both original client/server Init TRUE. The two class getters still returned source-DLL-owned lists. Phase1839 moves only the class registry *metadata* into proxy-owned memory, preserving the original engine ABI.

## Authentic source-proven client/server layouts

Owner-original client.dll unchanged SHA256: 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.

Original native Win32 ClientClass record occupies 24 bytes:
creator+0x00, eventCreator+0x04, networkName+0x08, RecvTable+0x0C, next+0x10, signed classId+0x14.
The 191 source-authenticated direct client-class registrations (66 simple and 125 inline constructors) insert at the linked-list HEAD. Thus the original current list order is the reverse of the original CRT registration order, captured in existing public source catalog research/manifests/original_client_class_catalog_phase1696.tsv.

Owner-original server.dll unchanged SHA256: 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.

Original native Win32 ServerClass occupies 20 bytes:
networkName+0x00, SendTable+0x04, next+0x08, signed classId+0x0C, initialized word+0x10.
All 164 source-proven directly registered server network classes are sorted case-insensitively by their original registration constructor. Original engine assigns class IDs in resulting list order. Source catalog research/manifests/original_server_source_class_ids_phase1782.csv contains names and 0..163 reference IDs, assuming no additional later registrations.

These two linked lists are NOT interchangeable. Copying names and IDs does not reconstruct their creator callbacks, RecvTables, SendTables or native networking semantics.

## Production implementation, isolated and off by default

New portable C++17 source pc/windows_x86_proxy/src/class_registry_snapshot_phase1839.hpp scans the actual 2006 PE32 24/20-byte class-list geometries using injected 32-bit read callbacks. Each class contributes ONLY a bounded copied ASCII class name (48 bytes maximum, including NUL) and signed classId. The resulting proxy-owned snapshot retains no original game pointers, executable addresses, class objects, entity creators, SendTables or RecvTables.

Limits are 1024 client classes or 512 server classes. It detects unreadable/unaligned/overflowing addresses, name length, invalid bytes, cycles, duplicate nodes and duplicate names and publishes no partially valid snapshot. These are host-side safety rules, not a claim that the original Source engine enforced them.

The reference source-ordered metadata fingerprints are 64-bit FNV-1a over the ASCII name plus a newline for each row, from the EXISTING PUBLIC source catalogs, not raw owner commercial binaries:

- Client 191-class ordered-name fingerprint: 0x7dbc1bbbc23b6321.
- Server 164-class source sorted-name fingerprint: 0x3149c2365e39f4fe.

These fingerprints are diagnostic metadata parity checks, NOT SHA256 authentication or engine-networking hashes. Full original DLL SHA256 and original singleton/vtable checks continue separately in the established native proxy bridge.

The actual compiled PE32 client.dll/server.dll source in pc/windows_x86_proxy/src/init_witness_phase1828.c now includes this scanner, with each proxy module containing its OWN single process-lifetime metadata snapshot. Every read from original memory uses VirtualQuery + guarded memcpy. The existing compiled GetAllClasses/GetAllServerClasses methods STILL load the original live global pointer and STILL return that exact original pointer to Source: neither class list is overwritten, published from our metadata, or otherwise substituted.

Only the explicit owner flag SIN_PC_CLASS_REGISTRY_SNAPSHOT=1 enables this read-only census. The source-authenticated sin_phase1839_enable_registry_snapshot gate requires a whole-original SHA-pinned vtable installation with the independent client slot5/server slot10 getters already enabled. The owner PowerShell -CaptureClassRegistry switch requires -InitWitness, -RecompileClientGetAllClasses and -RecompileServerGetAllClasses before installing or launching anything.

One-time per-real-PID log events carry only copied class counts, reference-name fingerprint match bits, server ID sequential status, or a bounded rejection code. No network names, source addresses, source byte dumps or private class objects are emitted. Failure/mismatch does not change gameplay.

## Original-free tests

Portable host-only native C++ test source pc/windows_x86_proxy/tests/test_class_registry_snapshot_phase1839.cpp builds source-shaped lists using synthetic 32-bit address handles and EXACT PUBLIC metadata test names from pc/windows_x86_proxy/tests/class_registry_manifest_phase1839.hpp. It validates ordered 191 client and 164 server classes and both source fingerprints, ID changes, reordered class names and negative cases: bad pointers, unaligned/overflowing addresses, cycle, duplicates, name failure, malformed UTF-8/control bytes, missing terminators, and both 1024/512 capacity limits. Source-only research/tools/audit_sin_native_class_registry_snapshot_phase1839.py verifies the test fixtures match the two public manifests and that no production source gating/wiring regresses.

The existing native Win32 x86 fake original-interface test additionally installs synthetic class getter callbacks under its TEST-ONLY SHA bypass, enables native registry capture in test mode, and verifies that the original fake ClientClass/ServerClass pointer returned to the caller remains byte-for-byte unchanged. It asserts the count/manifest diagnostic log is correct, the class memory is untouched, duplicate snapshots do not occur, the original vptr is restored, and production snapshot enable rejects unauthenticated synthetic install.

Dedicated Windows CI runs the real compiled proxy DLLs and owner PowerShell mock staging test without any commercial game files. Linux CI runs the separate portable registry scanner and source manifest auditor.

## Owner Windows real engine test (not yet run)

Keep the owner's game in fixed D:\SiN-DisposableTest, where Phase1838 hybrid DLLs are already staged and owner-verified.

After a CI-validated Phase1839 package is prepared, quit the game, extract the package to the existing C:\Users\Dav\Desktop\sin-episodes-quest3-recomp-main folder, and upgrade ONLY the staged Win32 proxy binaries:

    .\Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade -GameBin "D:\SiN-DisposableTest\SE1\bin" -ProxyBin ".\proxy" -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed

Then call the already-staged engine launcher with all four native methods AND the new optional copied-metadata observer:

    .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -RecompileServerTickInterval -CaptureClassRegistry -ObserveEngineModules -DisposableTestCopyConfirmed

Expected reporting strings, if the real engine calls both linked-list getters while authenticated capture is armed:

    ORIGINAL_CLIENT_REGISTRY_OWNED_SNAPSHOT: pid=... class_count=... source_manifest_match=True/False
    ORIGINAL_SERVER_REGISTRY_OWNED_SNAPSHOT: pid=... class_count=... source_manifest_match=True/False
    ORIGINAL_SERVER_REGISTRY_IDS_SEQUENTIAL: pid=... class_ids_sequential=True/False

The actual count/fingerprint may differ if extra classes are registered dynamically or if a getter is invoked at a different initialization point. A difference is research evidence, NOT necessarily a game regression. A snapshot rejection must not change the original engine call behavior. The original source server/client DLLs remain the authoritative owners of networking state. No independent engine class-list publication, class creator reimplementation, successful original-free Init, Android or Quest3 boot is implied.

## Owner real Windows verification: SUCCESS, 2026-11-30

The owner ran the CI-built Phase1839 Windows source proxy package on their existing fixed disposable original-game install at D:\SiN-DisposableTest, with both original-SHA-gated linked-list getters and the independent metadata observer explicitly enabled. Reversible upgrade retained both original DLL siblings and previous proxy backups. Owner confirmed normal smooth gameplay with NO observed gameplay crashes and explicitly exited through the game menu.

**Actual engine PID 17216:**

- ORIGINAL_CLIENT_REGISTRY_OWNED_SNAPSHOT: class_count=191, source_manifest_match=True.
- ORIGINAL_SERVER_REGISTRY_OWNED_SNAPSHOT: class_count=164, source_manifest_match=True.
- ORIGINAL_SERVER_REGISTRY_IDS_SEQUENTIAL: class_ids_sequential=False.
- Both original client and server Init returned TRUE.
- The four previously independently compiled game-interface methods were all invoked in the same PID: client GetSpriteSize (48), client GetAllClasses (original pointer nonnull), server GetAllServerClasses (original pointer nonnull), server GetTickInterval (default override=False).

This is real-engine verification of two independently proxy-owned READ-ONLY class-name/ID snapshots and source-authenticated complete 191/164 name orders. It does NOT mean original class descriptors, networking tables, class creators or registration lifetimes were replaced.

**Server IDs timing interpretation:** Phase1839 copies the server list on the FIRST live nonnull GetAllServerClasses call. Source-audited original engine CGameServer::AssignClassIds at VA 0x201534E0 first obtains the class-list head through that same vtable getter, then assigns 0..N-1 to the nodes at ServerClass+0x0C. Therefore the source-proven order of operations explains why the first call can show nonsequential PRE-assignment IDs. The reported false bit is NOT evidence of a bad source manifest or broken gameplay. No post-assignment read was performed by this phase; a separate later read must establish final runtime IDs.

The script again reported signed exit code -1073741819 only after user-initiated quit. The owner reports no gameplay crashes; shutdown status remains unexplained. Early module enumeration was inconclusive but does not negate same-PID native callback execution.

## Next ownership milestone

After the real original engine's class registry census is compared against the immutable source catalogs, future opt-in research can reproduce independent 24/20-byte class descriptors with owned RecvTable/SendTable graphs, network class IDs and creator callback ABI, then separately validate engine publication. Phase1839 deliberately does NOT publish those copied records to the engine: that would risk the proven playable Phase1838 installation.

Original DLL bytes and raw original pseudocode remain private. Owner repeatedly reports smooth gameplay and deliberately exits via menu; the unexplained Windows exit value is not proof of an observed gameplay crash.
