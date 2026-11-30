# Phase1837: independently recompiled original server GetAllServerClasses live BSS pointer

## Source identity and evidence (owner-provided original PE32 file)

The owner confirmed real Windows gameplay with Phase1834 hybrid proxies. Original client/server Init returned TRUE in a real engine PID, and the owner explicitly reports normal gameplay and deliberate shutdown from the game menu (NOT an in-game crash). Phase1835 original VClient011 slot29 GetSpriteSize() was actually executed in PID 3060. Phase1836 original VClient011 slot5 GetAllClasses() and slot29 both were executed in PID 15916 with Init TRUE for both original DLLs. These facts are owner-side log evidence of incremental replacement, NOT independent client/server modules.

The original server.dll came from the user's connected Drive sin files/SE1/bin.zip, inspected privately. The original file contents are NOT committed to GitHub or shipped in CI.

Authenticated original SiN Episodes 2006 PE32 server evidence:
- Original unchanged 6,049,792-byte server.dll whole-file SHA256 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
- Original image base 0x22000000.
- Original ServerGameDLL003 31-entry vtable VA 0x22442EFC, complete 124-byte table SHA256 97e42f1905b28e6aad0e3de21473d12725c49b25980be4a5db285333774a8299.
- Original virtual slot INDEX 10 (zero-based) points to original VA 0x221E7C30, RVA 0x1E7C30.
- The ENTIRE six-byte original x86 function SHA256 1c1399619145a7557c82a9eaff844cfce9843307dfbcf92861c94fbd757494ac.
- Original six-byte instruction semantics: MOV EAX,DWORD PTR [0x22589050]; RET.
- This points to original runtime global RVA 0x589050, within original writable .data virtual section at RVA 0x4D6000, virtual size 0xCAB24 and raw file-backed size 0x68000. The global is at relative section offset 0xB3050, OUTSIDE the file-backed data. This variable exists and changes at runtime; it cannot be lifted as a static pointer constant.
- The user-provided 2004 Source SDK src_mod/public/eiface.h declares IServerGameDLL::GetAllServerClasses() as virtual slot index 10 for ServerGameDLL003, returning ServerClass*. The matching header supplies the method name; real original PE SHA+body supplies the actual 2006 semantics.

A local owner-original verification command is:
  py -3 research/tools/audit_sin_native_server_getallclasses_phase1837.py --server "D:\SiN-DisposableTest\SE1\bin\sin_original_server.dll"
The auditor prints hash/status only, not the original code or pointer contents.

## Production implementation, isolated and default-off

pc/windows_x86_proxy/src/init_witness_phase1828.c now includes the compiled native x86 FASTCALL-compatible (ECX this, unused EDX, zero stack args) sin_server_get_all_classes_recompiled(). It returns the CURRENT ServerClass* pointer loaded from original runtime global original_server_module_base + 0x589050 and never invokes the old original virtual method or dereferences the returned class list. One-time server-slot10-recompiled-called trace gives only a non-null status bit (1/0), not addresses or original memory dumps.

sin_phase1837_install_original retains full SHA checking of original on-disk server.dll, exact original singleton at RVA 0x510650, 31-slot vtable RVA 0x442EFC, Init RVA 0x1E7640 and now exact slot10 original RVA 0x1E7C30 and readable original global RVA 0x589050. If any gate fails the original vtable pointer is never replaced. The complete original vtable remains untouched: it is cloned into a static shadow table. Only slot0 (Init witness) and opt-in server slot10 differ when enabled. The original server method remains the default.

Owner opt-in for this single server method is SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES=1. The supported PowerShell switch -RecompileServerGetAllClasses requires -InitWitness. It preserves/restores the process environment and checks the same-PID source log for both role=server phase=server-slot10-recompiled-armed and role=server phase=server-slot10-recompiled-called before reporting ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED. If not observed it is NOT proven; this is not a game boot failure.

Both Phase1835/1836 independent client methods remain separately optional and compatible with the new server opt-in because client.dll and server.dll each hold their OWN static witness state in their own module. No source bytes are modified and the original server/client DLLs remain the authoritative owners of class-registration state.

## Original-free Windows regression

Native Win32 synthetic tester:
- Invalid original slot0/slot10 and unreadable BSS address reject with ZERO singleton mutations.
- Copies only the authenticated 31-slot fake original vtable, replaces exactly indices 0 and 10; original table unchanged.
- Actual x86 THISCALL virtual call through the new native getter reads a host-owned fake pointer variable; fake original server method returns a distinct marker, so incorrect original forwarding fails.
- Updated pointer and null are returned on subsequent virtual calls; one-time log emitted only once.
- Unmodified original server slot1 forwards, and all four stack arguments of original server Init remain correct.
- Restoring the native vptr reinstates the fake original server method.
- No-opt-in original Init witness leaves server slot10 untouched.

Source-only research/tools/audit_sin_native_server_getallclasses_phase1837.py --self-test additionally checks complete six-byte body SHA and all single-byte mutations; fake vtable SHA rejection, zero-filled .data boundaries and method RVA. Both Windows and Linux test paths carry these checks, using ONLY synthetic bytes and invented pointer values.

## Owner real Windows next-step (NOT YET OBSERVED FOR SERVER)

Game location remains exactly D:\SiN-DisposableTest. Current installed Phase1836 proxies already worked and have preserved originals.

After completely closing all SiN processes, download the NEW Phase1837 CI-built proxy ZIP, extract into your existing C:\Users\Dav\Desktop\sin-episodes-quest3-recomp-main PowerShell working folder and use the reversible upgrade in that folder:

  .\Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade -GameBin "D:\SiN-DisposableTest\SE1\bin" -ProxyBin ".\proxy" -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed

Then launch the already-staged engine, turning on all three original-supported native callbacks:

  .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -ObserveEngineModules -DisposableTestCopyConfirmed

Only original same-PID ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED would verify true real-engine invocation, in conjunction with any available client method witnesses. No reconstructed server Init, fully independent gameplay, Android or Quest3 boot is implied from this small hybrid pointer accessor.

The recurring unusual process exit value after deliberate game-menu shutdown is recorded but not diagnosed; do not describe the owner's smooth gameplay as crashing.
