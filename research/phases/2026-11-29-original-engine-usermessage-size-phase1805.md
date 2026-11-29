# Phase1805: original engine.dll validates user-message payload size via ServerGameDLL003

## Source and objective

The owner-provided unchanged 2006 PE32 engine.dll and server.dll establish
a concrete original engine-to-game DLL interface interaction that was
previously not connected to the reconstructed message path.

- Original engine.dll: image base 0x20000000, SHA-256
  f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81
- Original server.dll: image base 0x22000000, SHA-256
  568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

The owner-private auditor pins original whole images and these complete
method bodies or explicit small callsite windows:

| Original role | VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| engine message-end validator | 0x2016A8C0 | 260 | da7c20a1e229b5dc36b0bad6329c5163563b9535305ddb25e2198f69d3d3c10b |
| engine acquisition callsite for ServerGameDLL003 | 0x2015E04D | 24 | 75764fed68f6cc8f6a97aad4e556289c3272aabbb6af54a4633634a292d89318 |
| server GetUserMessageInfo vtable method | 0x221E7C80 | 81 | 8c35de3ff69781c708df928862510e1c0ac14bfe879663a98abc61a254f43660 |
| server ID validity thunk | 0x220227A0 | 5 | ec6c3f13a9d75f74eccb682487250154c24cc858d6a44c5acf257d0c401f950d |
| server registered-name accessor | 0x220224C0 | 62 | 6284546a012d4604e32e234f6fddcfb31cbc10f927bd7b2fbea04ebf3c2808cd |
| server registered-length accessor | 0x22022760 | 49 | dccbdfe7701ddefdd37c76072ac78e670d930e45c5fd017ae4560b313d1f0d65 |

Additionally the server original fixed factory 0x221E7630 has an exact
six-byte opcode witness; it returns singleton 0x22510650. Its
on-disk vptr is 0x22442EFC, and **vtable byte offset +0x70**
contains exact original 0x221E7C80.

## Direct original engine loading relationship

At original engine 0x2015E04D the executable requests the original
string **ServerGameDLL003** from the game DLL's CreateInterface factory
and stores the resulting singleton at engine global **0x203E4484**.
The original engine's message-end validation at 0x2016A8DB
loads **that same global** and calls its vtable +0x70. This proves
that the metadata callback is supplied by the actual registered
ServerGameDLL003 interface and is not an unrelated Source SDK guess.

The server-side source GetUserMessageInfo method 0x221E7C80
uses original registry pointer global **0x224DB198**, validates an ID
with 0x220227A0, retrieves its registered string via 0x220224C0,
copies that name into the engine-provided buffer using its length,
obtains the registered signed length via 0x22022760 and writes it
to the caller's length output.

For this engine call, the byte name buffer has capacity **256**.
The original entry calls the registered name and size by numeric
ID; this does NOT establish any particular retail DDDecisionMade ID.

## Source-proven end-of-message size semantics

The engine has retained the user-message payload bit count. It
converts this into a BYTE count as:

    payloadBytes = (payloadBits + 7) >> 3

It asks ServerGameDLL003 +0x70 for the ID's name and registered
length. On lookup failure it returns -1 without sending this
message. It then distinguishes two cases:

- **Variable length -1:** accept a payload of at most **255 bytes**.
  More than 255 rounded bytes returns -1. Zero bytes is accepted
  by this validator, though specific game handlers may not accept
  an empty message.
- **Fixed length N:** accept **if rounded byte count == N**;
  otherwise return -1 and emit a diagnostic. In particular,
  it does not demand that payloadBits == N*8 at this boundary.

This explains why the exact original DDDecisionMade declarations in
both modules have signed length -1: Phase1799's ordinary record is
208 bits / 26 bytes, but a soft or hard reset is 32 bits / 4 bytes.

A seven-bit payload is rounded to one byte and passes the
generic one-byte source declared-size check. A nine-bit payload
rounds to two bytes and fails it. This is a byte-size validation
contract, not proof that any particular game message intentionally
uses a fractional-byte payload.

The original SVC_UserMessage frame is still a separate Phase1801
5-bit type / 8-bit dynamic ID / 11-bit bit length / N-bit payload.
Its 11-bit field alone does NOT supersede the engine's stricter
255-byte variable-length limit. These remain *one message* lengths,
not a complete network packet.

## Implementation and verification

- Header: original-free source-shaped ServerGameDLL003 name and size
  query, byte-rounded engine end validator and transactional
  SVC_UserMessage payload finalizer. It never uses an original
  DLL pointer in the host process.
- Tests: all **39 Phase1804** registered source metadata records,
  19 variable-length and 20 fixed-length registrations; exact
  fixed-size equality including zero and fractional-byte boundaries,
  variable 255-byte cap, unknown ID, integer overflow, null buffers,
  rejection without modifying output, and 7,506 source-shaped
  DDDecisionMade frames from three synthetic ID ranges.
- Read-only private original PE32 auditor: complete original DLL
  hashes, original function hashes, original interface vtable+0x70,
  original loader global, relative call targets, and exact
  bit-to-byte conversion and 255-byte compare witnesses.
- Original-free public CI: counterfeit rejection, GCC -Werror,
  Clang ASan/UBSan, inherited Phase1803–1804 regressions,
  Ninja/CMake CTest and native MSVC Windows Win32.
  Exact GitHub-hosted CI success is a separate pending gate.

### Reproduce

    python3 research/tools/audit_sin_original_engine_usermessage_size_phase1805.py --self-test
    python3 research/tools/audit_sin_original_engine_usermessage_size_phase1805.py --engine /private/engine.dll --server /private/server.dll
    cmake -S research/tests/phase1805 -B /tmp/sin-phase1805 -G Ninja
    cmake --build /tmp/sin-phase1805 --parallel
    ctest --test-dir /tmp/sin-phase1805 --output-on-failure

## Remaining unknowns

The original runtime's actual user-message numeric ID assignments
and how prior registrations affect them remain unverified. Source
netchannel framing, packet reliable delivery and sequencing, authentic
game-initialization callbacks, original engine execution with
replacement game modules, Windows level execution, and Android/Quest 3
porting remain separate unproven milestones.

This change must not enable real networking or game execution. No
commercial original DLLs, original executable code or game content
are uploaded into the public repo or GitHub Actions.
