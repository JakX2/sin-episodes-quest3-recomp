# Phase 1782: source-derived original server ClassIDs and 164-class join

## Major correction: original server classes are name-sorted

The unchanged owner-original SiN Episodes **2006 PE32 `server.dll`**, SHA-256 `568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`, contains a complete **149-byte** native `ServerClass` registration constructor at `0x22001290` (full method SHA-256 `d4aa45a01871ebd99105e2cd9570d37d81198ee6a9faa31d1ad78f040ac192da`).

Contrary to a simple prepend assumption for the client's `ClientClass` chain, the **server constructor performs sorted insertion**:

- Original static class object: network name at **+0**, `SendTable*` at **+4**, linked-list next at **+8**, class ID at **+0x0C**, initialization word **+0x10**.
- It initially writes the name and table, initializes **+0x10 to 0xFFFF**, then reads current global head at **`0x22589050`**.
- For nonempty lists, it calls the complete **67-byte** original case-insensitive comparison routine `0x223A5574` (SHA-256 `d108c0f0291d63e422757a9255fa568f383a772601ba2a66a6f2b79ca9fe7f29`) and inserts the new class in **ascending name order**. Its original ASCII fallback is at `0x223A8410`; configured locale behavior is not executed in this host implementation.
- Both original `ServerClass` constructor name-comparison CALLs are authenticated at `0x220012CC` and `0x220012F8`.

The exact original server MSVC CRT array starts at **`0x224D6004`**, has **2,516 nonnull pointers** followed by a zero terminator, and hashes to `044ad6363b5485bfaf54fa98b541cc815df697d673f5f30ddfcd79f3242af314`.

**All 164 source-proven static registration functions** (complete 21-byte methods) appear exactly once in this CRT array. An independent whole-`.text` rel32 CALL scan finds **exactly 164 direct calls** to `0x22001290`, all from those authenticated registrars. Their original source metadata canonical hash exactly matches the existing Phase inventory `5f23f4f707c8c024fb2cc489b92b97d217e3227d793d192f2f1e407d3d9e6d5e`.

## Original engine assigns IDs in server linked-list order

The unchanged original **`engine.dll`** (SHA-256 `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`) contains the complete **111-byte `CGameServer::AssignClassIds`** method at **`0x201534E0`** (SHA-256 `51c6e11312b74b03284d87adda44f564aa4ef7c48171147ed29a5ae432b9466b`). Its first vtable call at **+0x28** obtains the server's class-list head.

The method counts entries by following source **next+8**, checks the maximum count against **512**, calculates the network class-ID bit count (for 164 entries, **8 bits**), and iterates from the head, assigning **0,1,2,...** to the source `ServerClass+0x0C` field. The original source getter `0x221E7C30` is a six-byte direct load of the global linked-list head.

**Therefore, for the 164 directly registered original network classes, the stable ASCII-casefolded ascending source name order is the derived network ID order.** The list order is **not** original CRT registration order, and it is not the 191-node client-list order.

The original 283-byte engine client-side matcher in Phase1781 takes these server IDs and, on matching name/table, copies the server index into the client's `ClientClass+0x14`. This finally connects server IDs to the client class-list ABI.

## Source-derived 164-ID reference catalog

New immutable public metadata:

`research/manifests/original_server_source_class_ids_phase1782.csv`

Normalized LF SHA-256: `c8157a64bbf613d7b150ab5398f6585a9d6ef18db0d082e0a6032e4b14343503`.

It contains exactly 164 rows, IDs 0..163, case-preserving original server network class names. It includes **no executable bytes, original PE32 data segments or executable pointers**. Representative derived static IDs:

| Server class ID | Original network name |
| ---: | --- |
| 0 | `AR2Explosion` |
| 16 | `CBaseTempEntity` |
| 47 | `CGameRulesProxy` |
| 49 | `CHL2_Player` |
| 59 | `CNPC_EliteGrunt` |
| 152 | `CWeaponMelee` |
| 156 | `CWorld` |
| 163 | `SporeTrail` |

The previous source-only server inventory contained **164** original registrations but was alphabetical only to produce a deterministic report. Phase1782 establishes **why** that alphabetical order is the engine's actual static server list order, through the original 149-byte constructor and 111-byte class-ID assignment code.

## Cross-check against the client DLL

Independently verify the original **191 direct `ClientClass` registrations** from SHA-pinned `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

All **164** original statically registered server network class names match a client class name under original case-insensitive comparison. The client exposes **27 additional class names** with no corresponding server *static registrar*; those extra client classes must not be assigned invented IDs. They may reflect unused classes, compatibility classes or separate paths, but that cannot be concluded from name data alone.

The new host-only C++17 test `tests/test_original_server_client_class_id_join_phase1782.cpp` uses the real 164-ID CSV plus the genuine existing 191-class client catalog and full native32 RecvTable image. It passes the source-derived server order through Phase1781's matcher, checks the exact 164 assignments and 27 unassigned client-only records, and proves that permuting the server order changes IDs. For the SendTable name argument, it reuses client RecvTable labels as a **test fixture**, except `CWorld` where the actual original server spelling **`DT_WORLD`** is independently authenticated and casefolds correctly against client **`DT_World`**. This does **not** claim all 164 original server SendTable names have been recovered.

## What remains unproven

The 164-ID catalog is proven for the **164 CRT-authenticated static `ServerClass` registrations**. Source code inspection does not *absolutely exclude* additional dynamic registration paths under unusual startup conditions; a real owner-original class-info packet capture is needed to verify the exact runtime IDs and class-ID bits as transmitted.

This still does not implement a real SendTable/RecvTable pairing for all 164 classes, executable class creators, original network event decoding, entity lifetime, engine-class initialization, network bitstreams or a playable Windows client. No retail `VClient011.slot5` or `ClientClass.recvTable` is published. Android/Quest 3 gameplay remains unfinished.

## Verification

New original-free CI: CSV identity/count/source order, full client catalog name matching, source ClassID assignment test, Linux GCC/Clang, sanitizer and Windows MSVC Win32. The owner-private original audit is never run with commercial binaries in public CI.

Private read-only reproduction:

```sh
python3 research/tools/audit_sin_original_server_class_ids_phase1782.py \
  --server /private/server.dll \
  --engine /private/engine.dll \
  --client /private/client.dll \
  --catalog research/manifests/original_server_source_class_ids_phase1782.csv
```

Public original-free:
```sh
python3 research/tools/audit_sin_original_server_class_ids_phase1782.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_server_client_class_id_join_phase1782.cpp -o /tmp/sin-phase1782
/tmp/sin-phase1782 research/manifests/original_client_class_catalog_phase1696.tsv research/manifests/original_server_source_class_ids_phase1782.csv
```
