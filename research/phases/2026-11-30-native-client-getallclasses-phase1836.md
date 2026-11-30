# Phase1836: exact original VClient011 GetAllClasses() rebuilt as a live hybrid x86 client virtual method

## Background: actual user runtime evidence

Phase1834 owner-side disposable Windows game copy at D:\SiN-DisposableTest executed the original engine with owner-retained original client/server DLLs and rebuilt Win32 proxy modules. Real server/client original Init both returned TRUE in one process and the owner showed working level gameplay.

Phase1835 then rebuilt native VClient011 slot29 GetSpriteSize() in the independently compiled client.dll proxy. The owner observed ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED in real game PID 3060, proving that the running Source 2006 engine actually called and returned from our native rebuilt method. The signed -1073741819 exit code was recorded after user-initiated quit; its faulting module remains unproven, not a basis for mislabeling the gameplay as a crash.

Phase1836 introduces a SECOND independently recompiled client virtual method while preserving working hybrid original-backed behavior.

## Exact owner-original 2006 PE32 evidence

Unmodified owner original client.dll full SHA256:
6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d

Original image base: 0x24000000; VClient011 singleton: 0x242FA4B8; full 48-entry VClient011 vtable: 0x24296C6C; SHA256 of 192-byte complete original pointer table:
9d28eccf91315f7a6ecc2394386d7b4077919d8649d34297a951eb7a1cafa664

Original virtual method index 5 (zero-based) points to:
VA 0x240FD990, RVA 0x0FD990.
The entire six-byte original x86 function body SHA256:
de7983e64b69321348f64408db25c7f2a4215cf4201e17d4e10eb2f43a64d41e

The complete six-byte function implements:
  MOV EAX, DWORD PTR [0x2433FD90]
  RET

Meaning: return the CURRENT 32-bit pointer in the original client's runtime global at RVA 0x33FD90, without modifying original game memory or dereferencing the returned object.

Importantly, the global is in the image's writable zero-filled .data/BSS tail (within virtual section size, beyond its raw file size). It is NOT file-backed. Copying an initial pointer value from the PE file or substituting a permanently cached pointer would be incorrect. The native replacement must read this live relocated original state on each invocation.

Matching Source SDK 2004 provided by the owner (src_mod/public/cdll_int.h) declares exact CLIENT_DLL_INTERFACE_VERSION "VClient011" and lists IBaseClientDLL::GetAllClasses(void) returning ClientClass* as virtual index 5, confirming its ABI/name. The original game's six-byte behavior is independently anchored to SHA-pinned PE bytes rather than inferred solely from the SDK.

## Production implementation and boundaries

The same REAL production Win32 client.dll proxy source (pc/windows_x86_proxy/src/init_witness_phase1828.c) now implements a native x86 FASTCALL THISCALL-compatible sin_client_get_all_classes_recompiled() with no explicit stack arguments. It reads a pointer from the verified original module's relocated BSS global at each call and returns that pointer unmodified.

An independent owner-only opt-in flag SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES=1 installs the replacement for client slot5 in the existing shadow vtable, only if ALL conditions are met:

- Original owner client file whole SHA256 matches exactly.
- The factory returned the exact original VClient011 singleton at original RVA.
- The current original vptr equals the authenticated 48-slot original table.
- Original slot0 Init and slot5 method targets match exact original RVAs.
- The relocated source global RVA 0x33FD90 is in readable committed memory.
- Native Init witness is explicitly enabled, and no server slot replacement is attempted.

The existing Phase1835 GetSpriteSize() slot29 is separately selectable and coexists with GetAllClasses(). All other 45 client vtable entries remain original pointers when both Init witness and these two independent methods are installed. The original vtable memory remains unmodified; only the singleton's pointer to a cloned table changes.

This is a HYBRID state adapter, not an independent ClientClass registry, entity factory, native Android module or full independent client.dll. It deliberately continues to depend on the owner-original game's live client-class list pointer and original engine/DLL.

## Native original-free regression

An actual Win32 x86 synthetic test uses a host-owned fake original GetAllClasses virtual method returning a distinct marker, and a host-owned mutable "original global" pointer value. The rebuilt method returns the current fake global pointer, tracks later changes to that variable, allows null, and NEVER calls the fake original implementation. The test verifies incorrect original slot5, slot0 and an unreadable global all fail without changing the singleton, that original slot29 is preserved by slot5-only mode, and that combined slot5+slot29 mode changes only indices 0,5,29. Original Init ABI is tested after the replacement. Explicit vptr restoration reinstates the fake original function.

The original-free auditor research/tools/audit_sin_native_client_getallclasses_phase1836.py checks exact source body SHA, full 48-slot table hash, slot target, MOV absolute global operand, and BSS zero-filled location on owner-local unchanged client.dll. Public --self-test uses invented six-byte test values and synthetic metadata, not owner retail DLL bytes. Linux and native Windows CI run this self-test; the actual native Win32 proxy ABI tests run with fabricated game DLLs only.

## Owner Windows runtime test

The user's already staged Phase1835 proxy DLLs are in the same fixed game root:
D:\SiN-DisposableTest

After fully quitting the game, download/extract the NEW Phase1836 owner package over the earlier test kit's proxy and launcher scripts in the existing working folder. The guarded Upgrade action replaces only the two currently staged proxy binaries while leaving exact SHA-pinned original sin_original_* DLLs unchanged, and retaining old proxy backup files.

  .\Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade -GameBin "D:\SiN-DisposableTest\SE1\bin" -ProxyBin ".\proxy" -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed

Then call the already-staged engine launcher, opting into BOTH independently recompiled client methods:

  .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -ObserveEngineModules -DisposableTestCopyConfirmed

Only original same-PID runtime log presence of both client-slot5-recompiled-armed AND client-slot5-recompiled-called establishes that the real engine called our native GetAllClasses() implementation. The owner launcher prints ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED only on this evidence, without emitting raw original pointer values. If the engine never calls slot5 in this session, the absence of the invocation event is inconclusive.

Do not claim independent client/server boot, completed decompilation, map parsing, complete engine compatibility, Android or Quest 3 execution from this test.
