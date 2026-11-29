# Phase 1797: original server DDDecisionMade soft-reset and two-slot replay

## Evidence directly from unchanged 2006 PE32 DLLs

This phase continues Phase1796's source-authenticated client receiver,
32B record ownership and the ordinary server message writer. It targets a
previously unmodeled original **157-byte** server method at
`0x222BA830..0x222BA8CC`, SHA-256
`2556a2394c72eefcd08662e305010eff6b137b8cade6bc4e39ee890abb513688`.
The original `server.dll` whole-file SHA-256 is
`568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`.
The original client SHA-256 is
`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.
The actual read-only audit independently passed on both private originals;
neither file, executable bytes, nor any private extracted assets are public.

The full source method and 16 original instruction windows establish:

| Original VA | Source behavior |
| --- | --- |
| `0x222BA830` | Read server controller global `0x22592120` |
| `0x222BA838` | Test controller +0x2C; if zero, skip sending |
| `0x222BA846` | Resolve recipient using original `0x22288A40` |
| `0x222BA84F` | If recipient is NULL, skip sending |
| `0x222BA87A` | Name a message `DDDecisionMade` via literal `0x2245CA7C` |
| `0x222BA885` | Push float bits `0xBF800000` (`-1.0f`) |
| `0x222BA88A` | Call original float32 message writer `0x221E8830` |
| `0x222BA892` | End the initial short message via `0x221E8720` |
| `0x222BA897` | Start at server object +0x94 (first active record pointer) |
| `0x222BA89D` | Set exactly TWO pointer slots to visit |
| `0x222BA8A2..0x222BA8BB` | Skip NULL slots; for non-NULL call ordinary typed writer `0x222B9770`; advance +4 to second slot |
| `0x222BA8C1` | Tear down local temporary message context |
| `0x222BA8CC` | Return |

Nine original direct CALL targets and the complete function SHA are pinned
by `research/tools/audit_sin_original_dd_decisionmade_server_replay_phase1797.py`.
The audit composes the prior Phase1796 private source client/server audit,
including the original 301B client receiver and 103B ordinary writer.

## Recovered source-ordered emission

When the source controller is enabled and recipient exists, the server
sends **one separate `DDDecisionMade` short message** with typed float32
`-1.0f` (32 payload bits) FIRST. It then examines original server fields
+0x94 and +0x98, sending one separately named full ordinary record
(**f32,s16,s16,s16,f32,f32,f32,f32**, 208 typed payload bits) for each
non-NULL server record pointer in source order. The original source may
therefore send exactly **one, two or three named messages** from this
method, with **32, 240 or 448 aggregate typed payload bits** before
framing. If either initial gate fails, no messages are sent.

The original client Phase1796 receiver interprets the initial `-1.0f`
as a **soft alias clear** at owner +0x9C and +0xA0. Existing client
record objects remain allocated in its owned vector at +0xA4. The
following full records are appended, and the active alias slots are
assigned in arrival order. Server +0x94/+0x98 and client +0x9C/+0xA0
are DIFFERENT source class layouts, not cross-process memory aliases.

This explains why the original soft clear **does not free** all client
records: it precedes the live server's two-slot re-synchronization.
Repeated successful send sequences can append further client records
without forcing hard clear. The true lifecycle of those older records
outside this path remains to be investigated; no memory leak in actual
retail gameplay is asserted from this method alone.

## Standalone tested host model, no network framing claims

`include/sin_compat/original_dd_decisionmade_server_replay_phase1797.hpp`
implements only an **inert typed-message plan**. It accepts boolean
source gate observations and two optional VALUE-copied 32B record
contents, not original x86 pointers. It produces separate frames:
initial `-1.0f` soft-reset then up to two ordinary values, preserving
source slot order and typed-bit-count metadata. A negative first float
in an ordinary record is refused **as a host-only safety policy**, since
original client would interpret that value as a short control branch.
The original source writer does not make that refusal. NaN remains
permitted, matching the original client's unordered-comparison path.

`tests/test_original_dd_decisionmade_server_replay_phase1797.cpp` connects
the Phase1797 outbound frame planner to Phase1796's real typed-reader
host model: each frame is converted into the exact ordered typed read
operations, and a one-float soft clear preserves pre-existing owned
records while resetting active aliases. Both occupied server slots,
either omitted slot, both omitted slots, disabled controller, missing
recipient, type boundaries, NaN, negative control rejection and repeat
replay are exercised. Another **2,500 deterministic mixed test cases**
exercise gates, source ordering, record-slot choices, and client replay.

The standalone model and integration **passed locally** under GCC
`-Wall -Wextra -Wpedantic -Werror`, Clang `-Werror` plus
`-fsanitize=address,undefined`, and isolated CMake/Ninja CTest.
The original private source auditor and counterfeit-original self-test
also passed. These are completed local tests, not speculative CI claims.

A dedicated original-free Linux GCC/Clang/sanitizer and Visual Studio
2022 Win32 x86 workflow is provided. It uses a tiny isolated CMake
project under `research/tests/phase1797/` and deliberately does not
modify the enormous shared `pc/independent_slot0/CMakeLists.txt` which
would trigger hundreds of unrelated queued workflows. Windows CI is
separately pending and must not be reported passing without confirmation.

## Limitations

The original client/server Source `bf_read` and `bf_write` *bit order*,
message framing overhead, recipient resolution, send timing, complete
server controller semantics and all actual Source engine network
callbacks remain unimplemented. Typed payload bit totals do not include
message headers, reliability flags or alignment. This does not enable
original `VClient011.slot5`, any live server/client DLL networking,
Windows gameplay startup, Android ARM64 binaries or Quest 3 execution.

### Reproduce original-free tests

```sh
python3 research/tools/audit_sin_original_dd_decisionmade_server_replay_phase1797.py --self-test
cmake -S research/tests/phase1797 -B /tmp/sin-phase1797 -G Ninja
cmake --build /tmp/sin-phase1797 --parallel
ctest --test-dir /tmp/sin-phase1797 --output-on-failure
```

### Owner-private source proof

```sh
python3 research/tools/audit_sin_original_dd_decisionmade_server_replay_phase1797.py --client /private/client.dll --server /private/server.dll
```
