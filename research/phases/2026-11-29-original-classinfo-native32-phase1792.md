# Phase 1792: original 164 ServerClass records and native32 ClientClass ID writeback

## Source ABI scope

This phase connects three already authenticated original 2006 sources:

1. **Phase1781**: original engine.dll 283B class-info matcher at
   VA 0x20007C30 (whole SHA-256
   eef60794ea5ad69e8b429830b1b2dbcc5de84e375ef9006c8e28e447226a3292)
   consumes **16B server ClassInfo** records and assigns the *incoming
   server record ordinal* to the matched native **ClientClass+0x14**.
2. **Phases1782-1783**: the independently source-recovered original
   **164 ServerClass names in sorted registration order** plus all 164
   original SendTable names, with 163 exact client table matches and one
   case-only CWorld difference (DT_WORLD versus DT_World).
3. **Phase1791**: all 211 static client RecvTable+0x0C name pointers
   are now actual source-authenticated strings in owned host-native32
   arena memory, not missing native fields.

Original class layout up to the fields actually needed by this source
engine matching function:

| Native ClientClass offset | Meaning in host image |
| --- | --- |
| +0x00 | entity creator pointer (NULL, unimplemented) |
| +0x04 | event creator pointer (NULL, unimplemented) |
| +0x08 | network class name pointer (owned host string token) |
| +0x0C | original RecvTable pointer (owned host table token) |
| +0x10 | next ClientClass pointer (owned linked-list token) |
| +0x14 | server-assigned class ID (source ordinal, or host -1) |

The old Phase1700 class nodes intentionally allocate **only 20B**, ending
before the original class-ID field at +0x14. Writing that field directly
would overrun their allocated node and could corrupt subsequent host
records. Phase1792 uses **new opt-in 24B nodes** with a separate owned
arena copy, preserving the old Phase1700 image and its fail-closed gate.

Original engine ClassInfo record mapping:

| Native ClassInfo offset | Modeled field |
| --- | --- |
| +0x00 | pointer to resolved host-native32 ClientClass token |
| +0x04 | incoming server class name pointer |
| +0x08 | incoming server SendTable name pointer |
| +0x0C | source field meaning unverified; host zero placeholder |

Only the fields independently established by Phase1781 are claimed to
match source semantics. The host allocation and unknown +0x0C field are
**not** a byte-exact replay of engine-owned memory.

## New owned native32 integration

New include/sin_compat/original_client_classinfo_native32_phase1792.hpp
implements a separate, transactional, source-ordered build:

- Require the real original 191-class catalog and exactly 164
  source-authenticated server name/table pairs.
- Read every original static RecvTable+0x0C name from Phase1791's
  already built arena and reject class/node/table name drift.
- Invoke the **existing Phase1781 TryAssign algorithm** rather than
  reimplementing engine class-matching semantics. Require all 164 server
  names to resolve to a client and their RecvTable names to match
  case-insensitively.
- Allocate 191 owned **24B** class records with linked next tokens.
  Preserve authentic class-list order. Write exact incoming server
  ordinals at +0x14 for the 164 matches. Use **0xFFFFFFFF only as a
  host unassigned sentinel** for the 27 unmatched client-only classes,
  not a claim about original PE32 .data initialization.
- Allocate 164 contiguous **16B** host-native32 ClassInfo records,
  each referencing its resolved 24B class token and its original
  incoming server class and SendTable names.
- Audit the full 191-node linkage, all 164 record-to-class pointers,
  table-name equality, source ID correspondence and 27 unassigned
  class fields before publishing the new **owned test image**.
- Original Phase1700 20-byte nodes and original-static source names
  remain unchanged. No retail source callback or allocator executes.

The true original 164-class join was independently recomputed from
three repository source manifests this session: **164/164 matched,
27 client-only, one ASCII-casefold difference**. Examples of true
original 2006 network class IDs:

| Source class | Server ID |
| --- | ---: |
| CBaseTempEntity | 16 |
| CHL2_Player | 49 |
| CNPC_EliteGrunt | 59 |
| CWeaponMelee | 152 |
| CWorld | 156 |

## Regression and native Win32 scope

tests/test_original_client_classinfo_native32_phase1792.cpp verifies
all 164 generated ClassInfo pointers and class-ID field writes,
all 191 linked ClientClass nodes, correct exact-source name pairs,
unchanged Phase1700 arena, the 27 host unassigned sentinels, and
reassignment after deliberate server record order permutations.

It checks transactional refusal of a bad World SendTable,
unknown server class, duplicate server name, wrong 164-class count,
missing static RecvTable+0x0C pointer, and corruption of a resolved
ClassInfo pointer or native +0x14 class ID.

Finally, the newly owned 24B class list and Phase1790 opt-in specialized
RecvTables are combined to traverse **227 host-native32 RecvTables,
1,818 properties and 223 nested type-5 edges** without installing
any real engine callbacks.

Dedicated GCC, Clang, sanitizer and MSVC Win32 tests are added.
The Phase1792 workflow reruns earlier Phase1791 actual 211-table-name
and Phase1783 authentic 164-name pairing tests. The new CI jobs have
not yet been verified passing.

## Important limits

This is **host-only** source ABI materialization, not a loaded 2006
engine ClassInfo array. Real engine startup, network ClassInfo
bitstream parsing, original allocation ownership, 191 creator
functions, actual native RecvProxies, the full 353B AnimOverlay
length-change handler, and production VClient011.slot5 remain
unimplemented. Windows gameplay boot, Android native startup and
Quest 3 are not established by this phase.

### Reproduce (original-free)

    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_classinfo_native32_phase1792.cpp -o /tmp/sin-phase1792
    /tmp/sin-phase1792 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_server_source_class_ids_phase1782.csv research/manifests/original_server_sendtable_names_phase1783.csv
