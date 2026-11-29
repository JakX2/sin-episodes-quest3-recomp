# Phase 1790: source-backed 17-reference AnimOverlay graph in a real host native32 arena

## Why another overlay graph phase was necessary

Phase1784 completed the specialized animation-overlay graph in manually staged `HostRecvTable` nodes. Phase1789 authenticated five direct original allocation requests and all 16 generated **outer** descriptor aliases to the same 28-byte context. Neither placed the specialized table nodes and shared context in Phase1700's *actual test-owned native32 RecvProp/RecvTable arena*. Consequently, `Image::WalkFromClientClassRoots()` still correctly refused its unresolved original `DT_OverlayVars.m_AnimOverlay` child.

A further source-backed reference was previously unrepresented in the outer-only alias model: **the separate 60B length RecvProp**, at original `0x241272E9`, also stores the SAME 28B helper at native `RecvProp+0x14`.

Thus the original alias topology is **16 generated outer properties + 1 separately allocated length property = 17 non-owning references to ONE 28-byte allocation**. The previously reported five direct requests (960, 28, 60, 20, 20 bytes) and 1,088-byte subtotal remain correct.

## Unchanged owner-original binary evidence

SHA-256 of unchanged 2006 PE32 `client.dll`: `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

`research/tools/audit_sin_original_overlay_native32_image_phase1790.py` composes Phase1789's original full-file, original 621B builder, allocator-clone and five direct-call checks. It independently checks 19 exact original source opcode windows including:

| Source instruction | Source behavior |
| --- | --- |
| `0x241272E9` | `[ebx+0x14] = ebp`, separate length property's helper reference |
| `0x24127344` | `[eax+0x14] = ebp`, generated outer property zero's helper reference |
| `0x2412738D` | `[eax] = ebp`, 15 numbered outer properties, where eax points at the per-property `+0x14` field |
| `0x24127394` | First numbered layer's datatable proxy source pointer `0x24127180` |
| `0x2412739D` | Remaining fourteen layer variable-proxy source pointer `0x24127150` |
| `0x241273AC` | Next generated native property, stride `0x3C` (60B) |
| `0x240C36BB/C7/C9` | Original 15 items, 32B stride, object member `+0x7A4` |

These windows and the complete 621-byte source function SHA were checked **locally against the original binary**. No original DLL, executable bytes or protected game assets were committed.

## New host-owned PE32-layout materialization

`include/sin_compat/original_client_overlay_native32_image_phase1790.hpp` adds a **transactional, opt-in** `TryAttach` method compatible with Phase1700's `Arena` API, using only fake 32-bit arena tokens:

1. Verify the source `DT_OverlayVars` property is native type 5 with NULL child, and the original `DT_Animationlayer` static table contains the five authenticated native types `0,1,1,1,0`.
2. Copy the owned arena first; reserve the same **five source direct byte counts** (960, 28, 60, 20, 20) without calling the original allocator.
3. Populate a 28-byte auxiliary image with **only** the authenticated scalar members `+0x10=32`, `+0x14=0x7A4`, `+0x18=15`. All original executable source callback positions `+0,+4,+8,+12` are zeroed as **host safety policy**, not claimed original native values.
4. Write the one primitive length property and its 20-byte child table, then the 16-property outer dynamic table with `lengthproxy` and exact numbered `000..014` source labels. All 17 property descriptors refer to **one** helper token at native `RecvProp+0x14`. All source callback slots `+32/+36` are zeroed.
5. Connect only the previously unresolved parent `RecvProp+0x28` to the new host overlay table, leaving its source-authenticated member offset `+44=0`.
6. Validate the entire new structure before committing the copied arena. Invalid source pointers, malformed table types/counts, bad helper aliases and failed allocations leave the original image unchanged.

The two generated table names are now **source-derived formatted strings**, `_LPT_m_AnimOverlay_15` and `_ST_m_AnimOverlay_15`, using the actual original format constants, caller-supplied `m_AnimOverlay`, and count 15. The separate length property's source-derived name is `lengthprop15`. The model stores them in owned arena memory and does not claim to implement the original formatter's heap allocator or string teardown.

The original legacy `Image::Build()` is **unchanged** and continues to fail closed at the special child. Phase1790 calls its previous source-authenticated `WalkFromClientClassRoots()` first and confirms the old **224 tables, 1,796 properties, 207 type5 edges, one unresolved child**.

## Actual owned-token traversal and engine registry lifecycle

The new separately guarded `TryWalk` walks **real 32-bit arena tokens**, using exactly the 191 source class RecvTable roots, all 211 source static table identities, the fourteen existing generic dynamic table identities, and the two new special dynamic table identities. It validates every new descriptor, destination, type and bounds, never executes callbacks, and returns a transactional report.

The resulting host-only projection is:

| Property | Host-authenticated result |
| --- | ---: |
| Original client roots | 191 |
| Reachable RecvTables | **227** |
| RecvProps | **1,818** |
| Native type-5 edges | **223** |
| Special overlay outer RecvProps | 16 |
| Shared auxiliary context references | **17** |
| Distinct shared 28B auxiliary allocations | **1** |

`tests/test_original_client_overlay_native32_image_phase1790.cpp` uses that *actual arena traversal order* to populate the existing original Phase1773 engine class collector, Phase1776 8-byte indexed allocator and Phase1777 teardown. It checks all 227 table initializations, full 227-table cleanup, free-chain reset, 16-bit index reuse and malformed-source refusal. It also checks that a second attach cannot allocate a second helper, and that corrupting a helper alias, child table pointer, source callback slot or numbered element index causes refusal without publishing any pointer.

Linux GCC, Clang, sanitizer and Windows MSVC Win32 tests are added. **Do not report exact-commit CI as green until GitHub completes it.** The SHA and 19 instruction windows were directly verified locally against the unchanged private binary.

## Three further allocations through original formatting wrappers

The earlier Phase1789 subtotal of **1,088 bytes** refers to the **five
direct `CALL 0x2416FCF0` sites inside the 621-byte overlay builder**.
A source-level call graph now proves **three additional indirect** calls
through `0x24127060` and `0x24127080`, both using the native formatting
routine `0x24126FF0`. That routine allocates exactly the output string
length plus its NUL terminator using the same `0x2416FCF0` allocator.
This changes the complete *authenticated immediate builder call-chain*
minimum to **eight allocations and 1,144 bytes**, not counting allocator
metadata or indirect effects of other constructors. In particular:

| Source wrapper and callsite | Source format | Formatted result | Requested bytes |
| --- | --- | --- | ---: |
| `0x24127060` via `0x241272B4` | `lengthprop%d` | `lengthprop15` | 13 |
| `0x24127080` via `0x241272EC` | `_LPT_%s_%d` | `_LPT_m_AnimOverlay_15` | 22 |
| `0x24127080` via `0x241273DC` | `_ST_%s_%d` | `_ST_m_AnimOverlay_15` | 21 |

Whole-function SHA-256 source gates: `0x24126FF0` 104 bytes,
`a861162940542f67ca44f0f455ede3e948af53f9ee6f3ddd101612f5ddbd7e03`;
`0x24127060` 19 bytes,
`43aaa1ea916d4e4e165ffb64a1e2117338caffa88e4ddbfad9cec5bd3b14acad`;
`0x24127080` 19 bytes,
`a156a5c1853bc7d1b42ced7ae6642b19d83c87bd7fb4a8261fe0d928a7951d17`.
The original four format/input strings were inspected in the unchanged
owner PE32 `.rdata` and pinned by the updated read-only auditor. Native
lifetime and teardown of the strings remain unproven.

## Original one-time constructor guard (source/host distinction)

The unchanged source parent `0x240C3670` checks original global
`0x24337460` bit 0 at `0x240C3673`, skips the expensive builder on
a subsequent call (`0x240C367C`), and **sets bit 0 before** invoking
the 621B special builder (`0x240C367E` precedes `0x240C36E1`).
Those four original instruction windows were directly verified against
the owner-provided PE32 and are now pinned by the Phase1790 auditor.

A native failure can therefore leave the source one-time guard set; the
original function does **not** retry merely because a later allocation
failed. Phase1790's `TryAttach`, by contrast, *intentionally* stages a
host-owned copy and leaves its arena unchanged when validation fails.
That is a defensive **host semantic difference**, not a claim to have
reproduced the exact original Windows static-initializer failure path.
There is no original 28B helper cleanup proof. The public model must
not infer that the one-time guard is also a destruction/liveness flag.

## Runtime boundary unchanged

This is *not* an actual engine-recognized native RecvTable, an installed callback, a 2006 DLL heap allocation, a live network decoder, or a reconstructed native lifetime/destructor. All pointer values in the host arena are owned **tokens**, including source class nodes and dynamic tables. Original allocator ownership, 353B animation gameplay effects, real class-ID registration, runtime `VClient011.slot5` and actual Windows map startup remain blocked.

Android and Quest 3 are downstream of stable original-game behavior. This is a more concrete metadata reconstruction, not playable execution.

### Public reproduction

```sh
python3 research/tools/audit_sin_original_overlay_native32_image_phase1790.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_overlay_native32_image_phase1790.cpp -o /tmp/sin-phase1790
/tmp/sin-phase1790 research/manifests/original_client_class_catalog_phase1696.tsv
```

### Private read-only source audit

```sh
python3 research/tools/audit_sin_original_overlay_native32_image_phase1790.py --client /private/client.dll
```
