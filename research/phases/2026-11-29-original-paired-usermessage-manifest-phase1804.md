# Phase1804: exact matching 39-message source registry initialization

## Original private binaries and complete function authentication

Source images are the unchanged owner-provided 2006 PE32 files:

- Original server.dll, image base 0x22000000, SHA-256
  568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
- Original client.dll, image base 0x24000000, SHA-256
  6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

The original 2006 game contains an entire per-module message declaration
routine, exactly **703 bytes** long on both sides. Each contains
**39 named registration callsites** of 18 bytes each, then one RET.
Both whole-method source SHA-256 identities are now audited, not just
a nearby string occurrence.

| Function / evidence | Server original | Client original |
| --- | --- | --- |
| Complete 703B initializer VA | 0x222CFC20 | 0x2420F670 |
| Complete 703B SHA-256 | bec80201e4bb1351f4b47714b5af8898b7f792e32507c3e6aa65bee3a5960261 | 714ff1f663b4a77241bf7f31fd5ab5df9579e9e8748912649d698e391c083f78 |
| Global message registry | 0x224DB198 | 0x243010A8 |
| Registration callee VA | 0x220229A0 | 0x241D0280 |
| Number of exact 18B registrations | 39 | 39 |
| Last instruction | RET | RET |

Every original registration callsite is parsed independently:
the original registry global is read into ECX, the signed 8-bit
declaration length is pushed, the original name literal address is
pushed, and the relative CALL is checked to the pinned 181-byte
registration helper from Phase1803. The compiler emits one alternate
argument order for **ArenaMode at entry 20** (PUSH length first,
then load ECX), verified on both sides. Each original rdata name
pointer is dereferenced read-only and compared to the exact catalog.

The two complete source sequences match on every entry's exact name,
length, and relative position. There are **19 original variable
length (-1) declarations**, **20 fixed length declarations**, and
**39 distinct names** on EACH side.

The common catalog is:

    research/catalog/original_paired_usermessage_manifest_phase1804.json

It includes original callsite VAs and every name/declared size. These
are normal source-derived metadata records, not copied commercial
executable bytes.

### Dynamic difficulty entry

DDDecisionMade is at **zero-based sequence index 35 of 39** in both
original routines, immediately after DDAdvisorsUpdate and before
DDDecisionsPerf, with length -1 on both sides.

**Important boundary:** Sequence position 35 is NOT evidence that
the original network wire ID is 35. Other registration operations,
initializer ordering, engine-side mapping and runtime state are still
unverified. Nothing in this phase hardcodes the retail message ID.

## Host model and tests

The constexpr 39-entry C++ source-shaped declaration table is
validated against the JSON original research catalog in the public
Python self-test. A separately built private original PE32 auditor
verifies the entire source function hashes, each of **78** callsites
(39 per DLL), both original registry globals, original literal name
bytes, every declared size and every registration rel32 target.

C++ tests create two fresh host-owned registries transactionally,
with an EXPLICIT hypothetical starting ID. They check all 39
declarations and that corresponding server/client host entries have
matching names and declared sizes. The tested starting host ID
offsets are 0, 100 and 217, which yield deliberately synthetic
DDDecisionMade IDs 35, 135 and 252. These IDs are HOST FIXTURES
only and are not claims about the commercial 2006 engine.

A total of **7,506** exact Source-shaped host SVC_UserMessage
deliveries pass through the inherited Phase1801/1802 framing and
callback boundary, covering control and 208-bit record payloads,
all three arbitrary host offsets, the original 255-ID upper bound,
and metadata mismatch/transactional refusal tests.

Original-free CI exercises JSON/C++ synchronization, fake original
rejection, GCC/Clang sanitizer tests, isolated Ninja/CTest, and
native Windows MSVC Win32. The owner-private exact original audit
uses the unchanged originals read-only and does not upload them.

### Reproduce

    python3 research/tools/audit_sin_original_paired_usermessage_manifest_phase1804.py --self-test
    python3 research/tools/audit_sin_original_paired_usermessage_manifest_phase1804.py --server /private/server.dll --client /private/client.dll
    cmake -S research/tests/phase1804 -B /tmp/sin-phase1804 -G Ninja
    cmake --build /tmp/sin-phase1804 --parallel
    ctest --test-dir /tmp/sin-phase1804 --output-on-failure

## Limits and next step

No original engine initialization or native DLL is executed. The
39-message source order is proven, but original engine runtime
registry population, external/earlier registrations and the
numeric IDs on a real connection have NOT been proved.

To progress toward drop-in Windows DLLs, the high-value remaining
work is to trace engine startup registration and the real
CreateInterface/VClient011/ServerGameDLL003 initialization path
under the original executable, eventually loading reconstructed
Windows x86 game modules. A working synthetic SVC message is not
evidence of live map, player or VR boot. Android and Quest 3 remain
separate downstream milestones.
