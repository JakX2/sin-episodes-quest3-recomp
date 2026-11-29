# Phase 1793: fail-closed source identity on the complete native32 RecvTable graph

## Concrete defect found while auditing Phase1790

The existing Phase1790 opt-in `TryWalk` returned a complete host-owned
graph when 227 in-range table tokens could be traversed with RecvProp
native types <=5 and counts <=256. That was **not sufficient** to
authenticate the entire original source schema:

- Swapping two otherwise valid source RecvTable network-name tokens
  would preserve memory bounds and type counts.
- Replacing a type-5 child pointer with a different owned RecvTable token
  would still be memory safe, but route network data to the wrong class.
- A generated array element type or native member offset could be
  changed to another in-range value.
- Reordering the 191 client class roots would preserve table reachability
  but violate original VClient011.slot5 order.
- Original type-3 string buffer capacities and type-4 array descriptor
  layouts could drift without changing table counts.

These are ABI and game-state integrity errors, not just sanitizer concerns.

## New source-authenticated fail-closed validator

The updated `include/sin_compat/original_client_overlay_native32_image_phase1790.hpp`
now calls `TryValidateAllSourceTables()` BEFORE performing any opt-in
host-native32 recursive traversal.

It validates the following against immutable original 2006 PE32
source-recovered metadata:

| Input | Exact source contract |
| --- | ---: |
| ClientClass root order | first 191 original static table tokens, exact ordinal order |
| Original statically constructed RecvTables | all **211** names and declared counts |
| Original static RecvProps | **1,110** native type values |
| Original statically declared type-5 routes | **207**, exactly 192 static links + 14 generic generated + one specialized AnimOverlay |
| Original directly authenticated member offsets | **1,082** native RecvProp +0x2C member offsets |
| Original string property capacities | all **12** native type-3 RecvProp +0x0C bounds |
| Original type-4 array descriptors | all **13** original array names, element stride/count, null original callbacks in the host |
| Original generic type-5 child tables | **14** source shapes, **691** generated RecvProps with exact `000..` numeric names, types and element-relative +0x2C offsets |
| Original specialized overlay descendants | 16 outer RecvProps + one length RecvProp = **17** generated descriptors |
| Complete host-reachable graph | **227** distinct table tokens, **1,818** properties, **223** traversed native type-5 edges |

An additional object-ownership gate rejects **overlapping source RecvProp
array ranges** (using 64-bit overflow-checked span arithmetic). Three
original static tables have zero properties and deliberately have NULL
host-array tokens; all other source static, fourteen generic and two
specialized property arrays must be disjoint. This prevents a false
graph match when two generated arrays have identical 33x4 layouts but
the host accidentally aliases their writable property storage.

The Phase1793 validator uses existing Phase1697/1699/1702/1703/1708
source arrays, Phase1791 static table names and the authenticated
Phase1790 overlay helper graph. It does NOT fabricate missing source
metadata or install any original 2006 executable callback pointer.

The function validates all 211 static table identities, including the
separate original auxiliary `DT_Animationlayer`, before permitting a
real host-only source walk. `TryWalk` retains its existing atomic
`Walk` result semantics and now also checks the expected complete
227/1818/223 end cardinalities. A malformed graph cannot publish a
partial registration order.

## Independent count and linkage cross-check

The original source metadata was separately decoded to check that:

- 211 source table counts sum to **1,110**, and there are **207**
  original type-5 properties.
- Exactly **192** static source edge triples, **14** generated array
  edge triples and **one** specialized edge classify all 207 type-5
  parent properties without duplicates or missing slots.
- With all 191 genuine original class tables as roots, the resulting
  source graph reaches **all 211 static RecvTables** only after the
  specialized 15-layer link is enabled, plus the 14 generic and two
  specialized dynamic tables: total **227**.
- The 211 table identities correspond exactly to the source-named
  Phase1791 CSV and no source type-5 path is unclassified.

This cross-check passed independently of the C++ validator. It verifies
source metadata consistency, not executable network replication.

## Test gate

`tests/test_original_client_native32_source_integrity_phase1793.cpp`
first reconstructs the original 191-class, 224-table incomplete image,
attaches the 15-layer overlay only to its private owned arena, and then
asserts source validation plus the exact 227/1818/223 result.

It uses **16 negative mutation classes**, including:

- swap real table name pointers to other in-bounds original names;
- change a genuine type-5 property to legal type 0;
- redirect a native type-5 child to a different *valid owned table*;
- change a static source property count while keeping it in-range;
- change a source native member offset at +0x2C;
- alter a genuine type-3 original string capacity at +0x0C;
- alter a genuine type-4 original element count at +0x34;
- change generated array element native type, member offset, name or count;
- alias two separately allocated 33-element generated array buffers that have otherwise identical source layouts;
- redirect the specialized parent's native child pointer;
- reorder the 191 rooted class tokens or swap generic child token mapping;
- alias two static table ordinals to one token.

Every failed attempt must leave the prior successful walk result
unchanged. Linux GCC/Clang, sanitizer and Win32 MSVC original-free CI
checks are added. Phase1790's 227-table graph and Phase1792's
164-server-class native32 writeback are rerun as inherited regressions.

**Verification separation:** source manifest cardinality/edge coverage
were independently checked and agree with these exact numbers.
The branch C++ and Windows GitHub CI must be observed passing before
the runtime-validator result can be claimed green. Mergeability alone
is not CI success.

## Limitations and future work

The 227-table image still exists only as **host-owned 32-bit arena
tokens**, never pointers the 2006 engine may dereference. The original
2006 static and dynamic table constructor code, actual proxy ABI and
allocation ownership remain distinct problems. The original 353-byte
animation count-change gameplay callback is not executing. Network
bitstreams and class creators are not implemented. The source server
and client original files are kept private.

Do not expose original `VClient011.slot5` or claim gameplay boot,
Android or Quest 3 execution based on this graph.

### Public reproduction

    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_native32_source_integrity_phase1793.cpp -o /tmp/sin-phase1793
    /tmp/sin-phase1793 research/manifests/original_client_class_catalog_phase1696.tsv
