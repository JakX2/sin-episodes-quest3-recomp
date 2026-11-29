# Phase 1794: recover 14 original generic generated RecvTable +0x0C names

## A remaining real 2006 PE32 table-name ABI omission

Phase1791 populated original static RecvTable+0x0C name pointers for all 211
static tables. Phase1790 populated the two specialized dynamic overlay
tables with source-derived formatted names. But Phase1700's host-native32
Image::Build() still omitted the name field for **all fourteen generic
dynamically generated RecvTables**, leaving native child table +0x0C NULL.

The engine's RecvTable layout has this pointer at +0x0C on static
objects, generic generated arrays and specialized overlay tables alike.
A completed **227-table** graph without all 227 table names is not a
complete native source metadata graph, even when its types and child
edges are otherwise accurate.

## Actual owner-original source proof

The untouched original 2006 client.dll, SHA-256:

6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

contains an exact **351-byte** generic nested-array builder at PE32
VA 0x24126E90, whole-method SHA-256:

c6c8d8af7d77994a6ff4292d9a432172bad6e9a3d72d29b6ec8284c3a3eac0db

Original disassembly, verified against the private owner file, shows:

| Source original VA | Authenticated 2006 behavior |
| --- | --- |
| 0x24126F4C | Push original caller-supplied outer property name pointer |
| 0x24126F4D | Push format literal `"%s"` from original .rdata at 0x24283F88 |
| 0x24126F52 | Call 19-byte formatter wrapper at 0x24127060 |
| 0x24126F57 | Store newly allocated string in outer RecvProp template |
| 0x24126FA3 | Reload the original caller-supplied name argument |
| 0x24126FAB | Allocate one 20-byte generic child RecvTable |
| 0x24126FBD / 0x24126FBF | Store generated property array pointer / count at +0 / +4 |
| 0x24126FC2 / 0x24126FC5 | Store zero at +8 and the **original caller name pointer at +0x0C** |
| 0x24126FC8 / 0x24126FCB | Clear native header flags +16 / +17 |

The original 19-byte formatter wrapper at 0x24127060 has SHA-256
43aaa1ea916d4e4e165ffb64a1e2117338caffa88e4ddbfad9cec5bd3b14acad.
It uses the original heap formatter at 0x24126FF0.

**The distinction is important:** the child table name field uses the
original pointer passed by the caller. It does NOT use the cloned
formatted heap string. That cloned string is assigned to the OUTER
RecvProp's name. Consequently the original generic child table name
equals the original outer property name, not `_ST_<name>_<count>`.
Those `_ST_/`_LPT_` generated names belong to the separate
specialized overlay builder at 0x241271B0.

The complete original .text direct CALL scan finds **exactly fourteen**
calls to 0x24126E90, matching the original eleven class array shapes
and three auxiliary array shapes in Phases1697/1699.

### Exact fourteen original names, source order

| Index | Source owner table | Source generic table name | Native element count |
| ---: | --- | --- | ---: |
| 0 | CPlayerResource | `m_iPing` | 33 |
| 1 | CPlayerResource | `m_iScore` | 33 |
| 2 | CPlayerResource | `m_iDeaths` | 33 |
| 3 | CPlayerResource | `m_bConnected` | 33 |
| 4 | CPlayerResource | `m_iTeam` | 33 |
| 5 | CPlayerResource | `m_bAlive` | 33 |
| 6 | CPlayerResource | `m_iHealth` | 33 |
| 7 | CBreakableSurface | `m_RawPanelBitVec` | 256 |
| 8 | CBaseFlex | `m_flexWeight` | 64 |
| 9 | CBaseAnimating | `m_flPoseParameter` | 24 |
| 10 | CBaseAnimating | `m_flEncodedController` | 4 |
| 11 | DT_BCCLocalPlayerExclusive | `m_hMyWeapons` | 48 |
| 12 | DT_Local | `m_chAreaBits` | 32 |
| 13 | DT_LocalPlayerExclusive | `m_iAmmo` | 32 |

The original Phase1704 1,110-property source manifest was independently
cross-joined against all fourteen parent type-5 slots. **14/14 exactly
match** their original outer property labels, table ordinals and slot
positions. The fourteen generic tables contain **691 generated RecvProps**.

### Original direct and indirect allocation request minimum

The generic builder makes two direct heap allocations per successful
original invocation: count x 60-byte generated RecvProps and a 20-byte
RecvTable. Across 14 source callers this is **28 direct allocation
requests**, 691 x 60 + 14 x 20 = **41,740 requested bytes**.

A further single formatting call per source invocation allocates a
separate NUL-terminated outer property name. The fourteen original
names sum to **171 bytes including terminators**, so the authenticated
minimum original generic builder call-chain is **42 allocation
requests requesting 41,911 bytes**, excluding allocator metadata and
side effects from the original RecvProp template constructor or game
startup. This corrects the incorrect assumption that only the property
array and child header are allocated. It does **not** establish how
or whether the generated objects are freed at shutdown.

The original 2006 generated numerical element names are pointers into
a shared 256-string `000..255` pointer table; the host arena currently
copies those names for safety rather than reproducing original native
string-pointer ownership. This distinction remains explicit.

## Actual host native32 correction, not just another metadata fixture

In `include/sin_compat/original_client_native32_recvtable_image.hpp`
the Phase1700 generic dynamic construction now writes an **owned host
string token at RecvTable+0x0C** for every one of the fourteen
source-authenticated original outer property names. No pointers into
the original PE32 .rdata or source heap are retained in the host.

Two independent source-identity gates now check these names:

1. Phase1700's **default 224-table incomplete rooted walk**, via
   `AuditVisitedSourceTable()`, refuses a missing or wrong-but-valid
   generic child table name, even though its one specialized overlay
   child remains deliberately NULL and networking remains disabled.
2. Phase1793's **opt-in full 227-table strict source walk**, via
   `TryValidateAllSourceTables()`, checks every generic table name
   alongside 211 source static table identities, the two overlay
   names, 1,110 original static property names and original array
   types/counts/offsets.

The test `tests/test_original_client_generated_recvtable_names_phase1794.cpp`
loads both original 191-class and 1,110 property-name manifests and
verifies the fourteen native +0x0C strings, all fourteen parent
type-5 property names and their child pointer relationships, the exact
691 element total, unchanged 224-table default refusal, and complete
227/1818/223 source graph when the specialized overlay is attached.

It then exercises **43 wrong-but-owned-pointer/name mutation
refusals**: fourteen other genuine names substituted into generic
table fields in the default incomplete walk, fourteen name swaps
and fourteen NULL substitutions in the strict completed walk, plus
one corrupted original outer RecvProp name. Every refusal preserves
the already successful strict `Walk` registration order.

The read-only source auditor
`research/tools/audit_sin_original_generic_table_names_phase1794.py`
authenticates whole original DLL SHA, complete 351-byte generic
function SHA, original formatter, exact x86 name/header writes,
literal `"%s"`, first original named caller, and the full set of
fourteen original relative CALL sites. Public CI uses only the
original-free source manifest and counterfeit-original refusal.

## Limits

All names and pointers in this implementation are **host-owned
32-bit arena tokens**. This patch does not expose a live 2006 engine
RecvTable pointer, install any source RecvProxy, reproduce heap
destructors or network ClassInfo packets, or execute original game
code. VClient011.slot5, game startup, Windows gameplay, Android
and Quest 3 remain disabled.

### Public reproduction

    python3 research/tools/audit_sin_original_generic_table_names_phase1794.py --self-test
    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_generated_recvtable_names_phase1794.cpp -o /tmp/sin-phase1794
    /tmp/sin-phase1794 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_client_static_recvprops_phase1704.csv

### Owner-private original DLL audit

    python3 research/tools/audit_sin_original_generic_table_names_phase1794.py --client /private/client.dll
