# Phase1828: make the hybrid Windows game-DLL boot observable at the actual engine-driven Init boundary

## What we have now, versus what is still missing

The project has independent native PE32 i386 game module proxies named
client.dll and server.dll. They export the original exact 2006
CreateInterface names and forward to owner-held original game DLLs
renamed to sin_original_client.dll and sin_original_server.dll.
The server also forwards its four original decorated grenade virtual
exports. These are real loadable DLL images produced on Windows by MSVC,
not simulated source-array classes.

Original DLL proxy forwarding is a useful way to START the game with
our independently compiled modules in the game's original engine.
It does NOT mean original gameplay has been decompiled or that the
replacement DLLs work without originals.

Earlier Phase658..1827 tests exercised source-authenticated interface,
math, game-event, ConVar, dictionary and AutoGameSystem reconstructions.
Those were mostly separate host-only synthetic callbacks, and none
proves a real Windows process actually called GameDLL Init, let alone
that GameDLL Init returned TRUE. The original factory method alone
does NOT prove engine startup reached the game code.

**Phase1828 adds an explicitly opted-in, SHA-authenticated native Win32
x86 witness at the real original engine-to-game DLL slot-zero Init
boundary**. On a private local original game process, it can record:
- When the engine actually invoked original VClient011::Init;
- When it returned and whether the ORIGINAL 1220-byte Init returned
  true or false;
- When the engine actually invoked original ServerGameDLL003::Init;
- When it returned and whether the ORIGINAL 875-byte Init returned
  true or false;
- Whether both were observed in the SAME process PID.

This is a test of original-backed Windows boot readiness,
NOT a finished original-free reconstructed client/server module.

## Source-authenticated exact game-DLL ABI

Unchanged owner-held entire original SHA256s:

    server.dll 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
    client.dll 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

Original server interface singleton at original VA 0x22510650
(RVA 0x510650) has a vtable pointer to 0x22442EFC
(RVA 0x442EFC). The first virtual slot is original 875B
ServerGameDLL003 Init at VA 0x221E7640
(RVA 0x1E7640), SHA256 of entire method:

    abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680

There are exactly **31 contiguous original native function-pointer
virtual slots** before the next original .rdata text literal.

Original client interface singleton at original VA 0x242FA4B8
(RVA 0x2FA4B8) has a vtable pointer to 0x24296C6C
(RVA 0x296C6C). Its first virtual slot is original 1220B
VClient011 Init at VA 0x240FE0E0
(RVA 0xFE0E0), SHA256 of entire method:

    14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db

It has exactly **48 contiguous original native function-pointer
virtual slots** before the next non-vtable data literal.
Earlier source work authenticated the GameDLL native call convention:
- Server original: THISCALL ECX=this, FOUR 32-bit stack args
  (engine factory, opaque second, filesystem factory, globalvars),
  returns native bool via AL, original RET 0x10.
- Client original: THISCALL ECX=this, THREE 32-bit stack args
  (engine factory, opaque second, globalvars), returns original
  integer bool-like 0/1 via EAX, original RET 0x0C.

The new source auditor also checks the unchanged whole original DLL
SHA256, complete original Init method hashes, singleton/vtable
locations, all original virtual slots and the first non-method
literal after each table.

## Design: one cloned vtable pointer, ORIGINAL method runs untouched

In our actual C-compiled x86 server/client proxy modules, the original
CreateInterface still returns the exact original object's pointer.
By default, the proxy forwards without any intervention.

If and only if a PRIVATE owner test explicitly sets
SIN_PC_INIT_WITNESS=1, and the original factory returns the exact
named original singleton:
- Authenticate the entire original mapped file ON DISK using Win32
  BCrypt SHA256 streaming, against the two known original full SHA256s;
- Verify the original CreateInterface object address equals the
  expected singleton RVA rebased to its loaded module;
- Verify the original vtable pointer equals the expected RVA and
  its original first slot equals the authentic Init method RVA;
- Verify the whole 31/48 pointer table is readable and the original
  object's first pointer field is writable;
- Copy the entire 31- or 48-entry ORIGINAL vtable into static
  host-owned memory within the independently built proxy image;
- Replace ONLY the COPY's slot zero with an x86 FASTCALL-based thunk
  that is BINARY compatible with the original THISCALL stack args;
- Atomically swap ONLY the original singleton's vtable pointer
  to our local copy via InterlockedCompareExchangePointer.

**The original game DLL's .text, .rdata and original virtual method
bodies remain untouched.** All other 30 server or 47 client methods
retain their original targets, and all methods see the same original
this pointer. The intercepted Init calls the ORIGINAL exact Init
function with original engine arguments, returns the ORIGINAL
result byte/word, and emits only true/false status (no source
pointers, process addresses, original binary dumps or private paths).

The owner can still run the original game with the exact normal
unmodified proxy forwarding by omitting the opt-in flag.
On an explicit proxy FreeLibrary unload, the witness restores the
original singleton's exact vptr if it still equals our local table,
avoiding an observer code pointer left in the original game object.

### Explicit risks and limits

- This is ONE opt-in vptr mutation in the original process, not a
  fully read-only diagnostic. It may interfere with another module
  that assumes a fixed singleton vptr or with a different hook
  installed concurrently. Use it ONLY in a disposable backed-up
  original Windows test copy.
- Concurrent virtual-call/hook lifetimes and other third-party
  vtable patches are not proven safe. The game process must be
  controlled by the owner. Never install on untrusted modules.
- Missing or altered on-disk original DLLs, wrong object/vtable
  slots, insufficient memory permissions or an already patched
  vptr all refuse hooking and keep original factory forwarding.
- The full SHA check only verifies the on-disk DLL file at
  the time of inspection, not immutable live process memory.
- A true original Init return is stronger evidence than
  original factory success, but alone does NOT prove a game
  map loaded, Blade spawned, or original-free client/server
  binaries have implemented the engine's behavior.
- Original x87 math bytes, dictionary constructors, late
  configuration BOOL gates, network, player/HUD, entity systems
  and entire original game decompilation remain unfinished.

## Native Win32 synthetic regression

The dedicated Phase1828 test builds the actual same observer source
as a native Win32 executable, using a distinct CMake-only
SIN_PHASE1828_TEST_HOST macro that is NOT enabled when compiling
production server.dll or client.dll.

It creates 31- and 48-entry fake x86 vtables and fake original
singleton objects and tests:
- Refusal of missing or wrong original DLL SHA/source object;
- Refusal when the supplied original slot-zero method mismatches;
- Installing valid synthetic x86 shadow tables;
- Checking EVERY non-Init native virtual method pointer remains
  equal to the original, including a real thiscall slot1 invocation;
- Invoking a real synthetic x86 client THREE-argument Init through
  the shadow table and preserving both true and false returns;
- Invoking a real synthetic x86 server FOUR-argument Init through
  the shadow table, preserving true/false and all argument values;
- Exact entry/result trace ordering and one original callback per call;
- Refusal of double installation;
- Correct restoration of the ORIGINAL object vptr and zero extra
  logging after an unhooked original Init call.

The existing proxy DLL smoke test continues to load BOTH actual
Win32 named game modules with synthetic original siblings and
exercises all original GetProcAddress exports. Thus the dedicated
workflow tests BOTH actual shipped PE32 modules and their new
opt-in Init witness, rather than only linking an abstract header.

No commercial SiN DLL/engine executable code or memory is part of
hosted CI and the workflow artifact contains ONLY independently
built original-free Windows proxy DLLs and the synthetic EXE.

## Owner original Windows game boot procedure

All commands are PowerShell on the owner's local Windows desktop.
Use a BACKED-UP disposable copy of original SiN Episodes (not the
retail installation). Do not upload original game files to GitHub.

1. Build from the branch or download the Phase1828 CI Win32
   compiled artifact of client.dll and server.dll. Its binaries
   contain only our new wrapper/diagnostic code, no original code.
2. Stage independently built proxy client.dll/server.dll beside
   their locally SHA-verified renamed original game DLLs, using
   existing owner-only reversible script:

       .\pc\windows_x86_proxy\Prepare-SiNWin32ProxyTest.ps1 -Action Check -GameBin "C:\SiNCopy\SE1\bin"

       .\pc\windows_x86_proxy\Prepare-SiNWin32ProxyTest.ps1 -Action Install -GameBin "C:\SiNCopy\SE1\bin" -ProxyBin "C:\Build\bin\Release" -DisposableTestCopyConfirmed

3. Launch the original executable on the same local game-copy root
   with the new optional authentic GameDLL Init witness:

       .\pc\windows_x86_proxy\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "C:\SiNCopy\SE1\bin" -GameExecutable "C:\SiNCopy\SinEpisodes.exe" -InitWitness -DisposableTestCopyConfirmed

   IMPORTANT: SinEpisodes.exe is merely an EXAMPLE filename.
   Use the EXACT original .exe located in the original private
   copy; no name or installed layout is inferred.

4. When the game exits, the owner launcher reads ONLY fresh
   per-PID local TEMP sin-pc-proxy-<PID>.log files and emits
   ORIGINAL_INIT_WITNESS for true/false server/client returns.
   It emits ORIGINAL_INIT_BOTH_OBSERVED only if BOTH original
   client/server game DLLs were armed and returned TRUE
   in the same actual process. That does NOT claim an
   original-free replacement DLL or playable map boot.

5. Restore only within the isolated disposable game copy:

       .\pc\windows_x86_proxy\Prepare-SiNWin32ProxyTest.ps1 -Action Restore -GameBin "C:\SiNCopy\SE1\bin" -DisposableTestCopyConfirmed

Do not publish original DLLs, executable images, raw owner RAM,
private process details or game installation paths. A summary
of non-sensitive original Init outcome and any engine error
strings is sufficient for the next source integration phase.

## Exact next milestone for independent reconstruction

After owner-observed original Init returns, use the native
witness to identify the actual boot failure when individual
original subsystems are replaced. The rebuilt independent
server.dll still needs the two mandatory complex
configuration-loader methods at original
0x221AD8A0→0x221AD3E0 and
0x22149B60→0x221498C0, full math + event + static
constructor lifecycle, and remaining engine gameplay callbacks.
Original client.dll still requires its full 1220B Init and
renderer/entity/prediction/HUD lifetime.

First independent Windows milestone:
original engine calls OUR reconstructed client/server Init,
returns actual success from reconstructed implementations,
then an actual original test level starts and spawns Blade.
That is NOT achieved by this original-backed hybrid witness.
Android/Quest 3 and VR remain downstream.
