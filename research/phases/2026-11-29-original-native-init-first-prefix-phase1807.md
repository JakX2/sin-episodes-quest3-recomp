# Phase1807: native Windows x86 first Init factory boundary for original game modules

## Source original method signatures (previously audited Phase658)

This phase uses the unchanged owner-held 2006 PE32 originals only for
read-only source audits. No retail DLL or game data is committed,
uploaded to CI, or executed. The synthetic Win32 DLLs MUST NOT be
installed in the original game directory.

| Original game module method | Original VA | Complete body size | SHA-256 |
| --- | --- | ---: | --- |
| ServerGameDLL003 Init | 0x221E7640 | 875 bytes | abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680 |
| VClient011 Init | 0x240FE0E0 | 1,220 bytes | 14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db |

The original server source method is vtable slot zero at original
0x22442EFC and returns with **RET 16**. It accepts four x86 stack
DWORDs after THISCALL ECX=this: engine interface factory function,
an unresolved second source argument, a SEPARATE filesystem factory
function, and a global-variables pointer. It starts by querying
**VEngineServer021** through its first engine factory. It returns
AL=0 on the original failure exit at 0x221E79A1.

The original client source method is vtable slot zero at original
0x24296C6C and returns with **RET 12**, i.e., THREE x86 stack DWORDs
after THISCALL: engine interface factory, unresolved second argument,
and global-variables pointer. Its first engine factory query is
**VEngineClient012**. It returns EAX=0 on the original failure exit
at 0x240FE59E.

The whole original factory-query acquisition-prefix research in
Phase658 is preserved at:

    research/phases/2026-11-23-original-module-init-phase658.md

That prior research establishes **16 mandatory server queries and
21 mandatory client queries**, plus special sound-emitter and material
configuration gates. This phase DOES NOT claim to reconstruct or
invoke the complete original initialization sequence or any of
those later gates. It exercises only the initial source-proven
request on each side.

## Native test-only modules

New MSVC Win32 DLLs, named
**sin_phase1807_stub_client.dll** and
**sin_phase1807_stub_server.dll**, each export the undecorated
CDECL CreateInterface factory. The supported names are
VClient011 and ServerGameDLL003 respectively.

The concrete native x86 classes have a genuine 4-byte vtable pointer
and method zero is source-shaped Init with its distinct THISCALL
argument signature. It invokes only the first required external
engine-factory request with the exact source version string and a
NULL return-code pointer. Then it **always returns failure**:
- server: bool false, original native AL=0, RET 16
- client: int32 zero, original native EAX=0, RET 12

The two classes also retain the separate source-proven message
virtual positions: client +0x84 (slot33) and server +0x70
(slot28), with all other slots explicitly named UNSUPPORTED.
Those placeholders are not callable substitutes for original
engine interface methods.

The native Win32 loader test actually loads both synthetic DLLs,
calls their exports, retrieves the vtable slot-zero function pointers
and invokes native x86 THISCALL using a test EXE callback factory.
It verifies the first requested names and factory provenance,
the DIFFERENT THREE-vs-FOUR DWORD stack conventions, that the
separate filesystem factory is NOT called before the first
engine interface, and that both functions still fail closed.
It then repeats the Phase1806 message vtable calls to detect
any accidental method-slot shifts. Actual original engine startup
and interface-provider objects are not present in the test.

## Original-private audit and public tests

The read-only original source auditor authenticates the unchanged
original client/server whole DLL SHA-256, both entire 875B/1220B
Init function SHA-256 identities, original vtable slot-zero
pointers, original first interface-name literals and argument
PUSH windows, and exact RET 12/RET 16 method epilogues.

Reproduce the original-free check on any platform:

    python3 research/tools/audit_sin_original_native_init_first_prefix_phase1807.py --self-test

Owner-private only:

    python3 research/tools/audit_sin_original_native_init_first_prefix_phase1807.py --client /private/client.dll --server /private/server.dll

Native MSVC x86:

    cmake -S research/tests/phase1807 -B build-phase1807 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1807 --config Release --parallel
    ctest --test-dir build-phase1807 -C Release --output-on-failure

Dedicated CI builds Linux original-free source checks and native
Win32 LoadLibrary tests. It uploads ONLY the synthetic test DLLs
and test executable. Hosted exact-head success must be checked
before being reported as green.

## Precise next engineering gate

The remaining work before loading a reconstructed module into the
original Windows Source engine is to continue beyond the first
query, preserve all original 16+21 mandatory engine interface
requests and source-side partial-global writes, perform genuine
sound-emitter and material-hardware virtual gates, and then
reconstruct the remaining Init methods' game subsystem startup
and shutdown behavior. None of those operations is enabled by
this synthetic fail-closed DLL.

The original Windows game is not yet runnable with replacement
game DLLs. Android, Quest 3, VR controller mapping and a playable
campaign remain downstream of real Windows initialization.
