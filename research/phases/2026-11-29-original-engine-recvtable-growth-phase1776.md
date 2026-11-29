# Phase 1776: original engine RecvTable growth and reset/free-list reuse

## Original PE32 source

Read-only verification was performed locally against the unchanged user-owned 2006 `engine.dll`, SHA-256 `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`. The new auditor pins full function hashes and source call/instruction witnesses:

| Original function | Source address | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Indexed backing-array capacity growth | `0x20087560` | 105 | `12019667eec6c6460adea3bd6ee060be203ec4a8cd428202290f724297daa926` |
| Reset/free-chain builder A | `0x20086E40` | 81 | `42394cd3eeeabfbd68bde01ab740e2639d350bd45452f94c224ffe844009fe99` |
| Reset/free-chain builder B | `0x20086FC0` | 81 | Byte-identical to A |
| Previous phase allocator, revalidated | `0x20087290` | 157 | `b64128c363fc001d8a747e26301009f6a0987fc27db1a2ebf7f25fea849b5bc8` |

The audit authenticates the allocator's direct call to growth at `0x200872AD`, reset calls at `0x200868F2` and `0x20086F82`, and the two real engine heap helper call targets `0x200E7D20` and `0x200E7D70`. No original executable bytes are committed.

## Recovered original behavior

The source registry header uses a 32-bit backing pointer at +0, capacity at +4, growth increment at +8, 16-bit list head at +0x0C, tail at +0x0E, free-list head at +0x10, active count at +0x12, and high-water index at +0x14. Each original entry is eight bytes: 32-bit payload at +0, 16-bit previous at +4 and next at +6. Invalid index is `0xFFFF`.

**Growth.** If the configured growth increment is `0xFFFFFFFF`, the source growth helper returns without allocating. Otherwise it grows a zero-capacity array to **four slots**, then doubles capacity when increment is zero, or adds the nonzero configured increment until the requested capacity is reached. The original heap allocation/reallocation remains engine-dependent and is intentionally not called.

**Allocation and reuse.** The original allocator first pops a slot from the free chain when header+0x10 is not `0xFFFF`; otherwise it allocates at the 16-bit high-water index, expanding the backing buffer when required. An allocation with the original append routine's zero argument self-links a newly acquired node. The subsequent original unlink is a no-op on that node, after which the append links it at tail.

**Unlink is not free.** Source unlink self-marks the removed record's two links and decrements active count, but does **not** enqueue the record on the free chain. Consequently, a later append without a reset normally consumes a new high-water index.

**Reset rebuilds the free chain.** Both whole-byte-identical 81-byte methods traverse indices backwards from high-water minus one, self-mark previous links, set next links so the free-list chain becomes `0 -> 1 -> ... -> highwater-1 -> 0xFFFF`, reset head/tail/count and set free head to zero. The 32-bit payload stays unchanged. When high-water is zero the method returns without mutating state.

## Independent host model

The new portable C++17 `HostAllocatorList` in `include/sin_compat/original_engine_recvtable_allocator_phase1776.hpp` models those observed transitions with **test-owned memory and inert 32-bit labels**, not native engine addresses. Additional host safety: refuses null payload, invalid/unbacked allocation in fixed-capacity mode, overflow past the reserved 16-bit index sentinel, and impossible capacity growth. These checks are *not* asserted to exist in the original retail engine.

The native test `tests/test_original_engine_recvtable_allocator_phase1776.cpp` exercises capacity 0/4/8/16, additive growth, fixed capacity, detached versus free-listed slots, retained stale payload, reset-driven reuse, 3,500 deterministic mixed lifecycle operations, and 65,535 allocated entries without rollover. Local GCC, Clang and GCC AddressSanitizer/UndefinedBehaviorSanitizer tests passed. Dedicated Linux and MSVC Windows x86 jobs are separately queued on GitHub.

## Verification and blocking boundary

Public original-free:
- `python3 research/tools/audit_sin_original_engine_recvtable_growth_phase1776.py --self-test`
- `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_recvtable_allocator_phase1776.cpp -o /tmp/sin-phase1776 && /tmp/sin-phase1776`

Private read-only original:
- `python3 research/tools/audit_sin_original_engine_recvtable_growth_phase1776.py --engine /private/owner/engine.dll`

This phase does **not** reproduce original heap ownership or native pointer relocation, RecvProp types/flags/proxies, full network decoding, engine-assigned class IDs, game entity factories, or the real engine-to-client lifecycle. Retail `VClient011.slot5` and `ClientClass.recvTable` remain disabled. Neither playable Windows startup nor Android/Quest 3 execution has been demonstrated here.

Next priority: select and source-authenticate a **complete small actual RecvTable plus native creator/metadata lifecycle**, rather than continuing to collect unrelated utility functions.
