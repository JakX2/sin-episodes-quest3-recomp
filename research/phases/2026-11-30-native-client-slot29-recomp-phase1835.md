# Phase1835: independently recompiled original VClient011 virtual slot 29 inside the REAL Windows proxy

## Why this follows the owner Windows gameplay milestone

On 2026-11-30 the owner tested the real SiN Episodes executable from the disposable D:\SiN-DisposableTest installation using Phase1834 native Win32 hybrid proxies. Original SHA-pinned ServerGameDLL003::Init and VClient011::Init BOTH returned success in the same game PID 2520; 15 server and 8 client source global flags were readable. The owner additionally showed playable first-person SiN Episodes and normal gameplay/menu operation. The original game still supplies virtually all gameplay through the original sibling DLLs. A signed -1073741819 exit code was observed after user-initiated quit; shutdown cause is not established, and it is NOT evidence of a gameplay or startup crash.

Phase1835 moves one original game interface function into our independently compiled client.dll proxy without changing default operation.

## Exact authenticated original DLL evidence

- Owner original SE1/bin.zip/client.dll: 3,592,192 bytes.
- Exact full unchanged original client.dll SHA256: 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.
- Original image base 0x24000000; VClient011 singleton 0x242FA4B8; complete 48-slot vtable 0x24296C6C.
- Original vtable full 192-byte SHA256: 9d28eccf91315f7a6ecc2394386d7b4077919d8649d34297a951eb7a1cafa664.
- Exact original virtual SLOT INDEX 29 (zero based) points to VA 0x240FDC70, RVA 0x0FDC70.
- The complete 6-byte x86 function body SHA256 is 4dfa65851b94f5b9cbe06a21f716647003f4eb072bbae0a8d0309576e6b94f32.
- Six-byte disassembly semantics: MOV EAX,0x30; RET. No memory writes, engine query, original method call, stack parameters, or this-pointer dereference. The native method returns integer 48, with zero stack cleanup.
- Additional matching SDK evidence: the user-provided original-era source-sdk-2004-master.zip contains src_mod/public/cdll_int.h, whose IBaseClientDLL class declares CLIENT_DLL_INTERFACE_VERSION "VClient011", with virtual slot index 29 (zero-based) named GetSpriteSize() const. Its comment states the engine uses the returned sizeof(CEngineSprite) to allocate sprite memory. Original binary return 0x30 confirms size 48 for this exact 2006 game build. Method name comes from the matching SDK ABI; original VA, slot and exact return come from the SHA-pinned SiN binary.

All primary checks can be repeated locally against the unchanged original file. Never upload the original client.dll to GitHub:

    py -3 research/tools/audit_sin_native_client_slot29_phase1835.py --client "D:\SiN-DisposableTest\SE1\bin\sin_original_client.dll"

The source auditor does not log raw original game bytes, only addresses and digests. The original file is not accessed in CI.

## Actual independent Windows implementation

Production pc/windows_x86_proxy/src/init_witness_phase1828.c, built as Win32 C++ for native x86 THISCALL-compatible bridging, now contains sin_client_get_sprite_size_recompiled (IBaseClientDLL::GetSpriteSize) and the explicit opt-in sin_phase1835_install_original entry. It returns independently constructed integer 48, never calls original slot29, and emits a bounded one-time event "client-slot29-recompiled-called" ONLY when the native game engine actually invokes that replacement.

The optional replacement is installed in the existing shadow vtable using one atomic singleton vptr swap. Every other original game-client virtual function pointer besides slot0 (Init witness) and slot29 is preserved exactly. The full original client module SHA, object singleton, full vtable address and exact slot29 function RVA must match before this change. Server proxy remains unchanged. The ordinary owner diagnostic leaves slot29 original: SIN_PC_RECOMPILE_CLIENT_SLOT29 is OFF by default.

The loader accepts the new separate environment opt-in ONLY when SIN_PC_INIT_WITNESS=1; the PowerShell launcher provides a matching -RecompileClientSlot29 switch that requires -InitWitness. It preserves/restores the previous process environment variable. A source-vtable slot address mismatch fails closed without vptr mutation.

The owner PowerShell collector reports ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED only on a same-PID log where both a SHA-gated successful arm event and genuine virtual invocation event are found. Merely staging a DLL, passing synthetic tests or observing original Init cannot prove this independently recompiled method was called.

## Original-free Windows verification

The inherited native x86 synthetic test EXE now proves:
- Incorrect source slot29/slot0 pointer rejects without mutation.
- Genuine synthetic install modifies ONLY indices 0 and 29 of the 48-slot original table; the original host table is unchanged.
- Actual 32-bit THISCALL invocation through the recompiled shadow slot29 returns 48, bypassing a synthetic fake original that returns -29.
- The one-time invocation witness emits exactly once, not every frame.
- Original slot0 Init 3-stack-argument ABI and unmodified slot1 continue working.
- Restoration reinstates the original host vptr and original slot29 behavior.
- Default opt-out Init witness leaves slot29 unchanged.

The actual Phase1831 Windows workflow still builds the real production client.dll and server.dll; public CI only uses fake source DLLs, never the owner's commercial PE files or process. The source auditor --self-test additionally validates exact six-byte ISA semantics, all six single-byte mutations and fake-table rejection under both Linux and Windows.

## Owner integration verification and restore

The existing live Windows game is still using the older staged proxy. Keep the existing fixed directory D:\SiN-DisposableTest, and finish the game before swapping DLLs. Phase1835 adds the guarded -Action Upgrade operation to Prepare-SiNWin32ProxyTest.ps1 for this EXACT situation: verify both SHA-pinned untouched original sin_original_* siblings, verify old/new PE32 Win32 proxies differ from each other and from the originals, require -AllGameProcessesExitedConfirmed, then atomically replace both staged proxies while preserving recoverable old-proxy backups and rolling back earlier swaps if a later one fails. No original DLL is moved, altered or uploaded. This is preferred over manual file juggling or redownloading the game.

From the extracted Phase1835 package scripts, when your Phase1834 originals are still safely staged and ALL game processes have exited, upgrade ONLY the staged proxies first:

    .\Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade -GameBin "D:\SiN-DisposableTest\SE1\bin" -ProxyBin ".\proxy" -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed

Then run the Phase1835 owner hybrid launcher **without staging again** by calling the existing Invoke-OwnerSiNStartupTrace.ps1 directly from the kit folder:

    .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -ObserveEngineModules -DisposableTestCopyConfirmed

The new InitWitness and RecompileClientSlot29 opt-ins must be enabled together. The startup trace script checks the staged owner originals before launching. The install wrapper below applies ONLY to a separately prepared fresh game copy with unmodified live original DLLs:

From the extracted Phase1835 package scripts, opt into one native reconstructed method in the same existing D:\SiN-DisposableTest location:

    .\Invoke-OwnerSiNHybridBootPhase1831.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -ProxyBin ".\proxy" -UseGameInfoFromGameBin -InitWitness -RecompileClientSlot29 -ObserveEngineModules -DisposableTestCopyConfirmed

Only when an owner log contains "role=client phase=client-slot29-recompiled-called" from the actual game PID can we claim one independently reconstructed C++ game virtual method was exercised. The rest of client/server still forwards originals. Normal gameplay, Android, Quest3 and full client.dll recompilation require further work and tests.
