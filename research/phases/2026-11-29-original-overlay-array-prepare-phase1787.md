# Phase 1787: original animation-overlay grow/zero callback, 32-byte elements

## Original 2006 PE32 evidence

Unchanged owner-provided original `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, was inspected **read-only** from the original private Drive archive. No executable DLL or function bytes are published.

New whole-function proof:

| Method | Source VA | Complete bytes | SHA-256 |
| --- | --- | ---: | --- |
| Native overlay array prepare: grow and zero new items | `0x240C0780` | 65 | `f0e59c3637bdfdae7c8a73b72119f9a26992a6c57b81686cfbb8bece9a40fbdd` |
| Native capacity allocation/reallocation helper | `0x240C0270` | 79 | `1f2d88810887c04f40a02477a503bda3ccf2f6b07162d6044e04f632e4175ae4` |

The exact 5B original call at `0x240C079C` targets the original `0x240C0270` helper. `research/tools/audit_sin_original_overlay_prepare_array_phase1787.py` requires Phase1786's whole-image/four-wrapper authentication and checks both methods, boundaries, all original native vector field offsets, source branch decisions and zero-fill instructions. It passed privately against the unchanged source binary. Its public `--self-test` refuses fabricated PE32 content.

## Important native vector distinction

Source `0x240C0780` receives three CDECL words from the earlier Phase1786 helper+0x0C dispatch: the object, the parent member offset and the requested capacity, which Phase1786 proves is **15** for this animation overlay.

Actual native vector header, starting at **parent+0x7A4**:

| Native header offset | Meaning |
| --- | --- |
| `+0x00` | backing pointer |
| `+0x04` | allocated element capacity |
| `+0x08` | grow-mode word; `0xFFFFFFFF` sentinel prevents allocating new backing |
| `+0x0C` | **logical active element count**, read but not modified by the 65B callback |
| `+0x10` | mirrored backing pointer |

Therefore the original logical count for this overlay sits at **parent+0x7B0**, separate from allocated capacity. The 79B helper grows capacity, allocating or reallocating space for **0x20-byte items**, and mirrors the source backing pointer at +0x10. The 65B callback returns without changes if requested count is at most the logical count; otherwise it ensures enough capacity, then zeroes the full 32-byte regions from **old logical count through requested count**. It does NOT itself advance the logical count.

The original capacity helper skips allocation when native vector+0x08 is `-1`, yet the 65B outer callback still proceeds to clear the requested region without a capacity check. The new host model **rejects this unsafe combination** instead of reproducing an out-of-bounds write.

## Host model and tests

`include/sin_compat/original_client_overlay_prepare_array_phase1787.hpp` implements `TryPrepare` on a test-owned C++ buffer. It preserves live item bytes, zeroes the requested inactive tail, grows its owned memory if necessary, never modifies liveCount, and refuses malformed geometry or unsafe external-buffer sentinel growth transactionally. No real 2006 allocator, pointer mirror or callback is invoked.

`tests/test_original_client_overlay_prepare_array_phase1787.cpp` exercises cold 15-item preparation, grow from 3 to 5 while preserving two live items, no allocation when 10-item capacity suffices, unchanged bytes above requested count, early return when requested <= live count, sentinel failure/no-failure distinctions, corrupted capacity/live count/backing, too-large request and teardown/recreation.

Phase1784's **real original 191-class / 227-table / 1,818-RecvProp** graph integration now consumes Phase1786's actual `originalPrep.call.third` (15) and runs the safe Phase1787 array-preparation model before graph registration. It clears and rebuilds the host vector around the prior engine indexed allocator/teardown test.

Dedicated GCC, Clang, sanitizer and MSVC Win32 tests are added. **Local** optimized GCC and Clang ASan/UBSan standalone test passed, and the private original-binary auditor passed. GitHub exact-commit Linux/Windows CI remains unverified until complete.

## Unresolved retail interface

The original 353B `0x240C3500` animation length-change handler, detailed event/animation operations, original allocator/free behavior, 28B helper allocation ownership, native callback invocation and network bitstream decode remain unimplemented. This is a safe original-grounded host reconstruction, **not** a working live 2006 client DLL/retail `VClient011.slot5` implementation, Windows gameplay startup or Android/Quest 3 session.

### Verify

Public:
```sh
python3 research/tools/audit_sin_original_overlay_prepare_array_phase1787.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_overlay_prepare_array_phase1787.cpp -o /tmp/sin-phase1787
/tmp/sin-phase1787
```
Original owner-only:
```sh
python3 research/tools/audit_sin_original_overlay_prepare_array_phase1787.py --client /private/client.dll
```
