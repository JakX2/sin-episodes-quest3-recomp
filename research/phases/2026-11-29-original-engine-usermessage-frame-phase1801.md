# Phase1801: Source-authenticated original engine.dll user-message framing

## New original binary

The owner-provided Google Drive sin files/bin folder includes the 2006 PE32
engine.dll, size 3,543,040 bytes, image base 0x20000000, PE timestamp
2006-07-14 21:28:29 UTC. Complete original SHA-256:

    f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81

The original class RTTI identifies SVC_UserMessage. Its vtable begins at
0x2029BEFC. Selected original complete functions, verified by hashing
the unchanged original binary:

| Function | Original VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| SVC_UserMessage GetType | 0x20005240 | 6 | 7f32f9318a0651d8bad36d2c6c7c4d1f1e1f6cdd55569441515ed9d2eb076e14 |
| SVC_UserMessage WriteToBuffer | 0x200FB970 | 61 | 214465b091485b838a13e829277855222d50d8573f56ae047101537541bab453 |
| SVC_UserMessage ReadFromBuffer | 0x200FB9B0 | 126 | 2f5fec30743488257d7cf70807d19660e5eb16c0736c350562072d1eedddc534 |
| Engine UserMessageBegin | 0x2016A830 | 138 | f64ba85ab04257f5d40584d780b2118fc10be3bfdb866892fc3dd3c0376dbae3 |
| Engine MessageEnd | 0x2016A9D0 | 144 | 42e031554a01cadf995f23c8b678e4b0d3fb6b1a44fa0213c498182094f44e9b |
| Engine MessageEnd payload check | 0x2016A8C0 | 260 | da7c20a1e229b5dc36b0bad6329c5163563b9535305ddb25e2198f69d3d3c10b |

Original SVC vtable+0x10 points to ReadFromBuffer, +0x14 to
WriteToBuffer, and +0x1C to GetType. Original engine interface vtable
at 0x202C5184 has UserMessageBegin at +0xAC and MessageEnd at +0xB0.
This directly corroborates the game server.dll Phase1800 wrapper.
All source addresses are audit evidence only, not host-executable pointers.

## Source-proven SVC_UserMessage serialization

The original engine WriteToBuffer emits exactly these fields:

1. 5-bit netmessage type, GetType = 23 (0x17).
2. 8-bit dynamically registered user-message ID.
3. 11-bit payload BIT length, not byte length.
4. The raw payload, of exactly the specified number of bits.

The engine bitwriter at 0x200081D0 writes bits low-first and supports
unaligned starting positions. Original engine MessageEnd computes
ceil(payloadBits/8) and rejects user messages over 255 bytes, despite
the wire length field being able to represent up to 2047 bits.

| DDDecisionMade | Original payload | SVC header | Single serialized SVC message |
| --- | ---: | ---: | ---: |
| Ordinary record | 208 bits = 26 bytes | 24 bits = 3 bytes | 232 bits = 29 bytes |
| Soft reset | 32 bits = 4 bytes | 24 bits = 3 bytes | 56 bits = 7 bytes |
| Hard reset | 32 bits = 4 bytes | 24 bits = 3 bytes | 56 bits = 7 bytes |

These are single-netmessage sizes, NOT a Source netchannel/UDP packet.
There is no invented enclosing packet, routing or reliability field.
A netmessage can start at any bit offset in a larger bitstream.

Phase1800 used synthetic registry ID 391 to demonstrate dynamic lookup;
this engine's eight-bit field cannot encode that ID. The Phase1801
host-only encoder refuses values above 255 instead of truncating,
without claiming that retail code contains the same guard.

## Implementation and tests

- Original engine-framing C++17 header: bounded 5+8+11-bit
  read/write, IDs 0..255, payloads 0..2040 bits, strict available-bit
  limits and transactional failure, preserving prefix/suffix bits.
- C++ tests: golden original-shaped header F7 08 1A at synthetic
  ID 71 and 208 payload bits; aligned and unaligned 0..31 positions,
  joined message boundaries, 255-byte limit, invalid IDs, malformed
  headers, truncation, and 10,000 deterministic mixed round trips.
- Integration regression: Phase1798 full-history plan to Phase1800
  named Begin/End, Phase1799 208/32-bit payload, Phase1801 engine
  frame and Phase1796 client reader. Six original-ordered frames,
  ID/recipient checks and malformed-delivery refusal. Recipient
  is an explicit host-side delivery label and is NOT on this wire.
- Read-only private original PE32 auditor: whole binary SHA, six
  complete function hashes, SVC and engine vtable relationships,
  byte-level disassembly witnesses and original byte-limit branch.
  Public CI does not contain the commercial original DLL.
- Dedicated isolated Linux GCC, Clang ASan/UBSan, and MSVC Win32
  workflow, Ninja/CMake CTest, plus inherited Phase1799/1800 tests.

### Reproduce

    python3 research/tools/audit_sin_original_engine_usermessage_phase1801.py --self-test
    python3 research/tools/audit_sin_original_engine_usermessage_phase1801.py --engine /private/engine.dll
    cmake -S research/tests/phase1801 -B /tmp/sin-phase1801-build -G Ninja
    cmake --build /tmp/sin-phase1801-build
    ctest --test-dir /tmp/sin-phase1801-build --output-on-failure

Locally PASS: exact private original PE audit, GCC standalone,
Clang ASan/UBSan standalone and Ninja CTest standalone.
Hosted CI and cross-component integration must be independently checked
at the branch commit before they are described as passing.

## Remaining integration gates

Not verified: real packet and netchannel record packing, sign-on
state, reliability, message sequencing, dynamic ID registry startup,
client engine dispatch invocation, real original Windows engine loading
replacement modules, map/gameplay execution, Android or Quest 3 boot.
No original engine bytecode is executed or published here.
