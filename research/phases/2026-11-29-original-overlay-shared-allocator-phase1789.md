# Phase 1789: five original overlay allocations, one shared 28B helper

## Owner-original evidence

Unchanged 2006 PE32 `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, was inspected read-only from supplied Drive assets. No original executable binaries or function bytes are shipped.

The 621B m_AnimOverlay builder at `0x241271B0` has **five distinct direct CALL sites** to original allocator wrapper `0x2416FCF0`, a **79-byte function** SHA-256 `84fffc04db883f146d64edf1f474b61b5fe03cb36e95b5fcd717ece17e793acf`. Its complete x86 body is byte-for-byte identical **after normalizing the single E8 rel32 displacement** to the earlier independently reconstructed Phase1720 client allocator wrapper `0x2416F8F0`, SHA-256 `e4682f7b52bf956d9769e11f7390b3f6b17076d25e36f35951211b5a6e1fe82a`. Both wrapper E8 calls target original context resolver `0x2416F7F0`.

The allocator wrapper selects the same original module-global lazy context `0x24372908` and flag bit `0x2437290C`: with no cached context, original allocator interface vtable+4 is used; with one, vtable+0 receives the tagged argument sequence. The existing `original_cross_dll_tier0_allocator.hpp` (Phase205) already models these two routes, so Phase1789 **reuses** it rather than inventing a second allocator implementation.

### Original direct requests

| Original x86 direct call | Bytes | Role |
| --- | ---: | --- |
| `0x241271FE` | 960 | 16 × 60B generated overlay RecvProps |
| `0x24127233` | 28 | **One auxiliary proxy context** |
| `0x2412728A` | 60 | Length RecvProp |
| `0x241272F5` | 20 | Length RecvTable |
| `0x241273B7` | 20 | Outer overlay RecvTable |
| **Five direct requests** | **1,088** | Excludes formatted-name allocations, allocator metadata and any indirect calls |

The original source builder copies the **same 28B helper pointer** into its length property (`0x241272E9`), its outer property zero (`0x24127344`) and all its generated numbered type-5 property descriptors (`0x2412738D` inside the 15-iteration loop). All sixteen generated outer descriptors therefore share one auxiliary context at native `RecvProp+0x14`. There is **not** a distinct 28B helper allocation for each layer.

### Critical destruction limitation

Original 18B allocator-free wrapper `0x2416FD60` is whole SHA-verified (`c597a60f0eca41a3544aef8a22df99bd70535de676d5bf7f73477f0865daea73`) and byte-identical to the earlier Phase205 free wrapper `0x2416F940`. It dispatches directly through the original engine allocator vtable+0x14.

The 621B source builder contains **zero direct calls** to either identified free wrapper. This does **not** show that the allocations are never destroyed: their owners may release them elsewhere or at module shutdown. The complete native destruction schedule remains unknown. **Do not implement automatic per-property frees**, which would double-free the single shared helper.

## Host model and tests

`include/sin_compat/original_client_overlay_shared_allocator_phase1789.hpp` defines the five original source-call labels and sizes plus a strictly inert graph of five synthetic allocation tokens. It requires unique, aligned nonzero tokens and explicitly aliases the one helper token into **all sixteen** generated descriptors. It neither dereferences source pointers nor claims a proven native destruction path.

`tests/test_original_client_overlay_shared_allocator_phase1789.cpp` uses the project's **existing** `original_cross_dll_tier0_allocator::allocate_from_stack` implementation, not a bespoke copy, to drive the five allocations in both tagged and untagged host routes; verifies lazy context resolution is performed once; verifies all five sizes and independent synthetic blocks; verifies the helper has 16 aliases and fails malformed/nonunique tokens. Its explicit final cleanup is **test-only**, not a sequence discovered in the original builder.

Phase1784's **actual 191-class / 227-table / 1,818-RecvProp** graph test now also asserts the source aliases all reference one distinct 28-byte helper allocation, and keeps networking and original engine ownership disabled.

`research/tools/audit_sin_original_overlay_shared_allocator_phase1789.py` is a read-only owner-original verifier that composes the prior Phase1786-1788 authenticated source checks with the two allocator-wrapper hashes, one normalized rel32 difference, five original builder calls, three helper pointer write witnesses, no direct free call in that builder, and the complete direct size sum. Public self-test refuses fabricated original DLLs.

Portable GCC, Clang, sanitizer and MSVC Win32 tests are added. **Do not report GitHub exact-commit CI as green until its results are confirmed.**

## Remaining boundary

Real native `RecvProp` and `RecvTable` heap semantics, original string-format allocation lifetime, full 353B animation gameplay effects, actual networking decoder, original `VClient011.slot5` execution, loaded Windows gameplay, Android and Quest 3 remain unfinished.

### Reproduce

Public original-free:
```sh
python3 research/tools/audit_sin_original_overlay_shared_allocator_phase1789.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_overlay_shared_allocator_phase1789.cpp -o /tmp/sin-phase1789
/tmp/sin-phase1789
```
Original owner-only:
```sh
python3 research/tools/audit_sin_original_overlay_shared_allocator_phase1789.py --client /private/client.dll
```
