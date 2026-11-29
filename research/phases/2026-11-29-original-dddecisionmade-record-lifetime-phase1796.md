# Phase 1796: source-authenticated DDDecisionMade typed record lifetime

## Why this follows the RecvTable metadata work

Phases 1790–1795 reconstruct the host-owned *description* of original
network receive tables, their table names, indexed string sharing and
source class IDs, but do not execute the 2006 game receive callbacks.

This phase moves into an original **gameplay message handler**, the
SiN-specific `DDDecisionMade` dynamic-difficulty protocol.
It reconstructs the source's typed record, two active slots, short
negative-value branches, allocation ownership and list clearing in a
**locally executable standalone C++17 host model**.

It does **not** make Phase1795's metadata runnable by the retail engine,
nor does it claim a working network bitstream codec or Android port.

## Direct evidence from both unchanged owner-original PE32 DLLs

Owner original `client.dll` SHA256:
`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

Owner original `server.dll` SHA256:
`568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`.

All original addresses and full function SHA-256 values were checked
read-only from the exact binaries, with **no source binary bytes**
published to the repository:

| Original source function | VA | Bytes | Full SHA-256 |
| --- | --- | ---: | --- |
| Client DDDecisionMade typed receive | `0x241FAB10` | 301 | `c8bc136e4d859da3e4300d0bea1b86e0676ff73a96e25288e807e2edcf51e898` |
| Server DDDecisionMade ordinary writer | `0x222B9770` | 103 | `eb578b1fd6928374b089f4d61bd268c5b60d0cb2bc76ef84ae0a7ef03ae7c550` |
| Client two-active-slot finder | `0x241F9DF0` | 52 | `02e75102a61783988887fa792ecf12841cf1f65c28eab69987deeae365b6495e` |
| Client owned-pointer list insertion | `0x241FA2A0` | 100 | `74f42a4f2f44ae6b98888ab2d52ceff15328288c8235b07ad133d0a7ef423940` |
| Client list clear/free | `0x241FA450` | 93 | `a7bc746d5c3653fd517192e84a98cb38b9abefac5bb5751a59a30c6f050d3989` |
| Client original allocator wrapper | `0x2416FCF0` | 79 | `84fffc04db883f146d64edf1f474b61b5fe03cb36e95b5fcd717ece17e793acf` |
| Client original free wrapper | `0x2416FD60` | 18 | `c597a60f0eca41a3544aef8a22df99bd70535de676d5bf7f73477f0865daea73` |

The audit also resolves every matching original client/server
reader/writer callsite, the direct calls to the slot selector,
allocator, insertion and free helpers, the exact source float
sentinel constants and the relevant native object field stores.

## The ordinary message's typed layout

Original server `0x222B9770` reads eight consecutive 4-byte values
from a native 32-byte record and calls typed send helpers:

| Native record offset | Server/client typed operation | Wire width |
| ---: | --- | ---: |
| +0x00 | float32 | 32 bits |
| +0x04 | signed 16-bit integer, materialized as int32 | 16 bits |
| +0x08 | signed 16-bit integer, materialized as int32 | 16 bits |
| +0x0C | signed 16-bit integer, materialized as int32 | 16 bits |
| +0x10 | float32 | 32 bits |
| +0x14 | float32 | 32 bits |
| +0x18 | float32 | 32 bits |
| +0x1C | float32 | 32 bits |

That is **five float32 values plus three signed16 values, 208 payload
bits**, with an eight-DWORD **32-byte native record**. The C++ type in
`original_dd_decisionmade_record_lifetime_phase1796.hpp` has the
exact 32-byte size and sign-extends each signed16 wire value into its
32-bit host field.

This is a **typed operation count**, not a claim about bit order,
network message framing, alignment, buffer overflow semantics or
the human-readable meaning of every record member. The raw bf_read
and bf_write packet implementations still need independent audits.

## Original client state machine recovered

The original client callback `0x241FAB10` first reads a single
float, then compares it against authentic original constants
`0.0f` at `0x242DE2F8` and `-1.0f` at `0x24276F84`.
The actual x87 FCOMP / FNSTSW / TEST AH,5 / JP control flow
establishes these three outcomes:

| First typed float | Source client behavior | Consumed typed fields |
| --- | --- | --- |
| `first >= 0` **or unordered NaN** | Read remaining signed16×3 and float32×4, allocate and append 32B record | all eight, 208 bits |
| `-1 <= first < 0` | Write zero to active-record pointer fields +0x9C and +0xA0 | first float only |
| `first < -1` | Call original list clearing function with owner +0xA4 | first float only |

The negative paths are **value thresholds**, not equality-only
sentinel comparisons. `-0.0f` is ordinary; `-1.0f` takes the
two-slot clear path; values less than -1, including negative infinity,
take full clear. Unordered NaN branches into ordinary processing under
these original x87 flag checks.

### The source two-slot/list ownership relationship

The original helper `0x241F9DF0` scans two record pointers at owner
offsets `+0x9C` and `+0xA0`. It selects the first null slot,
then the second; if **both are occupied**, it zeroes both pointers
and returns slot index zero. **It does not free either record.**

The ordinary receive path allocates one 32-byte record via
`0x2416FCF0`, then calls `0x241FA2A0` to append its pointer to
a separately allocated vector at owner `+0xA4`. Its logical count
is at `+0xB0`. Only then is the new pointer written to the
selected active slot. The ordinary path clears a separate byte at
owner `+0xB8`.

The soft-clear path zeroes **only** the two active slots, leaving
the accumulated record list owned and available for later explicit
cleanup. A subsequent ordinary record is appended at the prior
vector count, not reused at index zero.

The hard-clear path calls `0x241FA450`. That routine iterates the
original pointer array and calls the original free-wrapper for
each accumulated 32-byte record. It also frees the backing vector
allocation through `0x2416F940` unless the original grow-mode
sentinel at vector `+0x08` is -1. **The hard-clear branch has no
explicit store to the two owner fields +0x9C/+0xA0** before returning.
Those source bytes can therefore still contain a pointer to a
record freed by the list clear.

This does **not** establish that the real 2006 game necessarily
dereferences stale pointers; other lifecycle logic may guard access.
It is an ownership boundary that a replacement must represent
or sanitize rather than simply assuming both aliases were cleared.

## Executable clean-room host model

The new standalone header accepts an abstract typed source reader,
not a raw Source engine `bf_read*`. It preserves:

- exact **float32, signed16×3, float32×4** call order;
- a 32-byte record type with native field order;
- source's first-free/two-full slot selection and append-without-free;
- separate soft alias clear versus hard owned-list clear;
- the ordinary-path flag byte change and NaN branch behavior.

Host-only safety policies are **deliberate differences**:

- Any incomplete/invalid typed read, invalid state or exhausted
  host record budget fails without mutating state or the `Outcome`
  (the supplied reader may have consumed some values).
- Host records are values indexed by `std::size_t`, not executable
  original 32-bit pointer objects or the original heap ownership ABI.
- The hard-clear branch **sanitizes both host active indices** after
  freeing stored records, and reports which original pointer fields
  *could* otherwise have stayed stale. The native source does not
  explicitly clear them in that branch.
- An upper host-only cap of 4,096 records prevents unbounded
  allocations and is **not** claimed as an original game limit.
- Original malloc-failure behavior is not executed or reproduced;
  the model refuses instead of appending potential null pointers.

This API does not expose a retail packet, an original callback VA,
a production `VClient011`, or any executable copy of game code.

## Direct local verification completed before GitHub commit

The new standalone GCC and Clang test compiled with `-Werror`.
Clang **AddressSanitizer and UndefinedBehaviorSanitizer** passed.
The deterministic test covers: boundary -1/-0/NaN/infinities,
two occupied slots and rollover, retained record ownership on
soft clear, hard clear with possible stale original aliases,
signed16 sign extension, all eight incomplete record prefixes,
wrong typed-field operations, a saturated host allocation budget,
corrupted pointers and 5,000 deterministic mixed source-shaped
receive operations.

The new original-free audit self-test passed. More importantly,
`audit_sin_original_dd_decisionmade_lifetime_phase1796.py`
passed directly against the **unchanged owner-provided original client
and server DLLs**, checking all seven full SHA fingerprints, source
reader/writer CALL targets, native field witnesses, signed16 width
adapters and both original float constants.

A dedicated new workflow runs the original-free Python verifier,
GCC, Clang and Clang sanitizers plus a **native Win32 x86 MSVC**
compile/run gate. The workflow deliberately does **not** modify the
global `pc/independent_slot0/CMakeLists.txt`, avoiding one source
of excessive legacy workflow triggering. Windows CI is pending
and must not be reported passing before confirmation.

## Reproduction

Public original-free:
```sh
python3 research/tools/audit_sin_original_dd_decisionmade_lifetime_phase1796.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/test_original_dd_decisionmade_record_lifetime_phase1796.cpp -o /tmp/sin-phase1796
/tmp/sin-phase1796
```

Owner-private exact 2006 original verification:
```sh
python3 research/tools/audit_sin_original_dd_decisionmade_lifetime_phase1796.py --client /private/client.dll --server /private/server.dll
```

## Next gameplay boundaries

Before the new handler could be used for actual gameplay, the
reconstructed game must recover and match the original Source engine
bitbuffer semantics, caller message framing, record/UI consumers,
C_DynamicDifficulty class layout and full Init lifecycle. The
other difficulty protocol messages, manager formulas and server AI
effects also remain incomplete.

No retail networking, Windows gameplay boot, Android native loader,
or Quest 3 execution has been demonstrated here.
