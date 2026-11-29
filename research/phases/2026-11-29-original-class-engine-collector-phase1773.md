# Phase 1773: reconcile original 191-class evidence and bound the engine RecvTable collector

## Evidence and distinction

Phase1696 previously authenticated an original 191-entry ClientClass chain against
owner-original 2006 PE32 `client.dll`, SHA256
`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.
Its portable catalog `research/manifests/original_client_class_catalog_phase1696.tsv`
uses **zero-based** CRT indices and **head-to-tail** linked-list order.

Phase1772 independently decoded all 191 original direct registrar function bodies:
66 exact 21-byte simple prepends and 125 exact 61-byte inline constructors.
Its 191-row source fingerprint is
`a203815497aac4e43cb927ee28b588177162a2218693e0a0c972079d36176464`.
Phase1772 uses **one-based** CRT ordinals and **ascending execution order**.
The two catalogs therefore require both an index-base conversion and a list
reversal before row-wise comparison. No source file order is substituted for
original CRT order.

`research/tools/audit_sin_original_client_class_consistency_phase1773.py`
checks the original owner-only SHA authentication of both earlier audits and
then rejects any source-level mismatch in all **191** registrar ordinals,
class descriptor VAs, original network class names, ordinary/event creators,
RecvTable VAs and 66/125/149/42 family/kind split. The existing public TSV
fingerprint is also required. `--self-test` uses synthetic 191-row data and
intentional mutations; it does not claim original DLL verification in CI.

## Proven original engine consumer boundary

The owner-original engine SHA is
`f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`.
The earlier Phase1696 `audit_sin_original_engine_clientclass_consumers.py`
authenticated full original engine functions at `0x20023B90` (21 bytes),
`0x20023BB0` (125 bytes), and `0x20085630` (102 bytes).
Their source behavior establishes the `VClient011.slot5` indirect call,
ClientClass RecvTable at +0x0C, next node at +0x10, a 1024-entry fixed
staging region, RecvTable processed flag at +0x11, and recursive
RecvProps with stride 0x3C (60 bytes), nested type 5 and nested table
pointer at RecvProp+0x28.

`include/sin_compat/original_engine_class_collector_phase1773.hpp` is a
**host-owned, inert-index reconstruction** of those parts of the traversal.
It stages a source-shaped class chain and marks nested tables *before* descent,
including safe handling of repeated tables, recursive cycles and premarked
entries. It adds transactional refusal of dangling references, class-list
cycles, more than 1024 stage entries, more than 4096 slots per test table,
and more than 1024 nested levels. Those last two numerical bounds and the
transactional refusal are **test-host safety choices**, not claims that
original Source validated them.

Synthetic C++17 tests cover 191/1024/1025 classes, nested cycles, shared
state, earlier initialized tables, malformed references, excessively deep
recursion and no side effects on failed operations. GCC, Clang, sanitizers,
and Windows MSVC Win32 tests are run by the dedicated workflow.

## Owner-original binary verification performed 2026-11-29

The actual user-provided 2006 PE32 client.dll and engine.dll were read
locally, without publishing or modifying either executable. Both SHA-256
values match the pinned identities above. A **separate independent binary
scanner**, using original CRT entries and a direct .text global-head-store
scan, reproduced **both full manifest SHA-256 fingerprints** from
Phase1696 and Phase1772 and reconciled all 191 rows, the 66/125 registrar
families, 149/42 creator split, and CWeaponMelee/CBaseTempEntity head/tail.
The three engine consumer functions also matched their complete original
method hashes and instruction offset witnesses.

This original verification is distinct from GitHub Actions' fabricated-data
tests. It is not a successful owner Windows replacement-DLL runtime test.

A further read-only disassembly identifies the 102-byte 0x20086930 helper
(SHA-256 `8e87f3939f7b13cc218bc3ae6d0f8ab43689519fcb58276e359794221a05645e`)
as a linked-list insertion path with 8-byte indexed entries and 16-bit
predecessor/successor links. Its allocator helpers and production lifecycle
are **not** reconstructed here; this is a candidate for a separate phase.

## Unimplemented, unchanged production boundary

The engine's 0x20086930 linked-list insertion path, its allocator and
its production lifecycle are **not** reconstructed here. Native RecvProp field flags and proxies, live table
allocation and ownership, network bitstream decoding, engine-assigned class
IDs, entity/event creators and class-registration lifetime remain unsolved.
The 191 direct registrars are not proof that indirect/dynamic additions are
impossible. No arbitrary original x86 addresses are called in this model.
No executable Source DLL bytes are committed.

**Do not enable retail `VClient011.slot5` or `ClientClass.recvTable`.**
This is not a playable Windows client and not an Android/Quest 3 port.

## Reproduction

Public original-free:

```sh
python3 research/tools/audit_sin_original_client_class_consistency_phase1773.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_class_collector_phase1773.cpp -o /tmp/sin-phase1773
/tmp/sin-phase1773
```

Owner-private original file read-only cross-validation:

```sh
python3 research/tools/audit_sin_original_client_class_consistency_phase1773.py --client /private/client.dll --engine /private/engine.dll
```

The original images must be the exact SHA-pinned originals; public CI never
receives or reconstructs them.
