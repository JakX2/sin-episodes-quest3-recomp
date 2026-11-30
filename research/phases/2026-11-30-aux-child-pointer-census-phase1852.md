# Phase1852: one-level auxiliary child pointer census without dereferencing any original links

## Owner verified Phase1851 baseline

The original SiN Episodes Windows game successfully ran with no owner-visible crashes, original process PID **18784**, 2026-11-30 09:45:45–09:48:47. Phase1851 owner trace `Phase1851-Owner-Trace-20261130-094545.txt` showed original client/server Init TRUE, **191/164** independently compiled Source class list nodes returned to the game, **164** original server static ClassIDs synchronized, and **939 client / 858 server root network properties** privately captured with owned property names.

On top of root images, original source headers validated **29 client and 28 server distinct auxiliary network tables**. Phase1851 additionally captured **696 client immediate child RecvProps and 681 server child SendProps** plus **11 server external array descriptor candidates**, all in privately owned shallow images, with independently relocated property names and first-level table header props/name pointers. None are engine-published; original callbacks, C++ SendProp vptrs/matching RecvProps, nested graph links and all network serialization remain original.

Owner-verified source SHA `db438e50e3e1d0946eb9d7da2bc4c7264aa2a56c`, PR #1868. **Preserve it**; Phase1852 develops only on a separate child branch.

## The next unknown: transitive references from those 1,377 immediate children

Cloning 696/681 direct child descriptors did not establish their nested DataTable, array-element or callback dependencies. The source property pointer graph may refer back to the known 191/164 class-root tables, to the 29/28 already validated auxiliary tables, to root or auxiliary property-array slots, to the 11 separately captured array candidates, or to still **unknown auxiliary targets**. Source's DataTable semantics and recursive child structures are not understood simply by copying the root pointers.

**Phase1852 deliberately classifies raw pointer words only.** A nonzero word or name/offset match does not assert an active network serialization edge or prove independent DLL gameplay.

## Implementation and safety model

The Phase1851 private images now retain, alongside their owned shallow arrays, the original 32-bit addresses of every auxiliary table header and original direct property-array base, and the original source address of each captured external array descriptor candidate. These values remain **PRIVATE** static process memory; none is returned to Source, printed, included in a public log or persisted in a repository artifact. Source header/name/property bytes are still read only through the previously SHA-gated, `VirtualQuery`-guarded read callback at private capture time.

The new pure source-independent `aux_child_pointer_census_phase1852.hpp` inspects **only already captured native byte arrays**. There are **no original memory reads and no new pointer dereferences** at this stage. It recognizes Source ABI RecvProp60 (type+4, array+24, varProxy+32, dtProxy+36, nested RecvTable+40) and polymorphic SendProp76 (vptr+0, matchingRecv+4, type+8, array+24, varProxy+56, dtProxy+60, nested SendTable+64). Counts are computed separately for the 696/681 direct child descriptors and the 11 server array candidate descriptors.

For every raw nested-table pointer word, classify **null**, **known class-root table**, **known first-hop auxiliary table**, **external/unresolved**, or **ambiguous multiple matches**. For every raw array-descriptor pointer word, classify **null**, **known root property slot**, **known auxiliary property slot**, **known separately captured array descriptor**, **external/unresolved**, or **ambiguous multiple matches**. Bounded pointer equality and uint32 subtraction/stride checks prevent wraparound and false positives on overlapping source arrays; source pointers are never dereferenced or emitted.

Also count nonzero original callback pointer *fields*, native polymorphic SendProp vptr and matched-RecvProp fields, and type-specific raw DPT_DataTable=5 and DPT_Array=4 pointer occurrences. These fields are still **borrowed** and their counts are not distinct callback functions.

All diagnostics are **aggregate integer counters only**, which cannot expose commercial names, source raw pointers, original bytes or individual node data. If a Phase1852 private census rejects an invalid/malformed auxiliary image, the original Phase1851 private copy and the Phase1845 engine-facing class-list / 164-ID mirror remain intact. Source still uses the original Send/Recv table graphs and original game function pointers.

## New real-game measurement after CI

The owner trace is designed to summarize:

```text
ORIGINAL_CLIENT_PRIVATE_AUX_CHILD_DEPENDENCY_CENSUS: ... scanned=696 table_root=? table_aux=? table_external=? table_ambiguous=? array_root=? array_aux=? array_candidate=? array_external=? array_ambiguous=? borrowed_callback_words=?
ORIGINAL_SERVER_PRIVATE_AUX_CHILD_DEPENDENCY_CENSUS: ... scanned=681 table_root=? table_aux=? table_external=? table_ambiguous=? array_root=? array_aux=? array_candidate=? array_external=? array_ambiguous=? borrowed_callback_words=?
ORIGINAL_SERVER_PRIVATE_ARRAY_CANDIDATE_DEPENDENCIES: ... scanned=11 table_external=? array_external=?
```

These are expected diagnostic names and cardinalities from Phase1851; **no original-game Phase1852 run has occurred yet**, and no individual count values are predicted. Zero/known external counts are observations, not promises.

## Original-free regression gates

Synthetic fixtures must exercise all 939/858 root records plus owned auxiliary child graphs. The new tests exercise source provenance, matching known root and auxiliary table/array targets, matching the separately captured array candidates, unresolved and deliberate cross-category ambiguous aliases, nonzero original callbacks, type4/type5 classification, null pointer handling, and malformed copied-image refusal. The native Win32 x86 fake Source slot5/slot10 tests prove the production census was invoked after valid private captured images and reports bounded counters, without proprietary DLLs. Strict Windows and Linux source audits forbid original pointer dereference, engine networking publication or original bytes/names in logs. General Windows PC factory, original PE32 synthetic auth, fake Source DLL, and Android CI remain independent.

## After these counts

If deeper external pointers remain, prioritize deduplicated **next-hop** Source table headers and direct descriptor counts through the same bounded read-only staging. If the majority point back to already captured auxiliaries, plan safe relocation/linking of the full private graph and independent function proxy recovery. **No network graph is engine-published before full callback ABI, Source precalc and serializer parity are proven.** This work is still far from full client/server standalone recompilation and Quest 3 playable boot.
