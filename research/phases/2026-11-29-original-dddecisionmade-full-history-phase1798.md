# Phase 1798: original full DDDecisionMade history sync and source order

## Why the original client has two different reset branches

Phase1796 verified the real original client 301B DDDecisionMade handler:
ordinary typed records append 32B objects to an owned array, -1.0f
clears ONLY its two active aliases, and values less than -1.0f free the
entire accumulated array. Phase1797 recovered a 157B original server
quick-sender at 0x222BA830 that emits **-1.0f then up to two active
records**, so the client soft-clear branch is now explained by actual
server output. The original source server has a **second** and more
complete server sender at **0x222BB270**, reconstructed in this phase:
**-2.0f hard clear -> older history -> -1.0f soft clear -> newest
records in reverse list order**.

## Unchanged owner-private original PE32 evidence

Original server.dll SHA256:
`568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`.
Original client.dll SHA256:
`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

The full original source server function spans
`0x222BB270..0x222BB3E2`, **371 bytes**, full SHA256:
`dc237ce06fb34c558765ec3ed7e2e616347f65f41cc4b983cbf6f1ad6a7a94d5`.
Original INT3 padding starts at `0x222BB3E3`. Its whole source SHA,
34 original opcode witnesses and 22 direct CALL targets were checked
against the exact original unmodified owner DLL. Source method names are
NOT inferred from original RTTI; “full history sender” is a descriptive
label for this one observed routine.

Original instruction evidence:

| Original server source VA | Actual behavior |
| --- | --- |
| 0x222BB270 / 0x222BB278 | Controller global `0x22592120`, enabled field `+0x2C` |
| 0x222BB286 / 0x222BB28F | Recipient helper `0x22288A40`, return if no recipient |
| 0x222BB2BF..0x222BB2D7 | Named DDDecisionMade single-float **-2.0f** (`0xC0000000`), end message |
| 0x222BB2DE / 0x222BB2EB | Count non-null active pointers at server `+0x94` and `+0x98` |
| 0x222BB2F7 / 0x222BB2FD | Read original server history count at `+0xA8`, compute **oldCount = count-activeCount** |
| 0x222BB305..0x222BB324 | Read owner history pointer-array `+0x9C`; walk indexes **0 to oldCount-1** ascending, skip nulls, call ordinary writer `0x222B9770` |
| 0x222BB32A..0x222BB342 | Send separate named DDDecisionMade **-1.0f** short message |
| 0x222BB347..0x222BB356 | Set `esi=count-1`, `ebp=esi-activeCount`, skip if no actives |
| 0x222BB360..0x222BB3D0 | Visit latest 1 or 2 history pointers in **descending index order**, skip nulls; inline the same 8 typed writer operations as original 103B ordinary writer |
| 0x222BB3D6 | Original temporary message context cleanup |

The ordinary record has exactly **f32,s16,s16,s16,f32,f32,f32,f32**
(208 typed payload bits), and each of the -2 and -1 messages contains
one float (32 typed payload bits). If there are N non-null records,
this method generates `2+N` separately named messages with
`64+208*N` aggregate **typed payload bits** before network framing.
These are source typed-function sizes, NOT a reconstruction of actual
bf_write bit layout, message headers, reliability or alignment.

The original server uses two ACTIVE pointer occupancies only to compute
*where the historical array splits*. For older history, source goes
ascending. For newest entries, it sends the tail in descending order.
This behavior is different from Phase1797's quick sender, which reads
the two active pointer fields in their physical slot order.
The original class layouts differ: server active pointer fields are
`+0x94/+0x98` and history array at `+0x9C`, while client aliases are
`+0x9C/+0xA0` and its owned array begins at `+0xA4`. Source VAs and
original pointer bytes must never be treated as shared addresses.

## Implemented source-faithful, separately gated host model

`include/sin_compat/original_dd_decisionmade_full_history_phase1798.hpp`
accepts host observations of the original controller/recipient gates,
two active-pointer occupancy flags and a vector of **optional 32B
record values**. It emits a typed-message plan in the original order:

1. Hard-reset short frame (-2.0f).
2. All non-null history entries `0 .. count-activeCount-1`, ascending.
3. Soft-reset short frame (-1.0f).
4. All non-null newest entries `count-1` down to `count-activeCount`, descending.

The model does not dereference original C++ server pointers or execute
original network writer VAs. Unlike the native source, the host refuses
`activeCount > historyCount`, excessive host history, or any ordinary
record whose negative first float would be decoded by the client as
a control message; these are **defensive replacement policies**, not
claims of original x86 guards. NaN remains supported because the
Phase1796 client treats unordered x87 comparison as ordinary.

`tests/test_original_dd_decisionmade_full_history_phase1798.cpp` converts
each emitted typed frame into the existing Phase1796 typed reader and
uses its actual host record-lifetime model, checking that the hard clear
frees all prior host records, historical records are rebuilt in source
order, the soft clear invalidates only aliases, and newest record
values then populate the two alias slots in **reverse source index
order**. It tests zero, one and two active slots, null records, source
gate refusals, too many active pointers vs source count, invalid negative
ordinary values, NaN and repeat synchronization. It also executes
**2,500 deterministic mixed source-shaped test cases**.

**Actual local results:** GCC `-Wall -Wextra -Wpedantic -Werror`,
Clang `-Werror` with **AddressSanitizer and UndefinedBehaviorSanitizer**,
and the original private client/server read-only auditor all PASS.
The independent `research/tools/audit_sin_original_dd_decisionmade_full_history_phase1798.py`
checks the whole original server method SHA, 34 source instruction
windows, all 22 original direct calls, the original 2006 `-2.0f` and
`-1.0f` constants, and composes earlier Phase1796 typed-receiver and
Phase1797 quick-sender original file SHA verification.

A dedicated GCC/Clang, sanitizer and Win32 MSVC x86 CI job is supplied,
with an isolated CMake project under `research/tests/phase1798/` to
avoid changing shared CMake and triggering the repository's huge
legacy workflow backlog. **Hosted Windows CI is pending**, not a
completed local source audit.

## Hard boundaries

These are tested *typed-message plans*, not production Source engine
network messages. The original 2006 game engine actual bf_write and
bf_read encoders, per-message network framing, reliable transport,
server recipient selection, lifecycle flags, UI consumers and all
client/server original callback/allocator wiring remain unimplemented.
No retail VClient011.slot5, networking, Windows gameplay boot, Android
native binary or Quest 3 port is enabled by this model.

### Reproduce original-free

```sh
python3 research/tools/audit_sin_original_dd_decisionmade_full_history_phase1798.py --self-test
cmake -S research/tests/phase1798 -B /tmp/sin-phase1798 -G Ninja
cmake --build /tmp/sin-phase1798 --parallel
ctest --test-dir /tmp/sin-phase1798 --output-on-failure
```

### Owner-private original DLL source proof

```sh
python3 research/tools/audit_sin_original_dd_decisionmade_full_history_phase1798.py --client /private/client.dll --server /private/server.dll
```
