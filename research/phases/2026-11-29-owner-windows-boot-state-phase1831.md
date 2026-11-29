# Phase1831: owner Windows boot trial package and original post-Init state evidence

Purpose: test the independently compiled native Win32 client.dll/server.dll HYBRID proxies inside a real owner-supplied SiN Episodes: Emergence Windows game copy, preserving original game behavior while collecting source-verified Init results. This is not yet a standalone original-free recompilation.

## Delivered

- Actual independently built PE32 x86 client.dll and server.dll target binaries. They still forward CreateInterface and unimplemented methods to local original owner-held DLLs. Original server four decorated grenade exports remain forwarded.
- The Phase1828 explicit SHA256-gated original Init vptr witness is preserved. Original client/server static singleton and full vtable are authenticated, Init wraps the exact 3-client/4-server x86 THISCALL ABI, and returns ORIGINAL actual Init results unchanged.
- New Phase1831 actual post-original-Init read-only source-state evidence: 15 original server global statuses (globalvars, engine, CVar, filesystem, game events, emitter, sv_cheats, AutoGameSystem initialized flag, both cache initialized and rebuild flags, required stats provider, optional overlay and allocation) and eight original client statuses (globalvars, engine, CVar, material system, required hardware config, emitter, optional stub and text mode).
- Every source global is read locally only AFTER the unchanged original Init returned, only after the entire original DLL SHA256 was verified, and only through guarded VirtualQuery-readable local addresses. Output values are solely 0 (zero), 1 (nonzero), and 2 (unreadable). No private pointer values, original memory dumps, executable bytes or absolute process addresses are printed.
- These snapshots DO NOT prove full game startup, map load or Blade spawn. E.g. pointer presence alone does not prove a system service succeeded. They help isolate the boundary if original Init returns false.
- The real owner game launcher can optionally survey loaded original engine.dll and exact staged proxy client.dll/server.dll PATHS in the SAME PID, without injecting code or writing to other process memory. File-backed trace records original Init true/false and source state.
- New owner-only Invoke-OwnerSiNHybridBootPhase1831.ps1 checks unmodified owner DLL SHA256s, stages the independently built proxies in a backed-up disposable game copy, starts the owner's actual original game executable, and reports original source startup observations. Existing staging and launch scripts are reused rather than duplicated.

## Owner Windows steps

Use PowerShell from a checkout of this branch. Provide the actual owner Windows game executable. Example paths are only placeholders and do not infer your installed layout.

1. Prepare a separate backed-up original SiN Episodes Windows test copy with original DLLs inside its real game bin folder. Do not modify the retail installation.
2. Get the independent compiled proxy DLLs from the Phase1831 native MSVC CI artifact, or build from source:
   cmake -S pc/windows_x86_proxy -B build-phase1831 -G "Visual Studio 17 2022" -A Win32
   cmake --build build-phase1831 --config Release --target sin_pc_client sin_pc_server
3. Run this explicit opt-in command from the repo root:

   .\pc\windows_x86_proxy\Invoke-OwnerSiNHybridBootPhase1831.ps1 -GameBin "C:\SiNCopy\SE1\bin" -GameExecutable "C:\SiNCopy\YOUR_REAL_GAME_EXECUTABLE.exe" -ProxyBin "C:\MyBuild\bin\Release" -InitWitness -ObserveEngineModules -DisposableTestCopyConfirmed

4. The owner launcher first verifies unchanged original DLL SHA256, moves original files to local sin_original_client.dll and sin_original_server.dll siblings, and copies built PE32 proxies into their original client.dll/server.dll locations inside the disposable copy. It then launches the user's actual original executable with file-backed Init tracing.
5. Evaluate ORIGINAL_ENGINE_MODULES_OBSERVED (the actual game process loaded engine.dll plus our staged original-named proxy DLLs), ORIGINAL_INIT_BOTH_OBSERVED (both actual original Init calls returned nonzero in same PID), and ORIGINAL_INIT_SOURCE_STATE (the source status flags). They are independent milestones. A launcher may spawn a child process, so absence of same-PID evidence is NOT proof original boot failed.
6. The script intentionally leaves proxies staged by default, since an external child game process might still be running after the launcher itself exits. Restore ORIGINAL game files only after all game processes exit:

   .\pc\windows_x86_proxy\Prepare-SiNWin32ProxyTest.ps1 -Action Restore -GameBin "C:\SiNCopy\SE1\bin" -DisposableTestCopyConfirmed

An advanced owner can opt into -RestoreOnExitConfirmed only if they are certain the actual game and all child processes have fully terminated. The test scripts never copy commercial source DLLs into public GitHub artifacts.

## Public CI and original source evidence

The dedicated workflow builds the ACTUAL game-named Win32 proxies and a real x86 synthetic Init ABI test EXE, runs inherited original-free factory tests, 48-client/31-server source vtable preservation, x86 fastcall/thiscall argument and return checks, synthetic byte/DWORD status guard tests, and PowerShell AST syntax checks without launching any commercial game. It publishes only independently compiled original-free binaries and owner scripts, NEVER original binaries or snapshots.

The private original PE32 auditor at research/tools/audit_sin_owner_windows_boot_state_phase1831.py verifies whole unchanged original server/client SHA256, full original server/client Init method hashes, that every original source status RVA lies inside the authenticated original 32-bit PE image, and that native code never logs pointer values.

## Explicit scope limits

An owner Windows boot through this mechanism still depends on the legally held original client.dll/server.dll implementations, renamed locally as sibling DLLs. It is an executable hybrid loader diagnostic, not yet original-free game recompilation.

The original-free reconstructed server source path has reached selected original source Init returns in Phase1830 with synthetic providers, but actual native engine interface stubs, original static constructor state, resource parsing and the entire independent client gameplay lifecycle remain unimplemented/unproven. No Quest 3, Android, native VR, map initialization or player spawn has been demonstrated here.

## GameInfo-aware native Windows boot command (from the user's Drive source)

The original owner-supplied Drive file SE1/GameInfo.txt explicitly identifies SteamAppId 1300, ToolsAppId 1318, and SearchPaths Game |gameinfo_path|. plus Game SE1. Source adds GameBin paths from the Game search paths, and its own comments say search paths are relative to the engine directory where hl2.exe is found. This supports an optional source-grounded GameInfo launch mode instead of guessing the actual game EXE name or DLL directory.

Use -UseGameInfoFromGameBin when the given -GameBin is EXACTLY the real game's SE1/bin (so GameInfo.txt exists directly above that bin folder), for example:

   .\pc\windows_x86_proxy\Invoke-OwnerSiNHybridBootPhase1831.ps1 -GameBin "C:\SiNCopy\SE1\bin" -GameExecutable "C:\SiNCopy\ACTUAL_ORIGINAL_GAME_EXE.exe" -ProxyBin "C:\Build\bin\Release" -InitWitness -ObserveEngineModules -UseGameInfoFromGameBin -DisposableTestCopyConfirmed

The flag validates that the local parent GameInfo.txt declares SteamAppId 1300 and a Game SE1 search path BEFORE any file staging, then prepends -game "C:\SiNCopy\SE1" to the supplied game arguments. This may be unnecessary if an existing SiN launcher already passes the right -game option. In that case omit -UseGameInfoFromGameBin and provide the launcher's correct normal command line. The user's Drive folder does not contain a complete original Windows game EXE; the owner must provide a real executable in the disposable local game installation. No executable path is assumed from the GameInfo comments.

Neither gameinfo validation nor engine module residency proves a successful original GameDLL Init or independent recompilation. Only original runtime logs from the owner game test can establish that later stage.
