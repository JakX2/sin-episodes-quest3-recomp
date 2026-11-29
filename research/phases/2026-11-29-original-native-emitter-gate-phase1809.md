# Phase1809: native Win32 x86 original VSoundEmitter001 initialization gate

## Scope and original 2006 PE32 evidence

Phase1808 proved native MSVC x86 synthetic DLLs can invoke ALL
original-source-authenticated required interface factory queries
(16 server, 21 client) in their exact original order. They stopped
BEFORE source original VSoundEmitter001 vtable slot0. This phase
continues exactly to that next source-confirmed virtual call.

The unchanged owner-provided original client.dll and server.dll have
whole-image SHA256s 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d
and 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
respectively. Both complete original Init method SHA256 identities
remain verified from Phase658:

- ServerGameDLL003 Init VA 0x221E7640, 875 bytes,
  SHA256 abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680
- VClient011 Init VA 0x240FE0E0, 1220 bytes,
  SHA256 14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db

Both original methods acquire VSoundEmitter001 through the
previously verified engine factory, store it into the original
source-side global and call virtual slot ZERO on that object
with the first Init engine-factory argument:

| Source gate | Server | Client |
| --- | --- | --- |
| Source VSoundEmitter001 global | 0x225721D0 | 0x2433F6E4 |
| Original source virtual[0] CALL instruction | 0x221E77E6 | 0x240FE320 |
| Source immediately checks BOOL-like return in AL | yes | yes |
| Original immediate failure exit | 0x221E79A1 | 0x240FE59E |

The original server ONLY writes its fourth Init argument
(global-vars pointer) to original global 0x22572190 after a
successful emitter gate, at instruction 0x221E780A.
The original client already stored its third Init argument
to original global 0x242FA458 BEFORE any required query.

The original source includes additional startup work after
both gates, even when the gates succeed. This phase does NOT
execute those unknown original engine or game-system calls.

The read-only owner-private Phase1809 auditor pins the two
whole original DLL SHA256 identities, two complete original
Init SHA256s, the exact source emitter literal addresses,
x86 virtual[0]/TEST AL/Jcc instruction windows, and original
server globals-store timing. It accepts NO untrusted original
binary substitutions. The small public mutation self-test
checks only invented bytes and synthetically edited headers.

## Native Win32 synthetic-only implementation

- Two newly compiled 32-bit Windows DLLs, named
  sin_phase1809_stub_client.dll and sin_phase1809_stub_server.dll.
  NEVER rename them retail client.dll/server.dll or install
  them into the commercial game directory.
- Both export the genuine CDECL CreateInterface factory. VClient011
  and ServerGameDLL003 retain their source-shaped x86 slot0 Init
  signatures and the verified message vtable positions
  client +0x84 (slot33), server +0x70 (slot28).
- All 21 client / 16 server required names and factory provenance
  are reused DIRECTLY from src/original_module_init_phase658.cpp.
  Each native DLL uses host scratch records with original source
  VA labels and x86 pointer tokens, never original memory addresses.
- Once all mandatory queries are nonnull, the source emitter object
  returned through VSoundEmitter001 is treated as a native
  SYNTHETIC test provider vptr. Its x86 THISCALL virtual[0] is
  invoked with the SAME original engine factory pointer. The
  test provider is constructed by our synthetic Windows test EXE.
  No original engine-owned pointer or retail code executes.
- Its bool-like return is tested. FALSE aborts without writing
  server globalvars; TRUE records a source-shaped server globalvars
  store. The client pre-query globalvars token remains recorded.
- Even on TRUE, both real synthetic Init virtual methods ALWAYS
  return failure, because later original startup and shutdown
  operations have not been reconstructed.
- The added SinPhase1809ReadTrace export is explicitly synthetic
  debug-only. It exposes the host-owned stage and source global
  labels for tests. The original game DLLs have no such export.

## Native regression

The Windows EXE actually calls LoadLibraryA, GetProcAddress,
CreateInterface, source-shaped native x86 THISCALL Init, all
37 original-specified engine/filesystem CDECL provider factory
callbacks, and the synthetic provider's native x86 THISCALL
VSoundEmitter001 virtual slot0.

Tests include:
- Full prefix then TRUE emitter, 21/16 query order, single callback;
- Full prefix then FALSE emitter, no premature server globals;
- Missing first, middle or emitter interface, no sound callback;
- Client globalvars early and server globalvars after emitter;
- Original VSoundEmitter001 global source label and pointer token;
- No callbacks for host-invalid factory or globalvars arguments;
- Client/Server message virtual offsets remain +0x84/+0x70;
- Native callback receives the actual original first Init factory
  pointer, never the independent filesystem factory;
- All synthetic Init returns are failure values even after success.

Linux CI checks source opcode witnesses using original-free fake
PE inputs and repeats earlier Phase658/Phase1805 regressions.
Hosted Windows uses MSVC Win32 and CTest, uploads ONLY newly
compiled synthetic test DLLs/EXE. No commercial binary bytes
are uploaded or executed.

### Reproduce

    python3 research/tools/audit_sin_original_native_emitter_gate_phase1809.py --self-test
    python3 research/tools/audit_sin_original_native_emitter_gate_phase1809.py --client /private/client.dll --server /private/server.dll
    cmake -S research/tests/phase1809 -B build-phase1809 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1809 --config Release --parallel
    ctest --test-dir build-phase1809 -C Release --output-on-failure

## Remaining boot gates

The next client-native startup boundary includes other original
instructions between the emitter gate and the optional
VMaterialSystemStub001 lookup. The Phase658 source establishes
the later VMaterialSystem076 vtable+0x20 hardware config request,
but a new test must not silently skip intervening source calls
while claiming original *full Init* equivalence.

The server continues into original game subsystem bootstrap and
event-resource registration. No real original engine initialization,
replacement game DLL, gameplay, network packet, level load, Android,
Quest 3 or VR execution is enabled or proved by this phase.
