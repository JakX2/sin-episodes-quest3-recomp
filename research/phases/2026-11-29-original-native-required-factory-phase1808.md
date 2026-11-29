# Phase1808: native x86 Windows full required interface-query Init prefix

## Purpose and exact boundary

Phases 1806–1807 proved that two SYNTHETIC native Win32 DLLs can be
loaded by the Windows loader, export CreateInterface factories, accept
source-authenticated native THISCALL arguments, and expose message
interface methods at correct virtual table byte offsets.
Phase1807 invoked only the FIRST original factory query from Init.

This phase extends those same test-only x86 interfaces through the
entire Phase658 *required interface acquisition prefix*:

- server ServerGameDLL003 Init at original VA 0x221E7640,
  875 bytes, complete original SHA256
  abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680
- client VClient011 Init at original VA 0x240FE0E0,
  1220 bytes, complete original SHA256
  14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db

The 16 server and 21 client exact required interface names,
source callsite VAs, original global storage labels and
engine-versus-filesystem-factory provenance are ALREADY independently
source-authenticated and implemented by Phase658, documented in
research/phases/2026-11-23-original-module-init-phase658.md.

The new DLLs and test EXE compile/link exactly the same existing
src/original_module_init_phase658.cpp query manifest. They do
not invent a second list of interface names.

## Real x86 interface test, but synthetic-only modules

The new Win32 DLLs are named sin_phase1808_stub_client.dll and
sin_phase1808_stub_server.dll. They MUST NOT be renamed retail
client.dll or server.dll or installed into the game directory.

Their exports and test-only object shape:
- Undecorated CreateInterface with CDECL factory argument/result.
- Client VClient011 native THISCALL Init virtual slot0: 3 stack DWORDs.
- Server ServerGameDLL003 native THISCALL Init virtual slot0:
  4 stack DWORDs, with separate filesystem factory as arg3.
- Client message dispatch remains at vtable +0x84 (slot33).
- Server user-message metadata remains at +0x70 (slot28).

The client Init stores its original-source globalvars pointer as
an inert HOST-OWNED token before the first factory query, then
invokes all 21 required engine factory versions in exact order.
The server Init invokes all 16 required factory versions with
VFileSystem012 routed specifically through the third-argument
filesystem factory. For each query, a host scratch record
preserves the source storage VA label and native pointer token
BEFORE checking null, reproducing the Phase658 store-before-test
logic without touching any original DLL global address.

Missing first/middle/last required versions stop the subsequent
factory requests. Correct source provenance and queried names
are checked by an independent test callback in the test EXE.

**Both native Init implementations ALWAYS return failure**, even
if all 37 required queries were successful. The original methods
still have later VSoundEmitter001 connection, material hardware
config, entity/game systems and shutdown work not reconstructed
here. Server original globalvars is intentionally NOT marked stored
at this point, because it is written only AFTER the emitter gate.

## Dedicated regression

A real native Windows x86 test EXE calls:
LoadLibraryA, GetProcAddress(CreateInterface), versioned factory,
native virtual Init, custom host engine and filesystem factory,
then FreeLibrary.

The test checks:
- 21 ordered client calls, 16 ordered server calls.
- All required names and correct engine/filesystem provenance
  against the canonical Phase658 source manifest.
- Native CDECL callback order and correct x86 virtual slot0 arguments.
- Null failures at first/middle/last query, no extra callbacks.
- Explicit original source-global storage labels, pointer tokens and
  null-result preservation in host scratch records.
- Client pre-query globalvars token and deferred server globalvars.
- No callbacks for host-invalid factory or globalvars arguments.
- Retained message vtable positions, synthetic 24B bit reader,
  and source-only synthetic ID71.

The Linux original-free gate reruns the existing Phase658 37-query
source auditor self-test, Phase1807 Init slot0 self-test, and the
Phase1805 message validation test. Windows builds both new DLLs and
the EXE with MSVC Win32 and runs CTest, uploading ONLY the newly
compiled synthetic test binaries, never original game files.

Owner-private original-only audit, never hosted on GitHub Actions:

    python3 research/tools/audit_original_module_init_phase658.py --server /private/server.dll --client /private/client.dll

Native test command:

    cmake -S research/tests/phase1808 -B build-phase1808 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1808 --config Release --parallel
    ctest --test-dir build-phase1808 -C Release --output-on-failure

## Remaining boot gates

The original 875B/1220B Init methods are not fully reconstructed.
VSoundEmitter001 vtable slot0, client MaterialSystem076 hardware-config
slot+0x20, additional subsystem and game entity registration and
shutdown order are not executed. This is native x86 ABI smoke,
not original game-engine startup, map boot, player spawn, live network
transport, Android or Quest3 execution. All retail enablement
remains disabled until those missing interfaces are completed
and tested under an owner-held original Windows engine.
