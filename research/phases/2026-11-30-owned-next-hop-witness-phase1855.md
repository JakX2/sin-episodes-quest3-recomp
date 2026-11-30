# Phase1855: Source owner-good second-hop private property capture, gated by exact Phase1853 live evidence

## Owner verified checkpoint

The **original SiN Episodes Windows game successfully ran Phase1853 without owner-visible crashes**, PID **6472**, transcript `Phase1853-Owner-Trace-20261130-195546.txt` recorded 2026-11-30 **19:55:46–19:58:49** local. Exact real-game source-authenticated proxy SHA `7c9b0f6bb0baec794823731bff33fa9824e71295`, PR #1870, all six original-free CI workflows succeeded. This is the latest **GAMEPLAY-TESTED** checkpoint.

Client and server original `Init` methods returned true, and Source engine continued to receive the **191 independently compiled client and 164 server owned class nodes** backed by original active `RecvTable`/`SendTable` pointers. Server's original 164 static class IDs were synchronized. Previous privately owned metadata remained stable: root 939 client + 858 server property records; immediate auxiliary 29 client tables/696 children, 28 server tables/681 children; 11 server first-hop array descriptor candidates. No full independent game code path exists.

The Phase1853 **NEW guarded second-hop fixed header-only survey** confirmed:

| Raw properties on second-hop external links | Client | Server |
|---|---:|---:|
| Raw table pointer occurrences | 4 | 4 |
| Distinct valid table headers | **4** | **4** |
| Rejected table headers | 0 | 0 |
| Declared second-hop child slots | **145** | **144** |
| Distinct valid extra array candidate descriptors | 0 | **2** |
| Rejected array candidate descriptors | 0 | 0 |

All 289 children are **ONLY DECLARED** by validated 20-byte Source table headers, **NOT YET privately copied from the original game**. Including root and first-hop copies gives 3174 owned property records; adding the declared second-hop slots yields 3463 modeled slots, not a fully known Source table graph or decompiled game. Four+four external raw table references are each unique on this source build, while 2 server arrays are unique. There is no evidence this covers all nested levels or executable callback paths.

## Real contribution

Phase1854 PR #1871 built an original-free synthetic-tested `sin_phase1854::BuildClient/BuildServer` primitive to shallowly copy second-hop `RecvProp60`/`SendProp76` records and their property names into a **separate native owned image**, alongside Source table 20B headers with relocated name/property-array pointer fields, private deduplicated source provenance, and extra raw external array descriptor copies. It is not game-facing and does not execute callbacks or publish Source network graphs.

**Phase1855 now integrates the independent builder as a guarded, private source-authenticated witness in `pc/windows_x86_proxy/src/init_witness_phase1828.c`** after the already owner-verified Phase1853 read-only header survey and Phase1852 pointer census, and only if **all exact owner-observed source cardinalities match**:
- four raw table links, four distinct valid headers, zero rejects and **145 client / 144 server declared property slots**;
- zero client / two server raw external array candidate links, exactly that many distinct valid descriptors, zero rejects;
- no external pointer links in the first-level array descriptor candidate section;
- the original `Init` authenticated state, validated private root and immediate auxiliary images, original SHA and named Source ABI object gates inherited from Phase1846–1853.

The private new data containers live in static BSS: `g_private_client_second_props` and `g_private_server_second_props`. All original memory reads go through the prior `VirtualQuery`-guarded injected `sin_phase1839_read_original` callback. The builder caps 256 distinct table targets, **at most 256 records per table**, 2048 aggregate records, and 256 extra array candidate records. Each child name is independently copied with bounded reads, and each shallow table header's name/child-array pointer is relocated into new private BSS; raw original callback, serializer, deeper table and C++ vptr values are **unmodified borrowed words**. No engine function, network serializer, entity creator or any original DLL data is replaced, and no commercial executable bytes/names/addresses are logged.

**On successful private copying**, native emit only integer counters:
```text
role=client phase=client-own-second-props-ready detail=1
role=client phase=client-own-second-props-tables detail=4
role=client phase=client-own-second-props-children detail=145
role=client phase=client-own-second-props-arrays detail=0
role=server phase=server-own-second-props-ready detail=1
role=server phase=server-own-second-props-tables detail=4
role=server phase=server-own-second-props-children detail=144
role=server phase=server-own-second-props-arrays detail=2
```
The owner launcher prints concise `ORIGINAL_CLIENT_PRIVATE_SECOND_HOP_PROPS_CAPTURED` and `ORIGINAL_SERVER_PRIVATE_SECOND_HOP_PROPS_CAPTURED` summary records, both **without data pointers or names**. If the owner shape does not match, native logs a nonfatal `*-own-second-props-skipped`; if any previously validated pointer reads/copy/name verification fail, it emits a nonfatal `*-own-second-props-rejected`. In either case the original game keeps its original networking and all earlier owner-verified first-level private captures, class-node handoff and server ID mirror. Explicitly reset the private second-hop images on source rearming.

## Exact synthetic tests and safety audits

The original-free full 939 client / 858 server root fixture in `test_owned_network_properties_phase1846.cpp` now synthesizes **four client second-hop Source tables with [36,36,36,37] children (145 RecvProp60 records)**, four server tables with **[36,36,36,36] children (144 SendProp76 records)** and **two** external server array candidate descriptors. The tests verify independent table/name/prop-copy ownership, Source name relocation and unchanged fake game memory. They additionally poison the last client child name and last server child property type, demanding fail-closed unready private images and no engine-network publication. Previous Phase1854 tests also validate dedup, malformed count, unreadable/invalid pointer, corrupt private input image and server polymorphic vptr handling.

Native MSVC x86 fake Source slot5/slot10 tests verify that **zero-link synthetic test-host contexts SKIP** the exact owner-authenticated second-hop copy rather than trying to read absent original nodes. All code is independently compiled in the normal Windows native DLL build, so this validates production source wiring even without a commercial original game in CI. Both Linux and Windows CI also run strict Phase1855 source audits of the exact 4+4/145+144/2 gate, original-free test fixtures, bounds, no unsafe raw pointer publication and owner launcher aggregate counters.

## Remaining critical blockers

**This is still not a full recompilation**: copied second-hop properties remain private images; none are used by Source to perform network precalculation/serialization. The original source game still supplies creator callbacks and AI/weapon/movement systems. The next steps, after a successful authentic-game Phase1855 run, are (a) classify raw nested/array fields inside the 145+144 newly cloned child descriptors for deeper targets; (b) use newly accessible owner-private full PE32 `client.dll`/`server.dll` from authenticated Drive to implement **actual** independently compiled gameplay functions and carefully reconstruct callback ABI behavior; (c) only hand Source independently relocated networking graphs after full semantics and original-free parity tests. Quest 3/Android gameplay still requires native porting beyond DLL metadata.
