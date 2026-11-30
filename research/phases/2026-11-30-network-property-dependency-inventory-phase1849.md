# Phase1849: private Source property pointer dependency census

## Stable original-game checkpoint

**Phase1848 owner-tested success** on 2026-11-30, Windows original game PID 15944. Real game ran without user-visible crashes, original client/server Init TRUE, independently compiled GetAllClasses and GetAllServerClasses handed 191/164 own class list descriptors to Source, all 164 original server class IDs synchronized, and **939 client RecvProps plus 858 server SendProps copied into private native images with relocated owned property names**.

Test source commit: `66782bfb0213340f472fa386ad56f7cc0e47cd23` (PR #1865). **Do not change it**. Proprietary original client.dll/server.dll still supply networking tables, callbacks, serializers and entity creator pointers. Private images were **not** given to engine.

## Next independence barrier

Raw private property images have correct native 60-byte RecvProp / 76-byte polymorphic SendProp shapes, but copying each raw record does not make it independent. Source-era layout contains:
- RecvProp60: array property pointer +24, array length proxy +28, value proxy +32, DataTable proxy +36, nested RecvTable +40.
- SendProp76: original C++ vptr +0, engine-matched RecvProp +4, array property pointer +24, array length proxy +28, value proxy +56, DataTable proxy +60, nested SendTable +64.
- Source table precalculations, generated nested arrays, auxiliary Send/Recv tables, callback functions, non-root property arrays and entity creators still belong to original compiled DLL(s).

Until every live referenced dependency is classified and reconstructed or explicitly borrowed, shallow descriptor buffers cannot be substituted into Source engine networking.

## Phase1849 original-free implementation

A small **private-only** sidecar is retained in each captured image: original 32-bit class-root table pointer and source property-array base for every one of the 191 client or 164 server roots. These addresses remain private process memory and are never logged or exported.

`network_prop_dependency_inventory_phase1849.hpp` uses the known Source-era ABI to classify **raw pointer words only**, without dereferencing any original pointer or invoking callbacks:
- Array pointer word: null; exact address of a property inside *one* known class-root property array; address that is not any known class-root property; address matching more than one known property array (ambiguous).
- Nested-table pointer word: null; exact unique class-root table; external/auxiliary/unresolved; ambiguous duplicate class-root table.
- Aggregate counts of nonzero ORIGINAL callback function pointer words, array-length proxies, original server C++ vptr words, matched original RecvProp words, and type histogram. The type counter does not assume that a nonzero pointer word is an active link. Type-based graph activation is **not** claimed.

Comparisons use read-only uint32 arithmetic; a pointer to a known property slot must be in bounds and stride-aligned. Unknown or duplicate sources stay unknown/ambiguous rather than silently forcing a match. No source bytes or pointers leave memory.

At private capture success, proxy computes these counts in its own process and emits bounded **aggregate counters only**. Existing validated `ORIGINAL_CLIENT_OWN_PROP_DESCRIPTORS_CAPTURED descriptors=939` and `ORIGINAL_SERVER_OWN_PROP_DESCRIPTORS_CAPTURED descriptors=858` stay intact regardless of census outcome. The Source engine still gets original RecvTable/SendTable pointers from published class lists.

The new owner trace marker will be:

```text
ORIGINAL_CLIENT_PRIVATE_NETWORK_DEPENDENCY_CENSUS: ... scanned=939 array_known=N array_external=N array_ambiguous=N table_known=N table_external=N table_ambiguous=N borrowed_callback_words=N
ORIGINAL_SERVER_PRIVATE_NETWORK_DEPENDENCY_CENSUS: ... scanned=858 array_known=N array_external=N array_ambiguous=N table_known=N table_external=N table_ambiguous=N borrowed_callback_words=N
```

These counts show which raw pointers are **not already explained by the 191/164 class-root tables**. They **do not** prove full nested graph ownership, independent callback serialization, or Android gameplay.

## Synthetic regression and verification

Portable original-free fixtures use all 939+858 property records and 191+164 table roots, with deliberate known/unknown pointer edges, original vptr and matched-RecvProp fields, nonzero callback fields, and source memory untouched. Duplicated synthetic table addresses must be classified ambiguous. Native MSVC x86 compiled synthetic Source slot5/slot10 validates the new private inventory markers. An original-free source audit forbids raw source pointer logging/engine publication. CI gated on strict Linux GCC and native Windows PE32 MSVC /W4 /WX, alongside the prior Phase1848 tests.

**Owner testing:** not required until CI passes. A later optional Phase1849 one-click owner test will make the root-vs-auxiliary/callback dependency counts available without touching the actual gameplay path.

## Next network work after this census

1. Reconstruct the **auxiliary/child RecvTable/SendTable** graph, including generated nested array descriptors and extra property blocks.
2. Resolve and independently implement or safely bridge Source standard and game-specific proxy callbacks; verify each native calling convention.
3. Build a full independently owned network property graph with original/source metadata parity and strict engine precalc compatibility.
4. Only then attempt a separately opted-in engine-facing SendTable/RecvTable replacement against the original game. Do not equate Phase1849 counts with replacement readiness.
