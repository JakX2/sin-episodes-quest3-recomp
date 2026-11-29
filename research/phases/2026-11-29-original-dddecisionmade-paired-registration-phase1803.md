# Phase1803: original 2006 PE32 DDDecisionMade paired variable registration

## Why another source boundary is necessary

Phase1799 authenticated the 32-bit and 208-bit scalar payload formats.
Phase1800 authenticated the server's named MessageBegin/End wrapper.
Phase1801 authenticated the original engine SVC_UserMessage header as
5-bit type 23, 8-bit dynamic message ID and 11-bit payload *bit* length.
Phase1802 authenticated original engine-to-client callback dispatch.

This phase closes a distinct registry metadata gap. The **server DLL
and client DLL independently register DDDecisionMade with a signed
length of -1**. The registration metadata is compatible with the
4-byte control and 26-byte record payloads, and is not an indication
that either original DLL registers DDDecisionMade at a fixed numeric
user-message ID. The exact original runtime registration order and
numeric IDs have NOT been established.

### Private original PE32 evidence

Unchanged original files:
- server.dll, image base 0x22000000, SHA-256
  568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
- client.dll, image base 0x24000000, SHA-256
  6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

| Observed original source | Server DLL | Client DLL |
| --- | --- | --- |
| Source registration callsite | 0x222CFE96 | 0x2420F8E6 |
| Registry singleton global | 0x224DB198 | 0x243010A8 |
| Name literal | 0x2245CA7C | 0x242ADFAC |
| Thiscall registration function | 0x220229A0 | 0x241D0280 |
| Registration function size | 181 bytes | 181 bytes |
| Original callsite (18B) SHA-256 | 1444b045df1a6700f95178cf49719fab54acfe088654fca0cfb312d9c598c870 | 851564870ef542771365534941e0ba1cb4973ac64c4e565dad7e5ee2af9d6871 |
| Whole original function (181B) SHA-256 | d99368e6fec6bb5dd5e69d0ce529ffd7714e1ddc43e41b16115f945770958101 | 83936db6e01de173dcc9496262ad5a2747f016ebd82377dd1dbbdd13151360f0 |

The callsites explicitly load their respective registry globals into ECX,
PUSH -1 followed by PUSH the address of literal "DDDecisionMade",
and CALL the respective 181-byte registry insertion routine. The
private exact original audit validates every operand and relative
target directly from both original DLLs.

The original registration method pushes an allocation size of
**0x1C = 28 bytes**. It stores the second caller argument, here -1,
in descriptor +0, and the message name pointer in descriptor +4.
It clears DWORDs +8, +12, +16, +20 and +24. The indexed registry uses
**24-byte entries** and stores the descriptor pointer at entry+0x14.
The original duplicate-name path issues a warning and nevertheless
continues; the host model deliberately refuses duplicate names
rather than mirroring the original unchecked behavior. These are
original **MSVC x86 structures**, not Android pointers.

The source metadata alone does not establish how the original engine
assigns user-message IDs, nor does the -1 sentinel prove exactly how
every other possible fixed-length message is validated by retail code.

## Host-only compatibility model

- A source-sized 28-byte descriptor image and 24-byte registry slot
  image composed of inert 32-bit words. No original PE address is used
  as a process pointer.
- Separate host server/client name registries with explicit dynamic
  8-bit IDs, case-sensitive full string identity, signed declared
  length, duplicate refusal and bounded registration.
- For DDDecisionMade only, require the identical source name and -1
  declared length on both sides, plus an **explicit host-supplied ID
  match**. No numeric retail ID is presumed. Then permit exactly
  the two earlier authenticated payload sizes of 32 and 208 bits.
- Stage the exact Phase1799 scalar payload into an isolated Phase1801
  SVC_UserMessage frame, preserving output on invalid metadata or
  encodings; do NOT create a Source netchannel/UDP packet.
- The model is host-safety oriented and is not a replacement original
  retail registry or an engine SDK claim.

## Regression coverage

- Source-locked descriptor offsets, native structure sizes, registered
  literal name, and both module metadata records.
- No binding before registration; invalid names, out-of-range length,
  duplicate name/ID; absent metadata; differing IDs; fixed-length
  mismatch; malformed signed-16 record; transactional refusal.
- Two arbitrary **synthetic** host-registered message IDs, 71 and 193,
  exercising the original 4-byte controls and 26-byte records.
- 2,500 hard reset + ordinary-message pairs, **5,000 independently
  framed deliveries** through Phase1801 SVC and Phase1802 callback
  routing, checked against Phase1796 client record state.
- Original-free counterfeit binary rejection in hosted CI and owner
  private read-only source audit of both exact original DLLs.
- Dedicated isolated Linux GCC, Clang ASan/UBSan and native MSVC
  Windows Win32 CMake/CTest, including inherited 1801/1802 tests.

### Reproduce

    python3 research/tools/audit_sin_original_dddecisionmade_paired_registration_phase1803.py --self-test
    python3 research/tools/audit_sin_original_dddecisionmade_paired_registration_phase1803.py --server /private/server.dll --client /private/client.dll
    cmake -S research/tests/phase1803 -B /tmp/sin-phase1803 -G Ninja
    cmake --build /tmp/sin-phase1803 --parallel
    ctest --test-dir /tmp/sin-phase1803 --output-on-failure

The owner-provided original functions and callsite hashes were
independently checked before committing. Hosted exact-commit Linux
and Win32 integration must be checked before being reported as green.

## Further limits

No real original client/server DLL code is executed; no original
engine runtime, registration-order capture, Source netchannel,
recipient routing, packet reliability, replacement module,
Windows gameplay, Android engine or Quest 3 boot has been proved.
All retail enablement remains gated off. The commercial original
binary bytes are never committed to public GitHub or Actions.
