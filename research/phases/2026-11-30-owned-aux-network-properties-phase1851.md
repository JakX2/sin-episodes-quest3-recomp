# Phase1851: private one-level capture of original Source auxiliary network child properties

## Owner verified Phase1850 starting point

Original Windows SiN Episodes game test completed **without user-visible crashes** (PID 2800; `Phase1850-Owner-Trace-20261130-093147.txt`). Live SHA-authenticated native witnesses confirmed original client/server Init TRUE; 191 independently compiled client and 164 server classes returned to Source; 164 static original server IDs synchronized; private 939 client root RecvProps and 858 server root SendProps with owned names; original tables, callbacks and serializers remained BORROWED.

Phase1850 one-hop read-only Source table-header survey:

| First-hop raw pointer structure | Client | Server |
|---|---:|---:|
| Class-root external table pointer occurrences | 31 | 30 |
| Unique auxiliary table headers validated | **29** | **28** |
| Rejected table headers | **0** | **0** |
| Total table-declared *immediate* child property slots | **696** | **681** |
| Maximum one auxiliary table property count | 256 | 256 |
| Unique external array property descriptor candidates | 0 | **11** |
| Rejected array descriptor candidates | 0 | **0** |

These are byte-layout and pointer-word observations, not proof of semantically active Source serialization edges. The **11 server array pointer fields occur on root records whose raw property enum is not DPT_Array=4**; do not conclude they are active network arrays. Individual child property records were not captured before Phase1851.

**Pinned owner-good checkpoint:** Phase1850 PR #1867, SHA `d917066b232829fbc2f44928103b26f19b1e38f8`. Preserve it unchanged and build Phase1851 on a separate branch.

## New Phase1851 source-only implementation

`pc/windows_x86_proxy/src/owned_aux_network_props_phase1851.hpp` implements a first-level, guarded-read-only, deduplicated **PRIVATE** graph image.

- Inputs are SHA-gated earlier-stage client/server property root images, original source metadata and an injected bounded read-only callback (actual Windows production `sin_phase1839_read_original` is protected by `VirtualQuery` before `memcpy`).
- At most **256 distinct auxiliary table targets per role**, **256 direct property records per auxiliary table**, **2,048 direct auxiliary properties per role**, and **256 distinct external array candidate descriptors per role**. Exceeding any cap is a nonfatal private rejection.
- External table targets are deduplicated by private 32-bit process-local address keys. For each, the builder copies its exact original 20-byte RecvTable/SendTable ABI header, checks its property count and name, then directly reads each 60-byte RecvProp or polymorphic 76-byte SendProp. For each copied descriptor, only the property-name pointer is relocated to a newly allocated 64-byte ASCII name buffer in the proxy's stable static image. The copied 20-byte table header owns its name pointer and its copied immediate-property array pointer.
- External array candidate targets are also deduplicated. Their direct 60B/76B descriptor bytes and printable names are copied into a distinct privately owned array, without inferring active DPT_Array serialization.
- **No** callback function is executed; **no** child datatable is recursively traversed beyond the one level; **no** unknown pointer is returned to the engine. Copied C++ vptrs, original SendProp matching RecvProps, value/datatable/array-length proxy function pointers, table decoder/precalc pointers, nested children, entity constructors, and dynamic data remain original borrowed runtime addresses.
- All source reads use bounded 32-bit overflow-checked pointer arithmetic and a guarded read callback. Original source buffers, actual game network tables and code pages are never modified.
- Images live in static module storage, not on the Win32 1MB native stack. When the source record copy rejects, the image stays **not ready**, and Phase1850's successful private survey and Phase1848's complete original-root copy remain intact and observable; gameplay continues with its original tables.
- Private payload memory and source addresses are **not written to public logs**. Only a source-reconciled count marker is emitted if all tables, child properties and array candidates match Phase1850 one-hop source headers.

Expected owner-visible markers, only **after real-game owner confirmation**:

```text
ORIGINAL_CLIENT_PRIVATE_AUX_PROPS_CAPTURED: ... tables=29 child_properties=696 array_candidates=0
ORIGINAL_SERVER_PRIVATE_AUX_PROPS_CAPTURED: ... tables=28 child_properties=681 array_candidates=11
```

These counts would prove private read/clone operations at the first auxiliary child-property level, NOT independent functional networking. A negative marker `ORIGINAL_CLIENT/ SERVER_PRIVATE_AUX_PROPS_REJECTED` is safe and should be investigated as an auxiliary ABI or name-source issue, not as a gameplay crash.

## Original-free tests and release criteria

Linux strict GCC and Win32 MSVC x86 /W4 /WX both build the same private header as part of the production native proxies. The portable synthetic fixture creates a fake root network graph and direct auxiliary client/server tables, tests 2-to-1 dedup of table targets, one-level 3 client and 2 server child record copies, one external server array candidate, 20B/60B/76B ABI, byte-for-byte unchanged original source, owned table/property/array name pointer relocations, invalid client child variable names, invalid server child type enums, and guarded read failure. Native fake Source slot5/slot10 tests require new auxiliary copy success markers from the production source bridge. Strict audit forbids borrowed callback execution and any engine network publication.

**No proprietary client/server DLL bytes are checked into GitHub.** Do not ask the owner to run Phase1851 before both dedicated Windows and Linux jobs pass and the other original-free CI checks complete. Owner-good Phase1850 source and ZIP remain preserved.

## Remaining decompilation

After the first 696/681 child descriptors are successfully captured, the remaining work still includes the whole transitive nested table graph, cross-links, original Source proxy callbacks and calling conventions, runtime entity layout and live serializer/precalc parity, plus stand-alone client/server game behavior. Only after those can a separately opted-in engine-facing owned networking table replacement be considered. Independent Android/Quest 3 gameplay is not claimed by this Phase1851 work.
