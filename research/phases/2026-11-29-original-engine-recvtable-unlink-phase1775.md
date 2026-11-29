# Phase 1775: source-authenticated engine RecvTable allocator and unlink

## Original executable authentication

The unchanged user-owned original **2006 SiN Episodes engine.dll** was
read locally and verified against SHA-256
`f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`.
No commercial executable was committed or copied to CI.

Two complete original functions are recovered at the machine-instruction
boundary, independently of the earlier Phase1774 102-byte append:

| Original function | Exact bytes | Whole-function SHA-256 |
| --- | ---: | --- |
| Indexed node allocator `0x20087290` | 157 | `b64128c363fc001d8a747e26301009f6a0987fc27db1a2ebf7f25fea849b5bc8` |
| Indexed doubly linked list unlink `0x200874D0` | 122 | `052b900155581e9284e4a987bdf02557417fd65ea9a62c6de170f60a0152968d` |

Both whole functions have verified original INT3 padding boundaries.
The preceding Phase1774 append helper invokes those two functions
consecutively at original `0x20086936` and `0x2008693D`.
The Phase1775 source auditor checks both complete method hashes and
original field-level x86 instructions, plus the allocator's direct
growth-helper CALL `0x20087560`.

## Allocator source topology, not a reconstruction

- Header+0x10 contains the **16-bit free-head index**; `0xFFFF` means
  that no free slot is available.
- Header+0x14 contains the **16-bit high-water allocation index**.
- Header+0x04 holds the backing-buffer capacity.
- A free-head branch reads the slot's **+6 next link** and advances
  the free-head index.
- With no free head, allocator uses the high-water slot index and checks
  capacity. Its growth helper is an independent dependency not modeled
  here.

This phase **does not** reconstruct buffer reallocation, free-slot
registration, heap ownership, Source interfaces or the actual allocator's
destruction rules. These require additional original-function verification.
The allocator method's 157-byte hash is proof of this source code, not a
claim that allocation is now safe for a production engine.

## Unlink source behavior and host-only model

The complete 122-byte unlink code validates index against source
high-water count, then refuses to unlink a node whose **prev index
already equals its own index**. For active slots:

1. Updates predecessor+6 to successor, or head at header+0x0C if first.
2. Updates successor+4 to predecessor, or tail at header+0x0E if last.
3. Marks the removed slot's previous and next links to its **own
   16-bit index**.
4. Decrements the source 16-bit active count at header+0x12.

`include/sin_compat/original_engine_recvtable_unlink_phase1775.hpp`
implements a **test-owned, safe unlink** over an immutable snapshot of the
Phase1774 source-shaped 8-byte node model. It rejects malformed indices,
preserves active links and self-marks removed entries. Source-like repeat
unlink is a no-op. Unlike the native method, it additionally validates
the whole test list before mutation.

GCC, Clang and ASan/UBSan tests cover middle, head, tail, single-item and
complete list removal, repeat no-op, count changes, self markers and
invalid-index refusal. Separate Windows MSVC Win32 CTest and Linux
workflow gates are present. GitHub CI does **not** contain originals.

The actual private engine original binary auditor executed and passed,
including both full method hashes, x86 instruction offsets and call
targets. This is not a retail engine integration test.

## Scope gate

No real `RecvTable*`, original allocator/free list, class factories,
original networking or production `VClient011.slot5` is enabled.
Android/Quest 3 and playable Windows boot are not demonstrated.
Keep the original engine-owned lifecycle and ABI boundary closed.

## Reproduction

```sh
python3 research/tools/audit_sin_original_engine_recvtable_unlink_phase1775.py --self-test
python3 research/tools/audit_sin_original_engine_recvtable_unlink_phase1775.py --engine /private/engine.dll
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_recvtable_unlink_phase1775.cpp -o /tmp/sin-phase1775
/tmp/sin-phase1775
```
