# Phase1841: independently allocated original-shape 32-bit game class descriptors

## Verified prior Windows gameplay and original source contracts

On 2026-11-30 the owner confirmed normal smooth SiN Episodes Windows gameplay and deliberately exited the game. Previous real runtime Phase1840 PID 7792 executed FOUR independent native game-interface callbacks and reported matching names for ALL 191 client and ALL 164 server classes. It additionally externally observed TWO consecutive correctly assigned original server ClassID snapshots 0..163 after engine CGameServer::AssignClassIds. Original DLLs still own game code and network structures.

This phase goes beyond name+ID snapshots to **independently allocated source ABI shaped linked descriptor records**, with no engine exposure or networking claims.

Authenticated original 2006 PE32 and owner Source SDK evidence:
- Original native ClientClass 24B: creator+0, event creator+4, networkName+8, RecvTable+12, next+16, signed classId+20. The original source-registered client list has 191 names in source linked-list order.
- Original native ServerClass 20B: networkName+0, SendTable+4, next+8, signed classId+12, initialized+16. The original server constructor sorts 164 class names in ascending casefold order. The original engine then assigns IDs 0..163 in that order, confirmed in owner real engine by Phase1840.
- All 164 statically registered original server network class names have corresponding original client network names under case-insensitive comparison. The client exposes 27 extra names with NO static original server registration; they must never be assigned invented real engine IDs. Name equality alone does NOT prove RecvTable/SendTable compatibility.

## Source and production implementation

New portable C++17 source pc/windows_x86_proxy/src/owned_class_descriptors_phase1841.hpp declares independently constructed ClientClass32 and ServerClass32 with explicit uint32 pointer-sized words and static_assert sizeof/offsetof for the authentic original 24B/20B ABI.

ClientImage owns a 191-record linked descriptor array, 191 separate copied 48-byte network name buffers and a separate candidateServerIds array. The classId in each client descriptor is COPIED exactly as seen in the original early snapshot (it may be pre-assignment). A separate candidate name-only join maps 164 of the 191 names to their original source server indexes and returns -1 for the 27 unmatched client names. These are candidate metadata only, NOT original engine class IDs or network protocol IDs.

ServerImage independently owns 164 source-ordered ServerClass32 descriptors, names and linked-list next words. The new descriptor model independently assigns IDs 0..163 in its OWN records, based on Phase1782 original source proof and Phase1840 owner runtime proof. Original engine IDs and class memory are not written or replaced. The source ServerClass initialized word is intentionally ZERO in this incomplete new descriptor image; it is NOT a reconstructed original live state.

All creator/event creator pointers and all RecvTable/SendTable pointers are explicitly ZERO, so these descriptor images are NOT ENGINE-USABLE. They are never published to the original Source engine or returned by GetAllClasses/GetAllServerClasses, and they contain NO original executable bytes or source pointers.

Each image is made at a fixed, static, proxy-owned 32-bit address. Linked next and networkName pointer WORDS point to addresses INSIDE that image only. A 64-bit Linux synthetic test can supply invented image-base addresses. Builders reject pointer overflow, unaligned/low addresses, unsafe names, complete source count/hash mismatch, duplicated names, and mismatched server candidate names. The image's actual OWN name storage is independently re-hashed during validation so altered owned strings cannot be hidden behind a cached source fingerprint.

Production bridge pc/windows_x86_proxy/src/init_witness_phase1828.c now includes optional copy-to-descriptor construction on successful real class-list snapshot from each original SHA-pinned vtable getter, with separately gated SIN_PC_OWN_CLASS_DESCRIPTORS=1. The existing original engine returns remain EXACT original list pointers. The original source class list, engine network tables and game code are unaffected. The owner PowerShell -BuildOwnedClassDescriptors switch requires -CaptureClassRegistry and thus the original-SHA InitWitness and BOTH real class getters.

One-time, same-PID output logs only counts, candidate join counts (164/27), unresolved table counts (191 client RecvTables/164 server SendTables), or bounded rejection code. No names, memory data, or pointers are emitted.

## Original-free tests and CI

Native Win32 MSVC synthetic original-engine test creates complete fake original 191-client and 164-server linked lists, invokes independent class-list getters through the synthetic original virtual tables, checks the 191/164/27 owned descriptor construction logs, untouched fake original nodes, original pointer return value, and source vptr restoration. These tests are TEST-ONLY, never bypass original SHA in the production proxy.

A separate portable original-free C++17 regression validates complete class descriptor geometry and image-owned names, full source-list ordering, matching and unmatched client/source-server names, original snapshot IDs vs new candidate IDs, null unresolved network/creator fields, bad input/fingerprints, integer/address overflow, altered name storage, forged callback/RecvTable/SendTable values and wrong links.

Source-only Python audit research/tools/audit_sin_owned_class_descriptors_phase1841.py checks the independently authored class catalog exactly matches the existing source-authenticated server 164-row CSV, the 164/27 client/server name join, production full original SHA opt-in, game pointer preservation, CI and synthetic negative tests. The original commercial DLLs are NEVER included in public CI.

## Owner Windows real-engine test PENDING

Keep original owner game in disposable D:\SiN-DisposableTest and preserve existing previous original SHA-pinned DLL siblings and proxy backups. After final Windows x86 CI validation, extract the new tested package into the existing working folder C:\Users\Dav\Desktop\sin-episodes-quest3-recomp-main, with ALL game processes exited, then reversible proxy-to-proxy Upgrade and enable the prior four independent native method switches, -CaptureClassRegistry and the new -BuildOwnedClassDescriptors switch. The read-only Phase1840 external observer is optional, not needed to verify descriptor construction.

Look for:
- ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_BUILT: pid=... descriptors=191 candidate_server_matches=164 client_only=27 recv_tables_unresolved=191; ... NOT engine-published
- ORIGINAL_SERVER_OWN_DESCRIPTOR_IMAGE_BUILT: pid=... descriptors=164 modeled_server_ids=0..163 send_tables_unresolved=164; ... NOT engine-published

Only owner actual game engine evidence can confirm this new phase runs without gameplay regression. No original DLLs, entity creators, network table serializers, gameplay routines or fully independent port were replaced. The source-derived 355 class names are not 355 reconstructed gameplay classes.

## Owner REAL Windows Phase1841 runtime verification: SUCCESS, 2026-11-30

The owner used the exact CI-built Phase1841 Win32 proxy package and reversible Upgrade on their existing disposable SiN Episodes copy. The upgrade replaced ONLY staged server.dll/client.dll proxies, retaining the original SHA-pinned siblings and older proxy backups. Owner played normally with no observed crashes and expressly exited the game themselves.

Authentic game process PID **9500** produced:

- ORIGINAL_CLIENT_REGISTRY_OWNED_SNAPSHOT: count=191, source_manifest_match=True.
- ORIGINAL_SERVER_REGISTRY_OWNED_SNAPSHOT: count=164, source_manifest_match=True.
- ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_BUILT: descriptors=191, candidate_server_matches=164, client_only=27, recv_tables_unresolved=191; native original-shaped 24-byte proxy-owned descriptors, NOT engine-published.
- ORIGINAL_SERVER_OWN_DESCRIPTOR_IMAGE_BUILT: descriptors=164, modeled_server_ids=0..163, send_tables_unresolved=164; native original-shaped 20-byte proxy-owned descriptors, NOT engine-published.
- Original SHA-authenticated native server GetTickInterval, server GetAllServerClasses, client GetAllClasses, client GetSpriteSize all independently compiled and called by original Source engine in same PID.
- ORIGINAL_INIT_BOTH_OBSERVED (client TRUE, server TRUE).

These are first owner-engine evidence of constructing actual independent 191/164 native descriptor images while preserving the original engine networking path and functional gameplay. **None** of the original engine class tables, SendTables, RecvTables or entity creators were replaced or reconstructed by this new phase.

The server-registry early class_ids_sequential=False is expected before engine assignment, and Phase1840 had already verified 164/164 real runtime IDs after assignment. The launcher once again reported an ambiguous early module enumeration warning and a signed post-user-quit exit -1073741819; neither justifies claiming an in-game crash, which owner explicitly reports did NOT occur. The shutdown status remains technically unexplained.

## Port significance and limits

This phase supplies separately owned exact native class STRUCTURE AND LIFETIME geometry, plus candidate source name-order IDs, but not their critical original engine dependencies. True independent client/server modules require independently recreated entity creation callbacks, SendTable and RecvTable graphs, network serialization and matching, original initialization, gameplay logic and a stable Windows execution loop. Android/Quest 3 follows independent Windows code and Source/Android engine adaptation. The owner has repeatedly confirmed smooth gameplay and deliberately quit through the menu; an unexplained nonzero post-exit process status must not be characterized as an observed gameplay crash.
