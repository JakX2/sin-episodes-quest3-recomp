# Phase1853: guarded shallow next-hop Source table/array survey

## Owner verified Phase1852 baseline

Owner ran original SiN Episodes Windows game successfully, no visible crashes, PID **4816**, **2026-11-30 19:03:15–19:05:23 local**, transcript `Phase1852-Owner-Trace-20261130-190315.txt`. Source-authenticated same-PID native witnesses verified the original client and server Init methods returned TRUE. The independently compiled client/server native getters returned **191/164** independently owned class linked-list nodes to the actual Source engine, retaining original RecvTable/SendTable pointers and **164** synchronized original static server ClassIDs. Private first-level source data was captured unchanged: **939 RecvProps / 858 SendProps** root properties; **29 client / 28 server** immediate auxiliary headers; **696 client / 681 server** immediate auxiliary child descriptors, all with independently copied name strings; **11** server external array descriptor candidates. Root/first-level properties total **3,174** private copies; these are not original executable code recovery.

Phase1852 examined only the *raw pointer words* in these private first-level child descriptors, without dereference:

| Raw source pointer field observations | Client children | Server children | Server separate array candidates |
|---|---:|---:|---:|
| Records scanned | 696 | 681 | 11 |
| Nested table words pointing to known root | 0 | 0 | not logged |
| Nested table words pointing to known immediate auxiliary table | 0 | 0 | not logged |
| Nested table **external** pointer occurrences | **4** | **4** | **0** |
| Nested table ambiguous | 0 | 0 | not logged |
| Array-property **external** pointer occurrences | **0** | **2** | **0** |
| Array-property ambiguous | 0 | 0 | not logged |
| Borrowed original callback pointer field occurrences | **695** | **1,038** | not logged |

The 4+4+2 raw pointer occurrences **are not deduplicated** in Phase1852; they are not proof of distinct tables, valid external objects, active Source network serialization edges, or original network implementations. The 695/1038 callback values are *field occurrences*, not unique functions.

**Latest original-game owner-tested source SHA:** Phase1852 PR #1869 HEAD `dd4988588f947f15850f7f9b97bd94479b7b8536`, **all 6 original-free CI workflows succeeded**. Preserve this checkpoint unchanged.

## Implemented original-free next-hop staging

Phase1853 adds `pc/windows_x86_proxy/src/next_hop_aux_network_survey_phase1853.hpp`, which accepts SHA-authenticated valid private root and immediate auxiliary property snapshots. It selects only the raw pointer words previously classified as *external*. For every distinct external target in each separate first-level-child or array-candidate section it performs either:
- exactly one bounded **20-byte RecvTable/SendTable header read** and 64-byte-bounded printable source name check with existing `sin_phase1850::ReadAuxTable`. This validates 32-bit pointer alignment, non-negative header property count, **<=1,024 properties** and no uint32 arithmetic wrap for the declared property's array bounds, without reading any of those child property records or traversing deeper links;
- exactly one guarded **60B RecvProp / 76B SendProp record** read and bounded descriptor name validation through `sin_phase1850::ReadAuxArrayProp`; no array-element property execution, nested traversal, callback execution, engine table publication or original asset writes.

Production readers are the existing `VirtualQuery`-checked `sin_phase1839_read_original`. Dedup keys are **process-private stack arrays**, capped at **256 distinct table targets + 256 distinct array descriptor targets per section**. Original source addresses, property names and bytes never appear in the public `Report` or owner trace. The report exposes only aggregate edge/unique/valid/rejected/declared slot counts and independently reconciles child vs array-candidate sections. If the private images, header reads or counts reject, it logs an aggregate, nonfatal survey failure without disabling the earlier Phase1851/1852 private metadata or modifying gameplay.

Production `init_witness_phase1828.c` first completes Phase1852's no-dereference census, then performs Phase1853 second-hop reads, reconciles the new table/array raw pointer edge occurrence totals to the Phase1852 census, and records only guarded aggregate results. The owner launcher emits:

```text
ORIGINAL_CLIENT_PRIVATE_NEXT_HOP_NETWORK_SURVEY: ... table_edges=4 table_unique=? table_valid=? table_rejected=? table_declared_props=? array_edges=0 ...
ORIGINAL_SERVER_PRIVATE_NEXT_HOP_NETWORK_SURVEY: ... table_edges=4 table_unique=? table_valid=? table_rejected=? table_declared_props=? array_edges=2 array_unique=? array_valid=? array_rejected=? ...
```

These values are **expected based on Phase1852 owner source evidence**, but **NO Phase1853 real-game test has occurred yet**, so unique target counts/valid headers/declared props are deliberately unknown.

## Original-free safety and regression gate

The portable fake Source fixture tests dedup (duplicate target read once per section), separate child and candidate sections, both different 20B Source header name offsets, 76B server array candidate ABI, capped nonnegative property count and overflow guard, checked source buffer immutability, deliberately invalid 1,025-prop header, unreadable external candidate, and malformed private snapshot fail-close behavior. The native Win32 x86 fake Source slot5/slot10 tests assert actual native production witness marker completion in both roles without original DLLs. A strict source-only audit verifies that Phase1853 reads only first headers/names through the already guarded Phase1850 helper and logs no raw source addresses/names.

**Still remaining:** private *second-hop child property* copies, any shared/recursive graph resolution, active Source network serialization, proxies and their exact calling conventions, original entity factory methods and game logic, a full no-original-DLL standalone Windows engine boot, and any native Android/Quest 3 gameplay adaptation. Phase1853 is a bounded metadata observation step, not a fully decompiled/recompiled game.
