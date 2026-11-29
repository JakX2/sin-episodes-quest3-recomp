# Phase 1785: original 28-byte animation-overlay helper, safe host proxy plans

## Source provenance and exact scope

This phase builds on the verified original 2006 PE32 evidence in [Phase 1784](2026-11-29-original-anim-overlay-complete-graph-phase1784.md) and Phase 1699's original two specialized proxy arithmetic paths. No new claim of owner-original DLL disassembly is made here, and **no original game bytes** are committed.

Original `client.dll` SHA-256: `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

- The original `DT_OverlayVars` property builder at `0x240C3670` passes 15 items, stride `0x20`, and parent offset `0x7A4`.
- Its SHA-pinned 621-byte dynamic builder at `0x241271B0` allocates a separate **28-byte auxiliary context** (original `PUSH 0x1C` witness at `0x24127231`), in addition to the 16 x 60-byte generated RecvProps and two 20-byte dynamic table headers.
- Previously authenticated callbacks `0x24127180` (first item, helper callback `+0`) and `0x24127150` (remaining 14, helper callback `+4`) read the helper 32-byte stride at `+0x10` and the parent-container field offset at `+0x14`. The source RecvProp index resides at `+0x30`. Existing `original_client_overlay_proxy_offset.hpp` implements bounded host arithmetic, not native callback invocation.
- The other bytes in the original 28B helper, original callback target signatures and original allocator/destructor ownership remain unresolved. **Zeroes in the new host image are fixture defaults, not claimed original byte values.**

## New code

`include/sin_compat/original_client_overlay_aux_context_phase1785.hpp` defines a **move-only, 28-byte test-owned auxiliary image** and typed source proxy plans.

- It refuses nonzero function-address-like helper words at `+0/+4`, invalid stride, invalid parent offset, invalid layer index, truncated parent memory, 32-bit arithmetic overflow, and 32-byte destination-span overflow. It never forms or invokes a native function pointer.
- It selects the source-observed **first** callback slot `+0` for element 0 and **later** callback slot `+4` for elements 1–14, returning inert callback identities only.
- `TryPlanAll` computes all 15 plans transactionally, preserving caller output if any candidate fails.
- Context move transfers exclusive host ownership, reset invalidates all subsequent planning, and fresh construction rebuilds deterministic plans. This is deliberately host policy, **not an inferred native destructor**.

## Regression coverage and integration

`tests/test_original_client_overlay_aux_context_phase1785.cpp` checks all fifteen indexed offsets and callback selections, 28B helper image fields, wrong helper fields, unexpected function pointers, truncated parent field, missing last byte of the final destination layer, too-large 32-bit base offset, invalid index 15, transactional refusal, move, reset, and reconstruction.

The **actual Phase 1784 graph integration test** is also updated. It uses the original 191-class catalog, projected 227-table / 1,818-RecvProp graph, and all fifteen `DT_Animationlayer` type-5 edges to exercise the newly bounded proxy-plan model before indexed registration and teardown. It explicitly invalidates the auxiliary model at teardown, then recreates it with the existing free-index reuse test.

`pc/independent_slot0/CMakeLists.txt` registers a native C++17 test. Dedicated GitHub Actions cover GCC, Clang, AddressSanitizer/UndefinedBehaviorSanitizer, inherited original-free Phase 1699 and 1784 regressions, and Windows MSVC Win32. **Exact-commit GitHub CI is pending until actually reported green.**

Local standalone regression already passed GCC optimized and Clang sanitizer builds against the unchanged Phase1699 arithmetic header.

## Boundary still closed

This is **not** a native Source 2006 `RecvProxy`, not a decoder for actual ClassInfo/network bitstreams and not a reconstruction of allocator/free ownership for the real 28B helper, 16 descriptors, or two dynamic tables. Original callbacks, 2006 engine heap, real `VClient011.slot5` and runtime networking remain blocked. No user-provided original DLL is packaged into this branch.

Next source-backed boundary: determine native helper setup, indirect callback signatures, and lifetime/free call sites from a privately authenticated original 2006 binary, then establish a Windows PE32 engine-facing module-loading/integration test without altering the no-network-publication gate.
