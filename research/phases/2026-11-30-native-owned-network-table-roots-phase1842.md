# Phase1842: independently constructed PE32 RecvTable/SendTable root headers with authentic names and declared counts

## Owner verified baseline

The owner verified successful, smooth original Windows SiN Episodes gameplay in Phase1841 game PID 9500, with normal manual exit, no observed crashes, both original Init TRUE, and all four independent native method calls. The original source SHA-pinned VClient011/ServerGameDLL003 class-list getters ran successfully; the proxy independently copied 191 client and 164 server classes and built 191 native 24B ClientClass +164 native 20B ServerClass metadata descriptors in its OWN memory. Original client/server class-list pointers and source networking tables remain original-backed.

Phase1842 begins the next missing dependency: native **NETWORK TABLE ROOT HEADER ABI**, not the complete replication schema.

## Source-authenticated original class-table root inventory

Existing owner-private original binary source research (Phases 1791, 1783) independently authenticated:

- 191 original class-associated client RecvTable roots in EXACT 191 ClientClass linked-list order, with actual original table-name strings and declared top-level RecvProp counts. They total **939** declared top-level client receive properties. Another 20 client auxiliary static RecvTables exist, totaling 211 native static tables and 1,110 static RecvProp descriptor slots. Generated nested tables and specialized animation overlay exist; they are NOT included in this stage.
- 164 original source ServerClass-associated SendTable roots, sorted by original 164 ServerClass ID order, with actual original table-name strings and declared top-level SendProp counts. They total **858** declared top-level server send properties. Another 20 auxiliary original SendTables exist, yielding 184 tables and 1028 declared direct property slots. This phase does NOT reconstruct those auxiliary tables.
- Genuine original PE32 RecvTable is 20 bytes: props pointer+0, declared propCount+4, decoder/runtime aux+8, name pointer+12, flags/visited status+16.
- Genuine original PE32 SendTable is 20 bytes: props pointer+0, declared propCount+4, name pointer+8, precalc pointer+12, flags+16.
- EXACT 164 server class names join client class registrations; their SendTable and corresponding RecvTable names match under the original engine's case-insensitive comparison: 163 byte-for-byte identical, one source spelling difference CWorld = server DT_WORLD vs client DT_World.
- Seven independently source-proven cases have ONE additional client top-level RecvProp compared with their matching server SendTable: CEnvWind, CFuncOccluder, CPhysBox, CPlasma, CShadowControl, CTEImpact, CWaterLODControl. They are genuine local receive-only properties, not broken replication and must not be forced into fake identical counts. 157 of the 164 pairs have equal declared count. There are 27 client-only class roots without a server-side class registration.

Source evidence is already committed in include/sin_compat/original_client_static_table_names_phase1791.hpp and research/manifests/original_server_sendtable_names_phase1783.csv, plus Phase1783 pair analysis documentation; source-authenticated whole-original binary hashes remain unchanged.

## Independent production native source

A new original-free immutable metadata catalog pc/windows_x86_proxy/src/source_network_table_roots_phase1842.hpp contains exactly the 191 client class table root name/count pairs and 164 server class table root name/count pairs. It contains NO original code/bytes/VA values.

New portable C++17 pc/windows_x86_proxy/src/owned_network_table_roots_phase1842.hpp declares exact native 20-byte RecvTable32 and SendTable32 and builds static, independently owned arrays of 191 client and 164 server root headers. Each has a real 32-bit pointer WORD to its OWN copied network-name storage and the source-authenticated declared top-level property count. The other fields, including actual RecvProp/SendProp arrays, decoded runtime data, precalc contexts and callbacks, are explicitly NULL/ZERO. These native table roots are **NOT ENGINE-USABLE**, never installed into the Phase1841 owned class descriptors, and never returned to the Source engine. The original game continues receiving all original networking pointers unchanged.

Build functions require Phase1839 class-list count+ordered-name fingerprint and Phase1841 independently verified original source snapshots. All own pointer words resolve to in-image storage using 32-bit address-overflow-checked relocations. Validate rejects forged original pointer values, mutated counts/names, altered flags and missing data.

Phase1842 independent PairCatalogs verifies the original source-only 164 pairs, 27 client-only entries, 163 exact/1 case-only table names and seven legitimate extra client props. This pairing is static catalog proof, not a live bitstream decode or cross-DLL dynamic-table bridge.

The real native x86 proxy bridge src/init_witness_phase1828.c now has optional SIN_PC_OWN_NETWORK_ROOTS=1, only allowed on original SHA-pinned class getter and pre-enabled Phase1839 capture plus Phase1841 owned descriptors. It builds its role's private root headers once, validates and logs only root count, source-declared property counts and explicitly unresolved property counts. It does NOT touch the original DLL fields or memory beyond existing authenticated read-only snapshot.

Owner PowerShell -BuildOwnedNetworkTableRoots requires -BuildOwnedClassDescriptors (and transitively -CaptureClassRegistry, -InitWitness, and both SHA-verified client/server getters). The owner receives same-real-PID summaries only:
- ORIGINAL_CLIENT_OWN_NETWORK_ROOTS_BUILT: pid=... roots=191 source_declared_props=939 unresolved_props=939; ... NOT engine-published
- ORIGINAL_SERVER_OWN_NETWORK_ROOTS_BUILT: pid=... roots=164 source_declared_props=858 unresolved_props=858; ... NOT engine-published

## CI and native original-free synthetic tests

- Separate original-free Linux GCC and native Windows MSVC Win32 /W4 /WX test checks exact 20B field ABI, 191/164 source network names, 939/858 declared properties, in-owned-buffer name pointer relocation, source 164 table pairs with seven actual one-extra-client-prop cases and CWorld spelling, and rejects forged pointers, changed names/counts, invalid 32-bit relocation or missing catalog identity.
- Existing native Win32 x86 fake Source engine class-list getter test now exercises native output of both own descriptor and own table-root construction on complete synthetic 191/164 lists while confirming the original class pointers and fake original nodes remain unchanged. Production only uses the retail SHA gate.
- New source-only Python research/tools/audit_sin_owned_network_roots_phase1842.py checks that BOTH independent C++ metadata arrays exactly reproduce original public source catalogs, all seven source-asymmetric classes are preserved, and all production opt-in safety, network non-publication and test requirements are present.
- Dedicated and broader Windows/Linux CI must pass before any game upgrade. No commercial original DLLs, raw game memory/pointers, original implementation or pseudocode are included in GitHub/CI.

## Owner real Windows verification PENDING

Only after a CI-green Windows PE32 owner test kit is available, upgrade the staged proxy DLLs in D:\SiN-DisposableTest\SE1\bin using the existing reversible script while preserving both unchanged original siblings. With the new owner package installed, run the established direct launch command with all four independent class-related functions, -CaptureClassRegistry, -BuildOwnedClassDescriptors, and **-BuildOwnedNetworkTableRoots**. The Phase1840 external ID observer is optional.

If the owner confirms the two new same-PID source-root built markers, we will have verified actual independent ABI-shaped 191/164 class and **network root** metadata construction in real engine gameplay, while the original networking remains untouched. It does not mean replication works independently.

## Remaining work

Implement the missing real 939/858 top-level property descriptor records and extra auxiliary/generic nested tables in valid own memory, reconcile the full SendProp/RecvProp graph, source member offsets and callback ABIs, native table precalc and engine registration lifecycle, then independently own entity factories and complete gameplay code. Only after independent Windows modules work should Android/Quest 3 runtime porting advance. The owner has repeatedly verified normal gameplay and deliberate exits. Do NOT report an observed in-game crash based solely on the unexplained post-exit code.
