# Phase1838: independently rebuild authentic server GetTickInterval command-line calculation

## Established real Windows hybrid baseline

The owner reports smooth gameplay with the Phase1837 hybrid Win32 proxies and explicitly confirms exiting via the game menu (no observed gameplay crash). Owner-run Phase1837 PID 7976 emitted ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED, ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED, ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED, and ORIGINAL_INIT_BOTH_OBSERVED. All three native independent methods ran and both original Init methods returned TRUE. The class list pointers remain original-DLL-owned.

Phase1838 replaces meaningful conditional server logic rather than another constant or pointer getter.

## Exact original owner-server PE32 evidence

Unchanged server.dll from connected Drive sin files / SE1 / bin.zip.
- Whole original file SHA256 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
- Original PE image base 0x22000000.
- Original ServerGameDLL003 31-entry vtable VA 0x22442EFC, 124-byte table SHA256 97e42f1905b28e6aad0e3de21473d12725c49b25980be4a5db285333774a8299.
- Original zero-based slot9 is IServerGameDLL::GetTickInterval() const, VA 0x221E7A90, RVA 0x1E7A90, matching owner-supplied Source SDK 2004 src_mod/public/eiface.h.
- Complete contiguous 97-byte original x86 function through its RET at VA 0x221E7AF0 has SHA256 e4662d92d7171f73009b3ae8ebb6a290c82b60f9bf168e65ae2fa9300f1d75a2.
- Original function retrieves engine CommandLine() through imported function pointer at original server VA 0x223D2180 (RVA 0x3D2180, original .rdata).
- Calls ICommandLine::CheckParm at vtable byte offset 0x0C (slot3) with ("-tickrate",NULL). When present, calls ICommandLine::ParmValue(const char*,int) at vtable byte offset 0x1C (slot7) with ("-tickrate",0).
- The original default float is 0.015, encoded as 0x3C75C28F.
- Original x87 FILD integer, FCOM 10.0f at VA 0x223D8F14, status test, FDIVR against original 1.0f at VA 0x223D22F8. In valid integer domain, tickrate >10 returns 1.0 / tickrate; tickrate <=10, negative or absent parameter returns 0.015f.
- Original -tickrate name is the NUL-terminated string at VA 0x22442A68.
- The owner-provided Source SDK 2004 src_mod/public/vstdlib/ICommandLine.h independently matches interface ABI and virtual slot3 CheckParm and slot7 int overload ParmValue.

The SHA-pinned owner-original source audit script research/tools/audit_sin_native_server_tickrate_phase1838.py checks the full unchanged original binary, exact source slot9, complete 97-byte function, command line name, IAT and float constants. No proprietary original binary bytes are committed.

## Actual independent Windows implementation

Production source pc/windows_x86_proxy/src/init_witness_phase1828.c now includes native x86 FASTCALL-compatible sin_server_get_tick_interval_recompiled() (original this in ECX, unused EDX, no explicit stack arguments). This uses the ORIGINAL ENGINE ICommandLine interface (not the original server GetTickInterval) to query current -tickrate and implement the original >10 branch and default float. This is native independently compiled game-interface logic, but still a hybrid engine-dependent implementation, NOT a standalone engine-independent Android or VR game port.

The source-authenticated sin_phase1838_install_original checks:
- Whole unchanged original owner server.dll SHA256.
- Exact original ServerGameDLL003 singleton, 31-slot vtable, Init and native GetTickInterval original RVA.
- Readable, committed IAT pointer storage at original server module base + 0x3D2180.
- Explicit owner -InitWitness -RecompileServerTickInterval opt-in.

Only then does the shadow vtable replace server indices 0 (inherited Init observer) and 9 (new independent source logic). Index10 GetAllServerClasses is separately opt-in. Client indices5/29 are separately selectable in the other proxy module. All other source vtable indices and code remain original-backed; the original server module source memory is not modified. The new method never calls the original server slot9 function. The one-time server-slot9-recompiled-called event reports only whether the tickrate override branch was used (0 or 1), no raw addresses.

## Original-free ABI tests

Native Win32 synthetic tester:
- Synthetic independent engine CommandLine() IAT, fake ICommandLine 12-slot vtable, actual x86 THISCALL dispatch into CheckParm and ParmValue with correct two stack arguments and floating ST0 return.
- Missing flag, -tickrate 10, -tickrate -66 yield original fallback 0.015f; 11, 60 and 66 yield reciprocal.
- Incorrect original source slot9 or slot0, and unreadable fake source IAT, reject without modifying singleton.
- Original server slot10 unaffected in slot9-only mode; combined slot9+slot10 replaces exactly indices0/9/10, original 31-entry source vtable bytes untouched.
- Original Init bool and four-argument x86 stack ABI preserved, unrelated slot1 forwards.
- Vptr restore reinstates fake original server GetTickInterval intentionally returning different 2.0f, and default no-opt-in leaves slot9 unchanged.
- Complete 97-byte function SHA and synthetic negative cases enforced by source audit without original game files in CI.

## Owner Windows real engine test (not yet run)

Keep the game at D:\SiN-DisposableTest, where installed Phase1837 hybrid binaries are already staged and tested. After CI validates Phase1838 and an owner kit is available, close the game, extract new source-built proxy kit into the existing PowerShell working folder and use the reversible upgrade:

  .\Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade -GameBin "D:\SiN-DisposableTest\SE1\bin" -ProxyBin ".\proxy" -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed

Then launch the already-staged original Windows engine with all four independent methods:

  .\Invoke-OwnerSiNStartupTrace.ps1 -GameBin "D:\SiN-DisposableTest\SE1\bin" -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" -GameArguments '-game "D:\SiN-DisposableTest\SE1"' -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -RecompileServerTickInterval -ObserveEngineModules -DisposableTestCopyConfirmed

Only original same-PID runtime ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED would verify genuine native game-engine invocation of the new method. With no -tickrate option, used_tickrate_override=False is expected. An OPTIONAL future run with explicit -tickrate 60 could exercise the other branch but alters game simulation pacing and is NOT required to prove invocation.

The recurring unusual process exit value occurs after user-initiated quit and is not an observed gameplay crash. Independent native client/server boot, Android and Quest3 are incomplete. No original DLLs or raw source pseudocode are publicly uploaded.
