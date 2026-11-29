# Phase 1795: real original static numeric-name pointer sharing

## Why the preceding host arena was not source-faithful

The original 2006 PE32 has **one global static table of 256
pointers to strings `000` through `255`**. The fourteen generic
nested-array builders and the separate specialized AnimOverlay builder
both reuse pointers from this table when naming generated RecvProps.

The Phase1700 host arena previously constructed **691 independent
NUL-terminated copies** of generated numeric names, one for each
generic element. Phase1790 independently created fifteen more copies
for the specialized overlay. Those names were text-correct but
**not source-pointer-alias-correct**. Treating every name as a separately
allocated object also obscures the critical distinction between
original static string pointers and original allocator-owned
dynamic RecvTable, generated property array, and outer name allocations.

This phase preserves the exact original shared-name pointer topology
in host-owned 32-bit tokens.

## Original unchanged owner PE32 source audit

Original private client.dll SHA-256:

`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

The complete original static pointer table lives at **0x242FB110**
inside PE32 **.data** (not .rdata), is exactly **1,024 bytes (256
little-endian DWORD pointers)**, and has full SHA-256:

`7f419caa89c32a637e4f7b7b81f247e232fcc55d1673721e6a3c9dd46d040506`.

All 256 pointer values are distinct and dereference into the
original client's **.rdata** to the four-byte strings `000\0`,
`001\0`, ... `255\0`. The original file was independently
read and all **256/256 strings** were validated against their exact
three-digit decimal indices. Source pointers are **not committed** to
the repository and **not made host-dereferenceable**.

Both original builders reference the SAME source .data table:

| Original source instruction | Source behavior |
| --- | --- |
| 0x24126F80 (generic 351B builder) | `mov ecx,[eax*4+0x242FB110]` reads global indexed pointer |
| 0x24126F8B | writes that shared pointer to generated RecvProp+0 |
| 0x2412734C (specialized 621B builder) | places `0x242FB110` in loop's table cursor |
| 0x24127386 | reads the current shared numeric name pointer |
| 0x24127388 | stores that exact pointer to numbered overlay RecvProp+0 |
| 0x241273A4 | increments shared pointer table cursor by 4 bytes |

Complete builder hashes independently verified:

- Original 351-byte generic builder at 0x24126E90, SHA256
  `c6c8d8af7d77994a6ff4292d9a432172bad6e9a3d72d29b6ec8284c3a3eac0db`.
- Original 621-byte overlay builder at 0x241271B0, SHA256
  `a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6`.

The new owner-private read-only original auditor
`research/tools/audit_sin_original_shared_numeric_names_phase1795.py`
pins the complete .data pointer-table SHA256, verifies all 256
pointer targets against source .rdata string bytes, and gates all
nine original source x86 indexed-lookup/write witnesses. This
**passed locally against the unchanged original owner DLL**, without
including the executable or pointer bytes in the public repository.

## Exact alias counts

The fourteen generic nested child arrays contain **691 source
RecvProps** of counts 33,33,33,33,33,33,33,256,64,24,4,48,32,32.
Each element `j` obtains string pointer `global_numeric_names[j]`.

The specialized 15-layer AnimOverlay contributes **15 more numbered
properties**, indexed 000 through 014, from that very same table.
The separate `lengthproxy` property is NOT an indexed name.

Thus **706 generated RecvProp name-pointer fields alias only 256
distinct original static name strings**, not 706 allocations.

| Indexed original name | Number of referring generated RecvProps |
| --- | ---: |
| `000` | 15 (fourteen generic arrays plus overlay) |
| `014` | 14 (thirteen generic arrays plus overlay) |
| `255` | 1 (the 256-element raw panel bit-vector array) |
| All numeric generated name fields combined | 706 |
| Distinct original name pointers | 256 |

This source proof reduces the original numeric element-name
heap allocation count to **zero**; it does not change Phase1794's
separate fourteen allocations for formatted *outer* RecvProp names
or the 28 direct property-array/table allocations.

## Host model implementation

In `original_client_native32_recvtable_image::Image`:

- Allocate exactly one **1,024-byte owned 256-word pointer table** in
  the test sandbox and exactly 256 copies of the original 4-byte
  `000..255` strings as **owned host tokens**. They never reference
  PE32 VA 0x242FB110 or any actual original source pointer.
- Keep the 256 tokens in `numericIndexNameTokens` and the table token
  in `numericIndexNamePointerTable`.
- All **691 generic generated RecvProps** now store those same
  pointer-table values at native `RecvProp+0` rather than allocating
  their own independent indexed name bytes.
- The Phase1700 **default 224-table incomplete rooted walk** now
  rejects both a corrupt shared-name pointer entry and any
  byte-identical separately allocated fake `000` name pointer
  in a generated child RecvProp.

In the Phase1790 specialized builder:

- `TryAttach` accepts an **optional explicitly supplied source
  numeric-name pointer table token**. Existing earlier host-only
  callers retain the previous fallback for compatibility; callers
  requesting the fully original-source shared-name layout pass
  `Image::numericIndexNamePointerTable`.
- Validate **all 256** original numbered pointer names transactionally
  before any allocation or parent-link mutation.
- Populate the fifteen overlay numbered property names by borrowing
  host tokens from the same existing pointer table, **not** copying
  another fifteen per-item strings.
- Store the shared pointer-table token in the specialized graph's
  `Tokens` record. `TryAudit` rejects a byte-identical but
  wrong-source-pointer name in any of the fifteen specialized slots.
- Phase1793's strict `TryValidateAllSourceTables()` additionally
  enforces that all 691 generic generated property names point to the
  same exact pool tokens when the specialized source pool is enabled.

The pool is host-owned memory with 32-bit integer pointer tokens.
It is intentionally **not** an original PE32 heap layout, a process
memory map, or a claim that the source .rdata strings are dynamically
allocated.

## Regression contract

`tests/test_original_client_shared_numeric_names_phase1795.cpp`:

1. Constructs all 211 source static RecvTables, fourteen generic
   generated child tables and 191 source client classes without
   original DLL execution.
2. Verifies all 256 owned names are unique tokens with exact
   `000..255` strings and that all 691 generic RecvProp names alias
   their appropriate pool entry.
3. Loads the authenticated Phase1704 1,110 original property names
   and attaches the original 15-layer specialized table using the
   SAME 256-entry pointer pool.
4. Verifies **all 706 original numeric name references** and the
   specific 000 / 014 / 255 alias counts.
5. Completes the **227-table / 1,818-RecvProp / 223-type5** strictly
   authenticated host RecvTable graph with original property names.
6. Refuses a corrupted global name entry, separately allocated
   byte-equal `000` strings in generic and overlay properties,
   and a malformed last index entry during transactional overlay
   attach. The previous registration order must remain intact
   after every failed strict walk.
7. Runs the default Phase1700 incomplete walk on an altered
   generated numeric name and confirms even it fails closed.

A dedicated Linux GCC/Clang, sanitizer and Win32 MSVC workflow
retains source-only public tests and reruns the earlier Phase1794
generic table names and Phase1793 complete original graph tests.

## Remaining real engine boundaries

This establishes exact source pointer-sharing identity at the
**host-owned metadata** level. It does NOT prove original allocated
RecvProp array/table destruction behavior, original CRT/static
data relocation on 64-bit/Android, native callback signatures,
actual net bitstream decoding, entity creators or live
VClient011.slot5 publication.

The original static numeric name table should NOT be passed to
the original heap deallocator. However which dynamic arrays,
helper contexts, outer property name copies or RecvTable objects
are eventually freed in the commercial game remains unknown.

Windows gameplay, Android and Quest 3 execution remain unverified.

### Public reproduction

    python3 research/tools/audit_sin_original_shared_numeric_names_phase1795.py --self-test
    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_shared_numeric_names_phase1795.cpp -o /tmp/sin-phase1795
    /tmp/sin-phase1795 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_client_static_recvprops_phase1704.csv

### Owner-original private source proof

    python3 research/tools/audit_sin_original_shared_numeric_names_phase1795.py --client /private/client.dll
