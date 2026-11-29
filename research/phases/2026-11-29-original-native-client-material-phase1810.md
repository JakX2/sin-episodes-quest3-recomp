# Phase1810: original client Init CommandLine -textmode and material gate, native Win32

## Provenance and actual original PE32 instruction order

This phase continues the authenticated 2006 PE32 original
client.dll Init at VA 0x240FE0E0. The owner's unchanged source
client.dll SHA256 is
6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.
Its entire original 1220-byte Init body SHA256 remains
14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db.
No original retail binary or code bytes are committed or executed.

Phase1809 proved native test DLLs can invoke the original-shape
VSoundEmitter001 virtual slot0 at client instruction 0x240FE320
after all 21 source-required factory queries. Disassembly of
the original client verifies that the next client-side operations
are IN THIS ORDER, before the still-unimplemented Init tail:

1. At 0x240FE32A call the imported tier0 CommandLine function
   through the original 2006 PE32 IAT cell at 0x24276250.
   The original on-disk IAT cell points to the exact import
   hint/name record CommandLine at original VA 0x242F21F8.
2. On the returned command-line object, at 0x240FE339 call
   x86 THISCALL virtual byte offset +0x28 (slot 10) with the
   single literal string -textmode at original VA 0x2429694C.
   A non-null native EAX sets the original one-byte boolean flag
   at 0x2433F6FC to 1. Null does not abort initialization.
3. At 0x240FE347 call the original engine factory with
   VMaterialSystemStub001 at original VA 0x24296934, with
   null result-code argument. Store the result to original
   global 0x2433F6A0. A NULL result is OPTIONAL and proceeds.
4. At 0x240FE367 call the previously acquired
   VMaterialSystem076 object's x86 THISCALL virtual byte
   offset +0x20 (slot 8), passing
   MaterialSystemHardwareConfig012 from original VA 0x24296914
   and a null result-code pointer. Store EAX to original
   global 0x2433F6A4, THEN test it. NULL branches to the
   common original client Init failure exit at 0x240FE59E.
5. On nonnull hardware config, original retail code continues at
   0x240FE377 with additional original subsystem startup calls.
   This phase DOES NOT implement them or claim actual Init success.

A private read-only auditor checks the whole source PE32 SHA256,
entire original Init function SHA256, exact original imported
CommandLine name, all three original literal strings, command-line
call and virtual+0x28 opcode window, optional stub ordering and
required material virtual+0x20 / output-store / conditional failure
opcode window. Public CI uses only its fake-original rejection
self-test. The raw retail PE32 file never enters hosted CI.

## Native test-only Win32 client.dll-shaped interface

The new synthetic-only DLL is named
sin_phase1810_stub_client.dll, never client.dll.
Do NOT rename/install it in the retail SiN Episodes bin directory.

The DLL exports the original source factory name CreateInterface
for VClient011, but additionally exports two explicitly test-only
debug seams, SinPhase1810ConfigureCommandLine and
SinPhase1810ReadTrace, used solely by the native test EXE.

The VClient011-shaped x86 interface still has:
- exact native x86 THISCALL Init virtual slot0 with 3 stack DWORDs;
- the 21 original-required Phase658 engine factory queries;
- real native x86 VSoundEmitter001 virtual slot0 gate;
- original game message DispatchUserMessage at vtable
  offset +0x84 (slot33), with only synthetic ID71 supported;
- real synthetic CommandLine factory injection instead of loading
  tier0.dll. Native x86 command-line provider virtual+0x28 is
  invoked with the source literal -textmode and its nonnull
  result is stored in a source-labelled host-owned scratch flag;
- optional VMaterialSystemStub001 query, always recording its
  original 0x2433F6A0 storage label even for NULL;
- native x86 VMaterialSystem076 virtual+0x20 callback via the
  actual pointer returned by the required factory earlier,
  passing the hardware version name plus null return-code
  pointer, storing its pointer token or NULL to the source-
  labelled host-owned scratch field 0x2433F6A4;
- ALL remaining original client subsystem initialization,
  entity registration, shutdown and networking unimplemented.
  The synthetic native Init ALWAYS RETURNS EAX=0, including
  success of both source hardware and sound-emitter gates.

The source PE32 program's original global addresses are used
ONLY as inert numeric labels, never dereferenced or treated as
valid Win32 memory addresses. The test-specific callback/provider
pointers point solely to separately compiled synthetic test
objects in the Win32 EXE.

## Native MSVC x86 tests

A Win32 CTest executable actually invokes Windows LoadLibraryA,
GetProcAddress(CreateInterface), versioned native factory,
source-shaped native virtual slot0 Init, and real native x86
provider virtual methods.

Seven cases verify:
1. TRUE emitter, command-line textmode present, stub available,
   nonnull hardware, all callbacks in exact original order;
2. -textmode missing and optional stub NULL, both NONFATAL,
   required hardware still succeeds;
3. hardware virtual method returns NULL, stores null and aborts;
4. emitter rejects, so no command-line or material methods run;
5. original mandatory VMaterialSystem076 query missing, so
   no emitter/command-line/hardware method runs;
6. synthetic CommandLine() returns null (host safety refusal
   before later material calls; original code assumes valid);
7. synthetic command-line injection missing, host-safe refusal.

The test asserts 21 ordered Phase658 required interface queries,
emitter virtual call, CommandLine() native factory call,
CommandLine virtual+0x28, optional stub engine factory call,
hardware virtual+0x20, and retained message slot+0x84.

The original retail binary does not have any test-only
CommandLine injection export. This is native x86 ABI smoke,
not a replacement DLL or reproduction of every original
global side effect.

## Reproduction and limits

    python3 research/tools/audit_sin_original_native_client_material_gate_phase1810.py --self-test
    python3 research/tools/audit_sin_original_native_client_material_gate_phase1810.py --client /private/client.dll
    cmake -S research/tests/phase1810 -B build-phase1810 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1810 --config Release --parallel
    ctest --test-dir build-phase1810 -C Release --output-on-failure

Dedicated CI has public original-free source checks and native
Windows MSVC Win32 execution, uploading only newly compiled
synthetic test binary artifacts. Hosted exact-head success must
be checked before marking the native test complete.

Original client Init continues through numerous subsystems after
the required material hardware gate. The original server Init
similarly continues after its emitter gate through gameplay
registration. None of those remaining original runtime operations
has been reconstructed or executed here. No genuine game engine
startup, replacement game DLL compatibility, Windows map load,
player spawn, Android or Quest3 boot is proved.
