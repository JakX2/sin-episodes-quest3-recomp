# Phase1846: private owned property descriptor images, before network publication

## Owner-good Phase1845 remains the baseline

Real Windows owner game (2026-11-30 PID 11980, ~3-minute successful gameplay, voluntary exit) confirmed both source-authenticated independently returned class registries, 191 client and 164 server nodes, plus the 164-ID mirror to original static ServerClass objects. Do not modify the proven Phase1845 class-list path while developing network data.

The original Source game still owns its 191 RecvTables, 164 SendTables, actual RecvProps/SendProps, callback functions, nested network graphs, entity constructors and wire serializers.

## Previously verified property metadata

- Client original 2006 PE32 Phase1700: 211 static RecvTables (191 class roots + 20 auxiliary roots), 1,110 static RecvProp slots; 939 are on the 191 class roots. All 1,110 original type DWORDs at RecvProp offset +4 and 60-byte original RecvProp stride are captured as source-verified metadata in `include/sin_compat/original_client_native32_recvtable_manifest.hpp`.
- Phase1846 makes a compact native catalog of exactly the first **939** source types. The source self-audit requires it match the **exact ordered prefix** of the established 1,110-type catalog, with expected type distribution: 339 type0, 238 type1, 136 type2, 12 type3, 12 type4, 202 type5.
- Server Phase1783: the 164 class SendTable roots have 858 declared top-level properties in known exact class order. Original SendProp ABI size is **76 bytes**. The project does not yet have a source-verified ordered SendProp type manifest, so server copied descriptors validate only a runtime type in 0..5 and bounded, nonempty printable property names. Server type reconstruction and source parity remain future work.

## New runtime-safe phase

Phase1846 introduces a separately disabled-by-default `SIN_PC_COPY_OWN_NETWORK_PROPERTIES` option, exposed by `-CaptureOwnedNetworkProperties`.

When enabled, the original SHA-authenticated proxy's own independently compiled `GetAllClasses` or `GetAllServerClasses` getter can:

1. Finish Phase1839 ordered 191/164 class snapshots, Phase1841 private descriptors and Phase1842 private root headers.
2. Walk ALL 191 client class root RecvTables or ALL 164 server class SendTables in their original linked-list order, verifying root names, property counts and SHA-pinned source order.
3. Read each of **939 client 60-byte RecvProp** or **858 server 76-byte SendProp** records from the original DLL's already loaded memory through bounded read-only `VirtualQuery` checked access.
4. Copy each record to *stable private proxy-owned memory*. Relocate only the property-name word at offset +0 to an independently allocated name buffer (64-byte limit), verify m_RecvType/m_SendType DWORD at +4 in 0..5, and verify all 939 client enum values against Phase1700.
5. Reject the entire image on first invalid source class/root, truncated or nonprinting name, invalid enum, unreadable memory, bad source name-order hash or 32-bit pointer overflow. No source bytes/names/pointers are printed or exported; only a count/status witness is logged.
6. Mark the private own copy ready **without assigning it to the real engine**. All other fields, including original callback/proxy function pointers, offsets, nested DataTables, derived child tables and other byte-level runtime state, remain copied from the original DLL. This does **not** make them independent or safe to publish.

Native owner witnesses for an optional future test:

```text
ORIGINAL_CLIENT_OWN_PROP_DESCRIPTORS_CAPTURED: ... descriptors=939 own_property_names=939
ORIGINAL_SERVER_OWN_PROP_DESCRIPTORS_CAPTURED: ... descriptors=858 own_property_names=858
```

These **private only** markers, even combined with 191/164 engine class lists, are not proof that the engine is using the copy, that network payloads are reconstructed, or that Android gameplay can run without the original.

## Synthetic CI, never proprietary bytes

Linux GCC -std=c++17 strict and native Windows MSVC Win32 tests fabricate complete 191/164 Source class lists, 20B table roots and 939/858 root properties, then validate full bounded copies, name relocation, catalog types, unchanged original fake memory and bad-type/bad-name/bad-pointer/unreadable/relocation negative cases. A native x86 getter integration test also exercises actual compiled proxy slot5/slot10 calling private capture, with zero original DLLs loaded.

The Windows owner launcher and hybrid stager pass `-CaptureOwnedNetworkProperties` only with Phase1842 prerequisites; the proven Phase1845 publication/mirror mode stays independent. The synthetic packaging workflow includes the new test binary and source audit.

## Next steps

If the private descriptor copying succeeds in an original-game owner run, the next engineering problem is identifying, representing and safely relocating all prop-internal callback function pointers, DataTable edges, runtime proxy functions, generated nested arrays, auxiliary Send/RecvTables and derived/prediction data. Only a **fully reconstructed validated graph** can be tested as a separately opted-in engine-facing SendTable/RecvTable replacement. Do not publish these shallow images.
