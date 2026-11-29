# Phase1802: original 2006 engine.dll receive into client.dll DDDecisionMade

## Original PE32 source and exact function identities

The owner-provided unchanged original files are **engine.dll** (SHA-256
f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81,
base 0x20000000) and **client.dll** (SHA-256
6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d,
base 0x24000000). They have been independently audited as PE32 x86. No
commercial DLL, original code bytes or binary inputs enter this repository.

Eight complete original function SHA-256 identities are checked in the
read-only owner-only auditor:

| Original function | Address | Size | Full SHA-256 |
| --- | --- | ---: | --- |
| engine SVC_UserMessage::ReadFromBuffer | 0x200FB9B0 | 126 | 2f5fec30743488257d7cf70807d19660e5eb16c0736c350562072d1eedddc534 |
| engine SVC_UserMessage::Process | 0x20005260 | 12 | 009bff498d41be5e265a3e77a4ae4852a37cbf3f6c610fca459f38d327071cbf |
| engine client-state user-message handler | 0x20123FA0 | 58 | 5e9daddd949c8e629e2c597037bdd12fd00188977a470d6425f9b3f41a335818 |
| client DispatchUserMessage wrapper | 0x240FDCD0 | 11 | 752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef |
| client message registry dispatcher | 0x241D0000 | 217 | d4787460e846e3dc15fa05d6ae377a0a31e8635f666fc70ae06d212a0234fbdb |
| client callback registration | 0x241CFF70 | 135 | 45f4353a22f774025319241dfd9cdf9b7bf576593c49ea7c4910b304c173a21d |
| client DDDecisionMade hook registrations | 0x241FAC90 | 234 | e8d18d75c634b4e3a479db3d9e63b0af21ad666a95730183fbfd7c304b01b10e |
| client DDDecisionMade callback thunk | 0x241FAC60 | 16 | dcf7d0e10866bf9fbdf977cbc85b89a9b1e6ee994969b6c66a1e2a6efe0a5c99 |

## Actual original receive call graph

1. Original engine SVC_UserMessage::ReadFromBuffer reads 8-bit message
   ID and 11-bit payload length from bf_read, then copies **SIX 32-bit
   words** (24 bytes) into the netmessage's saved reader at +0x18.
   Only afterward does it advance the original enclosing bit cursor
   by the payload BIT count. This distinction matters for combined
   messages and overlapping callback readers.
2. SVC_UserMessage::Process calls client-state virtual **+0x58**.
   Original client-state 0x20123FA0 forwards SVC+0x10 message ID and
   the **address of the saved reader at SVC+0x18** through the engine
   game-client interface's virtual **+0x84**.
3. Original client.dll vtable entry at 0x24296CF0 points to
   **0x240FDCD0**, which reads original registry global
   **0x243010A8** and tail-jumps to original **0x241D0000**.
4. Client registry dispatcher checks ID against registry+0x14 count,
   uses **24-byte descriptor stride**, resolves entry+0x14 callback
   descriptor, and then loops the descriptor+0x14 callback count,
   invoking CDECL function pointers stored at descriptor+0x08.
   Critically, it copies all 24 original bf_read bytes **before each
   individual callback**. Each callback begins at the same bit cursor.
   The original returns false for invalid IDs/missing descriptor;
   a valid descriptor with zero callbacks returns true.
5. The client callback setup at **0x241FAC90** registers original
   literal **DDDecisionMade** at 0x242ADFAC with callback pointer
   **0x241FAC60** using original registration routine 0x241CFF70.
   That thunk calls the exact original decision reader 0x241FAB10
   already studied in Phase1796. Numeric message ID is DYNAMIC.

## Closed original VClient011 loader-to-network-dispatch chain

Direct original engine/client binary audit additionally proves the
*origin* of the interface pointer used in step 2 above:

- The original engine at 0x20023C8D invokes the client module's
  CreateInterface factory with **"VClient011"** from engine literal
  0x202A0E68, and stores the result in engine global **0x203E4010**.
- Original client.dll initializer 0x24268300 registers **"VClient011"**
  (literal 0x24296E28) with factory **0x240FD840** via original
  InterfaceReg constructor 0x24164160. Prior Phase657/Phase177
  authenticated the generic CreateInterface ABI separately.
- Exact original factory 0x240FD840 returns singleton **0x242FA4B8**.
  Its on-disk first DWORD is vtable **0x24296C6C**, and the function
  pointer at vtable byte offset **+0x84** is precisely original
  dispatch wrapper **0x240FDCD0**.
- Original receive client-state 0x20123FA0 uses the *same*
  engine global **0x203E4010** for its virtual +0x84 call.

The complete original-static relationship is therefore:
CreateInterface("VClient011") -> fixed game client singleton ->
original game-client vtable +0x84 -> original named message registry ->
registered DDDecisionMade typed callback. This is *static PE32 source
evidence*, not a claim that a replacement DLL has booted under the
retail engine. No original DLL function or vtable slot was invoked.

## Implemented original-free receive model

- Host-owned bounded payload reader with bit-level unsigned, signed16,
  and raw float32 reading. Unlike source bf_read's copied outer-limit
  state, it deliberately refuses overreads past the declared message
  payload. Original 24-byte PE32 pointers are never called/treated as
  host pointers.
- Dynamic ID/name client registry, missing descriptor distinction,
  valid empty callback lists and multiple CDECL-shaped void callbacks,
  each with an INDEPENDENT reader. Limits on IDs, names and callback
  count are host safety decisions, not claimed retail checks.
- Phase1801 validated frame reader advances the outer cursor BEFORE
  attempting callback dispatch. A valid unknown-ID frame consumes its
  bits and returns false; malformed/truncated frames leave cursor and
  output untouched.
- Tests: ID and duplicate-name refusal, no descriptor/empty callback
  behavior, two handlers beginning at identical cursor zero,
  unaligned fields, failed overreads, 2,500 mixed synthetic frames.
- End-to-end DDDecisionMade test: Phase1798 full-history replay ->
  Phase1799 exact original scalar payload -> Phase1801 original
  5+8+11-bit SVC framing -> Phase1802 original registry and copied
  reader -> Phase1796 original-shaped client record state. Tests
  six original-ordered frames, including both resets and active-slot
  restoration, then **1,000 full-history repetitions** with 6,006
  total client-callback invocations.

## Reproduction

    python3 research/tools/audit_sin_original_engine_usermessage_receive_phase1802.py --self-test
    python3 research/tools/audit_sin_original_engine_usermessage_receive_phase1802.py --engine /private/engine.dll --client /private/client.dll
    cmake -S research/tests/phase1802 -B /tmp/sin-phase1802 -G Ninja
    cmake --build /tmp/sin-phase1802 --parallel
    ctest --test-dir /tmp/sin-phase1802 --output-on-failure

Original-source read-only audit passed locally for all eight exact
functions. Standalone GCC and Clang ASan/UBSan receiver tests passed
locally. Hosted Linux and native MSVC Windows Win32 CI of the complete
integration must pass independently before it is marked verified.

## Strict remaining gates

No real DLL code is executed; no replacement DLL has been loaded under
the original engine. Source netchannel/UDP framing, reliability,
message registration order, recipient routing, runtime startup,
Windows gameplay, Android engine execution and Quest 3 VR remain
outside this proof. Retail network enablement remains disabled.
