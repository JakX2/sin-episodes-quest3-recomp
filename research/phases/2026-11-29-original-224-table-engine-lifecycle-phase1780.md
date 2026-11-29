# Phase 1780: real source class-root traversal meets reconstructed engine index lifecycle

## Why this integration matters

The previous phases established independent pieces: Phase1696's exact **191 static ClientClass registrations**, Phase1698's **211 static RecvTables**, Phase1700's host-owned 32-bit image and **224 engine-reachable tables**, and Phases1773–1777's engine class collector, 8-byte indexed registry, growth/unlink/free-chain operations and recursive teardown.

Those were previously tested in separate fixtures. This phase connects the **already original-authenticated 191-class receive graph** with the independently reconstructed original-engine **16-bit indexed registry**. It does **not** create new synthetic source tables or publish executable pointers.

## Source-authenticated inputs

- Original unchanged 2006 `client.dll` SHA-256: `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.
- Original unchanged 2006 `engine.dll` SHA-256: `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`.
- The original engine class-root gather at `0x20023BB0` walks `ClientClass::recvtable` at +0x0C and `ClientClass::next` at +0x10. The original source recursive table registrar `0x20085630` marks RecvTable byte +0x11, pushes it into the engine's index registry and visits nested type-5 RecvProps of 60-byte stride.
- Phase1700's source-attested roots traverse **224** unique RecvTable objects (210 of 211 original static tables plus 14 generated generic arrays) and **1,796** total property records. The one absent static table is `DT_Animationlayer` (source static ordinal 196, containing five properties), not a 192nd class root.
- All **207** original source type-5 descriptors are seen during that traversal, including exactly **one still unresolved** specialized `DT_OverlayVars.m_AnimOverlay` child.
- Phase1776's host allocator models the original native 8-byte indexed nodes, 16-bit list links, doubling/growth, detached slots and reset-driven free-head reuse, not retail memory ownership.
- Phase1777's guarded host teardown models original RecvTable processed-byte clearing and nested-table recursion, rejecting out-of-range child references before any mutation.

The source data is already pinned and independently audited in older phases. Phase1780 adds **cross-component host integration tests**; it does not claim another newly decompiled proprietary method.

## New integration test

`tests/test_original_client_engine_224_table_lifecycle_phase1780.cpp` uses the real original-source `original_client_class_catalog_phase1696.tsv`, `original_client_native32_recvtable_image.hpp`, Phase1776's `HostAllocatorList`, and Phase1777's `TryClearRegistered`.

1. Parse the actual **191 original class-name / order manifest** and build the complete 2006 native32 *token* image. Every original executable factory and receive proxy remains null.
2. Execute the real source-root host traversal: assert 224 tables, 1796 properties, 207 type5 descriptors and exactly one missing overlay child. The separate `DT_Animationlayer` ordinal 196 is not listed as registered.
3. Insert the exact 224 **source-order host tokens** into the recovered engine 8-byte indexed registry. Assert 16-bit index order 0..223, source-order value equality, cold list endpoints and capacity growth to 256.
4. Materialize the source 224-node property graph using owned tokens, retaining the single invalid overlay child rather than inventing a subtable. Invoke Phase1777's guarded teardown and require **transactional refusal** with all initialized flags and metadata intact. This is a deliberately negative test, not successful retail teardown.
5. Unlink an interior slot, verify it does *not* reappear on the free chain, then append once more at high-water index 224. Reset to rebuild free slots, append the original 224 source tokens in order, and require **exact source-order restoration**, unchanged 225 high-water, capacity, and free-head pointing at the single remaining slot.
6. Traverse from the original 191 roots again. All original table tokens and the single unresolved overlay must remain unchanged, and the final diagnostic explicitly asserts **retail publication remains disabled**.

The test is source-only and runs with no original DLL bytes or real engine memory in public Linux and Windows x86 CI. It uses no original game code in the repository. No original DLL is changed.

## What is and is not solved

The real ABI is **still blocked**. This integration provides executable proof that the original 2006 class-root topology can be passed through a host-mode reconstruction of the original engine's list allocation/reset mechanics without synthetic class-count assumptions. It also exposes why a naive claim of completed RecvTable teardown is false: the original specialized overlay child is still unimplemented.

Other missing dependencies include all native object factories, original 2006 Win32 network callbacks and proxy lifetimes, engine-assigned class IDs, the network bitstream parser, heap ownership, engine-side cleanup helpers, and the actual game lifecycle.

**Do not enable `VClient011.slot5` or `ClientClass.recvTable` based on this test.** A passing diagnostic is not evidence that real SiN Episodes Windows gameplay or Quest 3/Android boot is working.

### Reproduce

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_engine_224_table_lifecycle_phase1780.cpp -o /tmp/sin-phase1780
/tmp/sin-phase1780 research/manifests/original_client_class_catalog_phase1696.tsv
```
