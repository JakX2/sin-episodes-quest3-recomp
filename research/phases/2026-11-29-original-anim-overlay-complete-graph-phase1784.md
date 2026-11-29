# Phase 1784: original specialized animation-overlay RecvTable graph

## The previous missing native type-5 child was not a generic array

The unchanged owner-provided **2006 SiN Episodes `client.dll`**, whole-file SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, already had one authenticated but intentionally unimplemented dynamic `DT_OverlayVars.m_AnimOverlay` source constructor. Phase1700's host-native32 image therefore preserved a NULL child pointer and reported **224 reachable RecvTables, 1796 RecvProps, 207 original type-5 slots, and one missing child**.

This phase inspects and whole-function SHA-pins the **actual original specialized callback** and its caller to recover the missing graph shape without guessing a modern SDK animation-layer structure.

| Original function | Source VA | Exact bytes | Whole SHA-256 |
| --- | --- | ---: | --- |
| `DT_OverlayVars` property builder | `0x240C3670` | **154** | `c8aa73df252fc0487e9ec0afdcca4e575f9518817195896beb2e2425f438a629` |
| Dynamic `m_AnimOverlay` RecvProp builder | `0x241271B0` | **621** | `a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6` |
| Original RecvProp default constructor | `0x241269E0` | 51 | `b28a98377d966179d7bac5a4e45e97c866715aec252cd1f13cd177cb931aa98d` |
| Original nested RecvProp builder | `0x24126B50` | 113 | `dfac126f022ba2ac878f7d708e52d341477fb4f251cce7b919266837afb5355f` |
| Original 20B dynamic RecvTable constructor | `0x24126D50` | 36 | `c6ebab665525b706f20c7c67603ec975f835084052ad0e3a0883029f54305697` |
| Dynamic item proxy callbacks | `0x24127150` / `0x24127180` | 44 / 46 | Both separately fully SHA-authenticated |

The original source parent pushes the **actual original child pointer `0x24337464`** (`DT_Animationlayer`, a five-property static table) into the nested RecvProp builder at `0x240C36B1`. Its source arguments then select **15 animation elements** (`PUSH 0x0F` at `0x240C36BB`), **0x20-byte element stride** (`PUSH 0x20` at `0x240C36C7`) and original parent member offset **0x7A4** (`PUSH 0x7A4` at `0x240C36C9`).

## Original nested graph topology

The full 621-byte builder at `0x241271B0`:

1. Calculates `15+1 = 16`, multiplies by native 60-byte RecvProp stride and calls original allocator for **960 bytes**. It initializes 16 descriptor slots with the actual 51-byte original default constructor.
2. Allocates a distinct **28-byte auxiliary context**. This context contains Source callbacks and native addresses that are **not implemented** by this phase.
3. Creates an original **one-property** nested length RecvTable using `lengthprop%d` and generated `_LPT_%s_%d` names. Its single primitive is native type 0.
4. Creates the first outer descriptor, `lengthproxy`, of native type **5**, referencing that one-property length table.
5. Generates **15 additional native type-5 descriptors** by copying the original `DT_Animationlayer` template, using the original 256-entry numeric-name pointer array at `0x242FB110`. Those fifteen descriptor names are **`000` through `014`**. The first uses source callback `0x24127180` at RecvProp +0x24; later items use `0x24127150` at +0x20. Both native callbacks are SHA-authenticated only, not executable in the host model.
6. Uses another 20-byte RecvTable ctor to assemble the **16-property outer dynamic table**, with a generated `_ST_%s_%d` table name. The original source explicitly passes count **16**, rather than assuming it from a generic SDK.
7. Copies the resulting original 60-byte parent property to `DT_OverlayVars`. The native source owner does not yet have a safe replacement allocation/destruction or callback ABI here.

The original static `DT_Animationlayer` has **five native RecvProps with source type sequence `0,1,1,1,0`**. The original 191-class-root preflight omitted that static table because its only source incoming path was the specialized overlay.

## Diagnostic graph integration

The new host-only `tests/test_original_client_special_overlay_graph_phase1784.cpp` uses the real, original-source **191 ClientClass catalog** and Phase1700 owned-token arena, not synthetic class names. It keeps all 224 original known source-order table tokens, then adds a test-only node for the authentic, previously unreachable static `DT_Animationlayer` table plus two **new dynamic** test-only table nodes for the 16-property overlay and 1-property length table. It resolves precisely the single source-authenticated NULL edge, without assigning fake original Win32 pointers.

Source-derived resulting diagnostics:

| Inventory | Previous incomplete walk | Source-shaped overlay-completed host model |
| --- | ---: | ---: |
| Reachable RecvTables | 224 | **227** |
| Source RecvProps | 1,796 | **1,818** |
| Type-5 nested RecvProps | 207 | **223** |
| Blocked special overlay child | 1 | **0, host metadata only** |

The test constructs the exact real 191-node class-head chain and verifies that Phase1773's bounded source-shaped collector sees all 227 tables. It passes the resulting table index list through Phase1776's 8-byte/16-bit indexed allocator, Phase1777's cycle-safe recursive teardown and free-chain reset, then repeats the whole host-only initialization on recycled indices.

**This is a graph completion projection within the source-authenticated metadata simulator, not evidence that the actual engine would register exactly 227 live tables or decode any game data.** The original allocator heap, auxiliary overlay context and native callbacks are still missing.

## Strict ABI and gameplay gate

Source implementation work for `0x24127150` and `0x24127180`, the auxiliary 28-byte context and nested length/data-table proxy conventions is required before the actual (2006) engine can safely use this graph. Real network bitstream decoding, entity creators, proxy lifetimes, engine-mutable pointers and class-ID registration also need integration.

The source-only native overlay projection must never turn `VClient011.slot5` or `ClientClass.recvTable` on. No playable Windows map or Android/Quest 3 session is established.

### Reproduce

Public original-free:
```sh
python3 research/tools/audit_sin_original_overlay_complete_graph_phase1784.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_special_overlay_graph_phase1784.cpp -o /tmp/sin-phase1784
/tmp/sin-phase1784 research/manifests/original_client_class_catalog_phase1696.tsv
```

Private read-only original function and instruction proof:
```sh
python3 research/tools/audit_sin_original_overlay_complete_graph_phase1784.py --client /private/client.dll
```
