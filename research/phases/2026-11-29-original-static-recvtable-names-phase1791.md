# Phase 1791: authenticate 211 static RecvTable names and repair native32 +0x0C

## Critical engine-facing omission in the host model

The original 2006 PE32 engine class-ID matcher at VA 0x20007C30 (Phase1781)
reads the client RecvTable network-name pointer at RecvTable+0x0C and compares
it against the server SendTable name before assigning ClientClass+0x14.

The existing Phase1700 host-native32 Image::Build() initialized static
RecvTable+0 (properties), +4 (count), +8 (runtime) and +16/+17 (flags), but
**never wrote the native +0x0C name pointer**. Consequently the original
source-name class-ID regression tests from Phases1781-1783 can encounter null
arena tokens despite correct class-name and table-type metadata.

This phase repairs the actual 211 original host static table descriptors.

## Source-authoritative reconstruction

The owner-provided unchanged original client.dll is verified read-only by
whole SHA-256:

6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

The existing Phase1696 read-only original source parser verifies the full
34-byte original RecvTable constructor 0x24126A30 (SHA-256
6f9e7546053378e2146df443c8244c8250fa214ff339c5404fefd8c291a05555).
Its original text/rdata instruction scan finds **214 constructor calls**
against **211 distinct native RecvTable objects**. Three repeated calls
initialize already accounted source objects with matching arguments.

Each original source object has a concrete network name, original table
virtual address, native property-array virtual address, and source declared
property count. The 211 source identities total **1,110 static RecvProps**.

They are arranged in exactly the original 191 ClientClass linked-list order
plus the 20 independently authenticated auxiliary tables sorted by native VA.
The 20 auxiliary names exactly match Phase1698 metadata.

Examples of original source identities:

| Source class or auxiliary | Original native RecvTable network name |
| --- | --- |
| CWeaponMelee | DT_WeaponMelee |
| CBaseTempEntity | DT_BaseTempEntity |
| CWorld | DT_World |
| CKeypad | DTKeypad (no underscore; genuine original outlier) |
| auxiliary ordinal 196 | DT_Animationlayer |
| auxiliary ordinal 197 | DT_OverlayVars |

The 211-row source manifest is
research/manifests/original_client_static_recvtable_names_phase1791.csv.
Its complete SHA-256 including terminal newline is:

1bb6abd724e80af96a5df03d537e018b75224974f9bf6357b80d609a54051512

The independent private original-binary audit passed using the unchanged
client.dll. The source values contain labels only, not executable 2006 bytes.

## Host model correction

- New include/sin_compat/original_client_static_table_names_phase1791.hpp
  contains all original table identities and enforces 211 source-count
  agreements, unique native VA/name identities and original special ordinals
  at compile time.
- Phase1700 Image::Build() now populates **every static RecvTable+0x0C**
  with a host-owned copy of its authenticated original network table name.
  Original source string pointers are not reused as host pointers.
- AuditVisitedSourceTable() now refuses a wrong-but-in-bounds or null
  network-name pointer, rather than silently accepting correct types/counts
  attached to an incorrect table identity.
- The incomplete original m_AnimOverlay child remains NULL by default.
  Phase1790 opt-in host-only expansion still separately materializes 227
  table tokens when explicitly requested.

## Regression contract

The new test validates the entire 211-row source manifest and all 211
native32 arena name pointers, the original 191 class roots, CWorld/DT_World,
CKeypad/DTKeypad, the one intentional DT_WORLD server spelling difference,
wrong-but-valid pointer swaps, null name refusal, and both prior default
224-table and opt-in host-only 227-table recursion.

The dedicated Linux GCC/Clang, sanitizer and Win32 MSVC workflow also
reruns Phase1783's **real original 164 ServerClass SendTable/RecvTable pairs**
and Phase1790's 227-table owned arena. This source identity fix must be
validated against the earlier tests, not only a standalone new fixture.

Read-only source auditor:
research/tools/audit_sin_original_static_table_names_phase1791.py.
It composes the prior Phase1696 PE32 verification, 211-row SHA-locked source
manifest, 191 source class-table links, original 214/211/1110 counts and
fake-manifest rejection.

## Runtime boundaries

The new +0x0C fields are 32-bit **arena tokens**, not Windows pointers.
This does not implement native class creator functions, original RecvProp
callbacks, true dynamic table ownership, native allocator/destructor ABI,
real bitstream decode, engine startup or VClient011.slot5 publication.
Windows gameplay, Android and Quest 3 execution remain unverified.

### Public reproduction

    python3 research/tools/audit_sin_original_static_table_names_phase1791.py --self-test --manifest research/manifests/original_client_static_recvtable_names_phase1791.csv --catalog research/manifests/original_client_class_catalog_phase1696.tsv
    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_static_table_names_phase1791.cpp -o /tmp/sin-phase1791
    /tmp/sin-phase1791 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_client_static_recvtable_names_phase1791.csv

Owner-only read-only original verification:

    python3 research/tools/audit_sin_original_static_table_names_phase1791.py --client /private/client.dll --manifest research/manifests/original_client_static_recvtable_names_phase1791.csv --catalog research/manifests/original_client_class_catalog_phase1696.tsv
