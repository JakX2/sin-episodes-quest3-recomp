# Phase1832: actual production Win32 game DLLs loaded by a synthetic Source engine and native x86 Init invoked

Purpose: close the verification gap between separate local native vtable thunks and actual independently built client.dll/server.dll dynamic loader behavior. All tests are original-free. The actual original Windows engine and proprietary SiN 2006 DLL binaries are NOT included in the repository or CI.

## Exact real-proxy source under test

The dedicated Phase1832 CMake suite compiles the ACTUAL same C and C++ production bridge sources that the owner's real Windows game copy uses: pc/windows_x86_proxy/src/factory_proxy.c, init_witness_phase1828.c, client.def and server.def. The output filenames are native Win32 PE32 client.dll and server.dll. The source builds exactly the production CreateInterface forwards, real client/server decorated original exports and optional SHA-gated original Init vptr witness. No fake forwarding implementation substitutes for these real game-named proxy DLLs.

## Synthetic game modules

Two new entirely source-authored, synthetic DLLs are named sin_original_client.dll and sin_original_server.dll. They export the original client factory name VClient011 and original server factory name ServerGameDLL003, plus the server's four original decorated grenade function names.

The synthetic client object contains a native 48-slot vtable with a real x86 Init at slot zero accepting exactly three stack arguments. The synthetic server object contains a native 31-slot vtable with slot-zero Init accepting FOUR stack arguments. Both use a native FASTCALL implementation with ECX as original this, unused EDX and exactly 3/4 source stack arguments, so the independent fake engine can call them using original Source THISCALL ABIs.

Each fake original DLL exposes a few original-free diagnostic exports for Init call count, exact synthetic argument matches, another vtable slot and toggling its Init return true/false. These fake object bodies are not original game implementations.

## Independent fake engine executable

A real Win32 x86 executable from source research/tests/phase1832/native_fake_source_engine_boot.cpp does the following:

1. Opts into production SHA-pinned original Init observation with SIN_PC_INIT_WITNESS=1. The fake original DLL bytes are deliberately different from the exact pinned original 2006 retail SHA256, so the production observer MUST refuse to hook their vtables. Ordinary production forwarding continues.
2. Calls Windows LoadLibraryW on our real compiled client.dll and server.dll. Uses GetProcAddress(CreateInterface) on each, verifies that invalid original interface names fail, then obtains the exact named fake-original interface singletons.
3. Verifies both fake original sibling DLLs were genuinely loaded through the production proxy, checks original factory selection and that the source object vtables were NOT modified by SHA-rejected interception.
4. Calls actual native vtable slot zero using the original 2006 x86 ClientInit(this,engine,second,globalvars) and ServerInit(this,engine,second,filesystem,globalvars) stack calling conventions. Verifies the two independently compiled DLLs forwarded the exact arguments and returned TRUE unchanged.
5. Calls native slot1 on each original singleton to verify non-Init virtual methods remain original.
6. Changes each synthetic original's Init return to FALSE and calls again through the real compiled proxy DLLs, confirming false propagates unchanged.
7. Uses GetProcAddress on the real compiled server.dll for all four decorated original grenade forwarding exports, proving the PE export table remains intact.
8. Disables the opt-in witness, confirms original default singleton/vtable forwarding has not changed, then unloads the compiled native game-named proxy DLLs.

This test is a genuine dynamic Windows DLL-loading and Init-calling executable, not an abstract C++ test calling one header. It is still NOT the original Source engine or original SiN Episodes game, and does NOT prove gameplay, map loading, physics or rendering.

## CI and assets

Linux runs source security checks and whole-SHA fake-retail refusal. Native MSVC Win32 x86 builds the same production proxy sources, both entirely original-free synthetic sibling DLLs, and an independent fake Source engine executable. CTest runs the complete dynamic load and virtual Init test under Windows 2022 and checks the resulting files are true native PE32 i386, not x64.

Only the independently compiled production proxy client.dll and server.dll are uploaded as artifacts. The synthetic fake original sibling DLLs and fake-engine EXE are executed inside CI but are NOT distributed in the owner artifact, preventing accidental confusion with actual original retail DLLs. For actual original-backed Windows game boot, use the Phase1831 owner package with legally held SHA-pinned original DLLs in a disposable copy.

## Meaningful milestone and limits

If CI passes, we will have established that the real compiled proxy client.dll/server.dll load into a native Windows process, retain exact original native factory/decorated exports, return original interface pointers and correctly invoke their 3/4-argument Init methods through the actual proxy DLL boundary with both true and false results.

That is a real native Windows binary integration milestone and useful prerequisite for actual original Windows engine tests. The original-free recompiled client/server game behavior is still incomplete. The real original engine's loaded modules, client/server Init results, level/map load and Blade player spawn need owner original game runtime evidence, which public CI cannot supply.
