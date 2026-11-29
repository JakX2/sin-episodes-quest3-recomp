# Phase 1799: SiN 2006 DDDecisionMade exact typed payload bit packing

## Scope and proof boundary

Phases1796–1798 now have **successful exact-commit Linux and native
Windows Win32 GitHub Actions** for their standalone typed client and
server message state models. Phase1799 adds the **bit-level scalar
representation** underlying those typed messages, not the Source engine
packet header, message ID, routing, reliability or transport.

Owner original PE32 files, untouched and kept private:

- client.dll SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`
- server.dll SHA-256 `568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650`

The original gameplay record sender at server `0x222B9770` and client
reader at `0x241FAB10` were authenticated in Phase1796. They pass
fields through original scalar helpers, not through hard-coded memcpy
of the 32-byte native structure. Those underlying helpers are directly
authenticated here.

## Nine verified original whole-function boundaries

| DLL | Original VA | Bytes | Observed operation | Whole-function SHA-256 |
| --- | --- | ---: | --- | --- |
| server | `0x22258F00` | 15 | raw 32-bit float writer | `27545ee435a2330a15ab4d67d221ca769a178bd3da17689c0c564303f6723944` |
| server | `0x2225A160` | 15 | 16-bit signed wrapper | `8bbf9596437e4c2a38f9ae154eedd5c81468cd65f455493a648439c6ae872c15` |
| server | `0x22259B00` | 141 | WriteSBitLong signed-bit fields | `fd10b38914edddb785bf2b6793ff4e6b47b8d6588b664cca583a06e317459315` |
| server | `0x22258C30` | 284 | raw WriteBits from source pointer | `e52ee4b4b83b358310d3e09e0131baeb4b251d23025619e27f17b4bf6ac04225` |
| server | `0x221E74E0` | 169 | low-bit-first bounded bit insertion | `18f5272a8f7d66cb9e488339c13e2b5fe5f335b5e78e3a7e16c53a6743a01864` |
| client | `0x240A5630` | 18 | raw 32-bit float reader | `94da24d3aecce4280d0abfdfebb4c8488d24d48e26f7d09d956dc0a7e7c197ad` |
| client | `0x240A5600` | 8 | signed 16-bit reader | `74b843fdd2c530a3188594e663ad1880b443dbb1f64dd715048b83d26244c3b7` |
| client | `0x240A5080` | 98 | signed-bit read + sign extension | `5d3803e84d3a3f68627ba0cb9a57cfcb4421840e76baee1bc33a4a967e1a9e1a` |
| client | `0x240A4DA0` | 466 | raw bit read into output pointer | `16f1c94a0d714b219377a8eae32be7c4321694c4f29a5ae581b110b54a421e5e` |

The private audit verifies nine complete digests, 23 selected
instruction windows and seven original direct call target
relationships, plus both full original DLL SHA-256 values and the
PE32 image bases. This independently establishes that the wrapper
functions call exactly the low-level routines listed above.

Source disassembly observations:

- Original server `0x22258F00` invokes the 32-bit raw write helper with
  an **address of the input float**, so the entire IEEE-754 binary32
  bit pattern is transmitted unchanged (including signed zero / NaN).
- Original server `0x2225A160` passes width 16 to `0x22259B00`.
  The latter writes 15 lower bits then the sign bit. The result is
  the low 16 two's-complement bits, **least-significant bit first**.
- Original server low-bit writer `0x221E74E0` indexes buffer DWORDs
  using current bit position /32, shifts the low bits by position %32,
  and carries across the next DWORD when needed. The aligned 32-bit
  raw path can bulk-copy source bytes.
- Original client signed reader `0x240A5600` invokes signed 16-bit
  helper `0x240A5080`, which reads the low 15 bits then the sign bit
  and sign-extends the result into 32-bit integer space.
- Original client raw 32-bit read `0x240A5630` calls the 466-byte
  ReadBits function `0x240A4DA0`, which extracts low bits from the
  appropriate DWORD even at a non-zero source bit offset.

Thus the ordinary **source typed payload** is:

| Scalar | Width | Native record offset |
| --- | ---: | ---: |
| f32 | 32 bits | 0 |
| s16 (sign-extended to native int32) | 16 bits | 4 |
| s16 | 16 bits | 8 |
| s16 | 16 bits | 12 |
| f32 | 32 bits | 16 |
| f32 | 32 bits | 20 |
| f32 | 32 bits | 24 |
| f32 | 32 bits | 28 |

Total **208 bits = 26 payload bytes**, not 32 bytes. The two shorter
source records consist of a **single 32-bit float**: `-1.0f`
(soft clear) = `00 00 80 BF` and `-2.0f` (hard clear) =
`00 00 00 C0`, when byte-aligned.

A canonical ordinary message, first=1.0f, signed16 fields
`-1, 32767, -32768`, later floats `2.0f, -2.0f, +0.0f, 3.25f`,
encodes into **exactly 26 bytes**:

    00 00 80 3f ff ff ff 7f 00 80 00 00 00 40
    00 00 00 c0 00 00 00 00 00 00 50 40

**This reference begins at bit 0 of a standalone payload.** No source
evidence yet establishes the enclosing network message header, which
may place its payload at a different bit offset. Do not equate this
26-byte example with a complete original network frame.

## Source-derived C++17 host implementation

`include/sin_compat/original_dddecisionmade_wire_bits_phase1799.hpp`
is a standalone host-owned codec of scalar payloads. Its types carry
no PE32 pointers or original callback addresses. It supports:

- exact float32 bit-pattern preservation and two's-complement s16
  scalar encoding at 32/16-bit widths, bit 0 first;
- strict 26-byte/4-byte source-typed payload decoding; the original
  x87 branch rules classify negative first floats as soft/hard reset,
  with unordered NaN taking the ordinary branch;
- read/write of these payloads embedded at **arbitrary host bit
  positions** with all neighboring bits preserved;
- refusal of truncated sources, unexpected bit lengths, missing
  output capacity, integers outside the signed16 range or a negative
  first float that cannot be an ordinary record;
- transactional output and decode results, unlike some original x86
  overflow/error paths that can advance a bit cursor before failure.

Host-only checks are intentionally stricter than the real server
writer. The original source has no established safeguard against a
native 32-bit integer being narrowed to 16 wire bits, and no guard
against a negative ordinary record firstFloat being interpreted as a
control message. The replacement explicitly refuses both cases.

The codec **does not claim the Source engine message ID, message
reliability, sign-on state, framing, bitbuffer object layout, or
runtime decoder registration**, even though its typed field payload
matches the nine audited scalar routines.

## Two separate host regression executables

`tests/test_original_dddecisionmade_wire_bits_phase1799.cpp`:

- canonical exact-byte 26B payload and 4B control values;
- 10,000 deterministic source-shaped random records, preserving
  float bit patterns, including nonstandard NaN payload bits;
- 32 unaligned start-bit offsets with prefix/suffix bit preservation;
- 16-bit sign extremes, -0.0f, control threshold handling,
  negative infinity, malformed lengths and deliberately forged
  control-first 208-bit payloads;
- bounded input-buffer lengths, transactional failure under
  insufficient output and overflowed bit-capacity arguments.

`tests/test_original_dddecisionmade_wire_bridge_phase1799.cpp`:

- feeds Phase1798 original full-history and Phase1797 original quick
  sender *typed plans* through the new bit-payload writer and reader;
- converts the unpacked typed values into the existing Phase1796
  client host record reader, preserving 32-byte native layout and
  source soft/hard clearing/active slot logic;
- checks older records ascending, newest actives descending,
  prior client record removal, quick-send retention, and NaN;
- runs another 2,500 deterministic full-history source-shaped tests.

The isolated new CMake subtree under `research/tests/phase1799/`
compiles both without touching `pc/independent_slot0/CMakeLists.txt`
or triggering its unusually broad legacy CI graph. Public CI checks
the original-free audit, both GCC/Clang, Clang sanitizers and
MSVC Win32 x86. Proprietary DLLs are never uploaded to CI.

### Verification already achieved locally

- Exact original client and server whole-file SHA: pass.
- Nine whole original helper function fingerprints: pass.
- 23 opcode witnesses and seven rel32 call-site target checks: pass.
- Standalone codec GCC `-Werror`: pass.
- Standalone codec Clang ASan + UBSan: pass.
- Standalone 10,000 record tests and 0–31 unaligned positions: pass.
- Phase1797/1798 bridge compilation/tests are additionally gated by
  GitHub Linux/Windows CI. Do not report those pass until verified.

## Running

Public original-free:

    python3 research/tools/audit_sin_original_dddecisionmade_wire_bits_phase1799.py --self-test
    cmake -S research/tests/phase1799 -B build-phase1799 -G Ninja
    cmake --build build-phase1799 --parallel
    ctest --test-dir build-phase1799 --output-on-failure

Private exact original source proof:

    python3 research/tools/audit_sin_original_dddecisionmade_wire_bits_phase1799.py --client /private/client.dll --server /private/server.dll

## Next verified blocker

Trace the original game message begin/end wrappers (`0x221E86D0`,
`0x221E8720`) into their actual engine interface and bitbuffer
ownership. Only after original 2006 engine-side framing, message-ID
selection and recipient dispatch have been independently established
should this payload codec be used to build a complete original
network message. Neither game boot nor the Android/Quest 3 port is
proven by this source-only host test.
