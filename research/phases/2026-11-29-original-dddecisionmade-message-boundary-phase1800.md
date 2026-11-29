# Phase1800: original 2006 named user-message Begin/End source ABI

## Scope

Following Phase1799's actual 208-bit / 32-bit `DDDecisionMade`
**payload** bit packing, the original 2006 server's wrapper functions
establish how named user messages are initiated and ended through
**interfaces supplied by the separate Source engine**. This phase
recovers the original DLL-to-engine ABI boundary and tests that the
host can preserve message sequencing with an isolated fake engine.

It does **not** reconstruct the engine's on-wire message ID width,
message header, recipient routing, reliability, sign-on state, or
packet framing. Those remain impossible to assert from these game-DLL
wrappers alone. Source original addresses are evidence only, not live
32-bit/Android function pointers.

## Original owner-held unchanged PE32 evidence

Client DLL SHA-256:
`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.
Server DLL SHA-256:
`568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`.

Four complete method-body SHA-256s directly authenticated from these
original binaries (and function boundaries confirmed by x86 disassembly):

| Original | VA | Bytes | Full SHA256 |
| --- | --- | ---: | --- |
| Server named message begin | `0x221E86D0` | 68 | `3709a3e1d6548cfab75e1c2a036a3983e795036dae5c66542fa1a6520d6c7642` |
| Server named message end | `0x221E8720` | 25 | `6621698cfb136a2fa1a7184901662316a923e84481fc32a525305c00e9760f2d` |
| Server name-to-message-ID search | `0x22022710` | 67 | `9920638ef3d8ff60cb7376c13772722648cde249500c8e60363e7f551164c215` |
| Client registered-message dispatch wrapper | `0x240FDCD0` | 11 | `752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef` |

Source code disassembly establishes the following **without** inferring
network message packet headers:

1. Server Begin at 0x221E86D0 loads name-registry singleton via
   original global **0x224DB198**, calls exact original name-to-ID
   resolver at **0x22022710** with the input user-message name,
   and compares result against **-1**.
2. If name lookup returns -1, the **original code issues a diagnostic
   warning but nevertheless continues** into its engine vtable call.
   Do not claim original retail code validates or refuses the ID.
3. The server loads engine interface pointer from original global
   **0x22572198**, then calls **vtable byte offset +0xAC** with
   the recipient and resolved message integer ID. It stores the
   resulting original current `bf_write*` at **0x225721F8**.
4. Original server End at **0x221E8720** invokes the **same engine
   singleton, vtable byte offset +0xB0**, then stores NULL to
   **0x225721F8**. Those are two separate calls for each actual
   original message, not one concatenated message buffer.
5. The ordinary original `DDDecisionMade` record sender at
   **0x222B9770** passes original `.rdata` literal
   **`DDDecisionMade\0`** at **0x2245CA7C** into Begin, emits the eight
   typed scalar fields (Phase1799) and calls End. The original quick
   sender at **0x222BA830** calls the same Begin/End wrapper around
   its separate `-1.0f` reset. The full-history sender at
   **0x222BB270** similarly emits each reset/record as separate calls.
6. The original client `VClient011` message callback wrapper at
   **0x240FDCD0** loads client registry pointer from
   **0x243010A8** and tail-jumps into native dispatcher at
   **0x241D0000**. Its call ID and the engine's framing remain
   separate concerns and are not implemented here.

The private owner-only auditor
`research/tools/audit_sin_original_message_boundary_phase1800.py`
checks the whole unchanged DLL checksums, four complete method hashes,
14 opcode windows, seven original server rel32 CALL destinations,
the one original client dispatcher JMP destination and source literal
`DDDecisionMade`. The original-file audit **PASSED LOCALLY** against
the unchanged owner-provided client/server pair, and public
`--self-test` rejects fabricated DLL inputs without publishing game
executable bytes.

## New host-native message-boundary interface

`include/sin_compat/original_dddecisionmade_message_boundary_phase1800.hpp`
contains only an **inert host callback interface**: name lookup,
engine Begin, owned 208/32-bit payload write, engine End. The host
sender state tracks an opaque writer token, last source message ID,
recipient, payload bit count and completed message count.

The original name resolver returns a numeric ID determined by the
registry, **not a hardcoded `DDDecisionMade` ID**. The host regression
checks different example IDs including 71 and 391 solely as synthetic
values, not original 2006 network registration ordinals. Invalid ID,
null recipient, double Begin, End without Begin, invalid typed payload,
overflow in bit count and failed writer are refused before unsafe use.

**Explicit differences from original 2006 retail code:**

- Original unknown-message lookup logs but forwards ID -1 into the
  engine; the host refuses this instead, because engine handling of -1
  is unknown and may be unsafe.
- Original wrapper has no proven reentry guard, null-recipient guard,
  null-writer guard or counter overflow protection. The host adds all.
- Original engine `+0xAC` produces a real `bf_write*`, while the host
  fake engine returns an inert 32-bit token. `TryWrite()` packs the
  prior Phase1799 unframed typed payload and forwards those bytes to a
  fake sink; actual engine virtual dispatch is NOT performed.
- Original End callback is void-like and clears its global current
  writer pointer; the host mirrors that only when a validated active
  session exists.

## Verification

The new standalone regression
`tests/test_original_dddecisionmade_message_boundary_phase1800.cpp`
checks Begin/Write/End order, 2500 individual source-named frame
sequences, IDs supplied dynamically by the registry, 208-bit ordinary
and 32-bit reset payloads, and all defensive error gates. It does not
make up a Source engine user-message packet header.

**Locally verified before commit:** GCC `-Wall -Wextra -Wpedantic
-Werror` and Clang `-fsanitize=address,undefined -Werror` both compiled
and ran all tests successfully; original owner-private source method,
opcode and name-boundary audit passed. Public self-test passed.

Dedicated isolated CMake/CTest Linux and native MSVC Win32 jobs are
added without changing the project's central Win32 DLL build. Hosted
CI remains pending and is not reported green until GitHub confirms it.

## Gating and next work

Correct original engine interface typing, actual message registration
IDs, packet header framing, allocation ownership, client dispatcher
registry callbacks, live game testing and Android/Quest 3 loader
integration remain incomplete. Original retail VClient011.slot5 and
networking remain disabled. This source ABI evidence does not establish
playable Windows startup or Android/VR execution.

### Public original-free reproduction

    python3 research/tools/audit_sin_original_message_boundary_phase1800.py --self-test
    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/test_original_dddecisionmade_message_boundary_phase1800.cpp -o /tmp/sin-phase1800
    /tmp/sin-phase1800

### Private original source audit

    python3 research/tools/audit_sin_original_message_boundary_phase1800.py --client /private/client.dll --server /private/server.dll
