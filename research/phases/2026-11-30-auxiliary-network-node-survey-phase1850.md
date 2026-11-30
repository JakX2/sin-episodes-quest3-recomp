# Phase1850: bounded one-hop original Source auxiliary network node survey

## Owner verified Phase1849 baseline

2026-11-30 original SiN Episodes Windows game PID **4344**, trace `Phase1849-Owner-Trace-20261130-091059.txt`, user confirmed **successful gameplay and no crashes**. Real same-PID Source engine called independently reconstructed class-list getters and received 191 client and 164 server **OWNED class descriptors**, with 164 server IDs mirrored to original static locations. **939 client RecvProps and 858 server SendProps**, all with own name buffers, were copied into private native process images. Original engine networking, creators, callbacks, serializers, table precalc and non-root tables remain borrowed. No standalone port or callback replacement is proven.

The Phase1849 raw pointer-word census gave:

| Private raw root-field category | Client 939 | Server 858 |
|---|---:|---:|
| Nested-table references to known class roots | 171 | 140 |
| Nested-table references outside known roots | **31** | **30** |
| Array-property references outside known root arrays | 0 | **11** |
| Ambiguous known roots | 0 | 0 |
| Nonzero original callback slots | **927** | **1,320** |

Counts are **pointer occurrences**, not unique objects, proven active wire serialization edges or unique callback functions. No original DLL/PE data is published.

Source commit pinned: `ec1315f1b83e78049ab7dad69e84f25ff4ba1c5c`, PR #1866. Preserve it as the most recent owner-tested baseline. The voluntarily closed process's exit status is not a game crash target per owner instruction.

## Why Phase1850 is the next barrier

The 31+30 external table references and 11 external array-property references may correspond to auxiliary data tables, shared child structures, generated array properties, or malformed/unused pointers. The source graph is not closed until these nodes are discovered, de-duplicated and their property records understood. Counting unique targets separately from their occurrences prevents overestimating reconstruction scope.

## Implementation: first hop ONLY, with no writes

`auxiliary_network_node_survey_phase1850.hpp` is an original-free, portable C++17 header used by both Linux synthetic and native Windows x86 proxy tests. It consumes only already validated private Phase1849 property images and an injected bounded read-only callback (production `sin_phase1839_read_original`, which uses `VirtualQuery` before `memcpy`).

- Compare each original raw field word against known class-root arrays and tables. Only pointers outside them are candidates for the auxiliary survey. Results remain raw structural hints, not proof of semantically active Source datatable/array types.
- Deduplicate external raw source pointers with **strictly bounded 256-key LOCAL stack arrays** per role; count unique targets and repeated references separately. Never emit addresses, names, original data or property bytes.
- For a distinct external table, read exactly its 20-byte Source `RecvTable` or `SendTable` header and at most 64 bytes of ASCII table-name string. Validate native byte layout, nonnegative declared-property count ≤1024, 4-byte alignment and PE32 arithmetic of its declared prop-array span. No child props are read and no recursive traversal occurs.
- For a distinct external array-property target, read only one 60-byte `RecvProp` or 76-byte polymorphic `SendProp` record. Check client type ≤5 or server type ≤7, valid server C++ vptr, 64B bounded property-name string. Never invoke array-length proxies, original callbacks or Send/Recv table precalculation.
- Preserve all original pointers in local temporary keys only, never in the output `Report` or log. `Report` consists entirely of bounded numerical aggregates.
- Count validation success/failure, raw external occurrences/unique/repeat counts, and the sum/max of externally validated table-declared prop counts. These declared counts **are not yet owned network property arrays**.
- A failed survey **cannot revoke** the known-good 939/858 private captures; the owner trace clearly reports `_UNAVAILABLE` without modifying original property tables or class lists.

The existing Phase1845 engine-returned 191/164 class nodes, 164 server ID mirroring, Phase1848 property copies, and Phase1849 raw pointer counts remain untouched and active. Engine still sees original SendTable/RecvTable pointers.

Expected bounded owner trace markers after CI and optional owner run:

```text
ORIGINAL_CLIENT_PRIVATE_AUX_NETWORK_SURVEY: ... scanned=939 table_edges=31 table_unique=? table_valid=? table_rejected=? table_declared_props=? array_edges=0 ...
ORIGINAL_SERVER_PRIVATE_AUX_NETWORK_SURVEY: ... scanned=858 table_edges=30 table_unique=? table_valid=? table_rejected=? table_declared_props=? array_edges=11 array_unique=? array_valid=? array_rejected=? ...
```

These counts are observed from private process memory only. They are **not claims of independent active networking** or of which object pointers are safe to give to the engine.

## Regression, CI and next move

Portable fake Source runs complete 939+858 root snapshots, puts two references to one valid external table, one invalid external table, two references to one valid external array record and one invalid array record, and checks exact dedup/read-failure, count limits and untouched original source. Native MSVC x86 fake Source slot5/slot10 asserts `client-own-aux-nodes-scanned=939` and `server-own-aux-nodes-scanned=858` without any retail code. Strict source audit forbids network publication, original-function execution or original pointer logging; owner PowerShell only emits numeric aggregates.

Do not ask user to test until dedicated Linux GCC strict, Windows Win32 MSVC /W4 /WX + CTest, SHA source audit, and broader six CI checks pass.

After owner measurements, prioritize actual distinct auxiliary tables/arrays and their child-property cardinalities. **Next after Phase1850:** authenticated, bounded one-level auxiliary-property image captures; type/offset parity checks; independent source callbacks after ABI analysis; and only much later opt-in engine table replacement. No Android/Quest 3 networking boot can be inferred from this survey.
