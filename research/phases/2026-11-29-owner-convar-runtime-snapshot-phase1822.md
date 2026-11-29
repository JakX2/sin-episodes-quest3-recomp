# Phase1822: owner-only real 2006 PE32 post-DllMain ConVar registry snapshot

## Why another runtime observer is useful

Phases1820–1821 reconstructed THREE complete original
server.dll ConVar methods:

- 54-byte source list name lookup at 0x2225BC00
  (required sv_cheats in original ServerGameDLL003 Init);
- 36-byte source registration dispatcher at 0x2225B350,
  traversing ConVar linked list, saving next BEFORE vtable+0x20;
- 35-byte source wrapper at 0x221E6450,
  calling engine VEngineCvar002 virtual+0x0C
  to obtain optional developer ConVar pointer.

All three entire original native methods, original
global pointers and source startup callsites are
whole-file/whole-function SHA256 authenticated
against the owner's unchanged 2006 PE32 server.dll.

Yet no public synthetic C++ test can prove how
many actual runtime ConVars have registered
after retail DllMain or whether developer
and sv_cheats are present during original
ServerGameDLL003 Init. That requires an
owner-held genuine Windows process observation.

This phase **extends the preexisting owner-only
Phase657 CreateInterface factory probe**, already
used to observe original client AppSystem and
server AutoGameSystem registry state in
Phases659/660. It does NOT add a second
redundant executable or call any original
unverified virtual methods.

## Whole original retail trust gate

The preexisting Windows native x86 probe
research/tools/sin_win32_factory_probe_phase657.cpp
MUST verify the entire original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

The existing probe canonicalizes the input
file path, checks its complete SHA256 with
Windows BCrypt BEFORE LoadLibraryExA,
then loads only the unchanged original
retail client.dll and server.dll if all
their source hash gates match.

The DLL loading itself executes original DllMain.
It is an **owner-only** action, not performed
in public GitHub CI. Use only a trusted
original installation with its exact matching
runtime dependencies available.

## New bounded read-only server snapshot

After SHA-gated LoadLibraryEx,
the new function
inspect_server_convar_runtime_snapshot()
reads these authentic original 2006 PE32
server.dll globals at the loaded module
base + RVA:

| Original source RVA | Original preferred VA | Snapshot observation |
| --- | --- | --- |
| 0x57AC28 | 0x2257AC28 | ConVar pending linked-list head |
| 0x57AC2C | 0x2257AC2C | Stored ConVar registration-accessor pointer |
| 0x5721A0 | 0x225721A0 | VEngineCvar002 interface pointer |
| 0x5721C4 | 0x225721C4 | GAMEEVENTSMANAGER002 interface pointer |
| 0x571C58 | 0x22571C58 | Cached developer ConVar lookup result |
| 0x575E68 | 0x22575E68 | Cached required sv_cheats lookup result |

The snapshot follows at most 64 linked ConVar
nodes using **ONLY DWORD[node+4]**, the original
source-proven next field. Each read is performed
through a bounded Windows ReadProcessMemory call.
The observer protects against short/unreadable
memory, cycles, overflowing pointer arithmetic
and too many nodes.

It **does not call** any original C++ vtable,
GetName, Register, ConVar comparison function,
original GameDLL Init, gameplay method, or
engine filesystem operation.

Only the following safe metadata is logged:

    {
      "module":"server",
      "event":"phase1822_convar_runtime_snapshot",
      "status":"read_ok",
      "post_dllmain":true,
      "pending_head_populated":false,
      "pending_entries":0,
      "registration_accessor_present":false,
      "engine_cvar_provider_present":false,
      "game_event_manager_present":false,
      "developer_cached_result_present":false,
      "sv_cheats_cached_result_present":false,
      "called_original_convar_methods":false
    }

This example is purely illustrative, not
an observed retail result. No pointer values,
ConVar names, private original executable
bytes, module ASLR base addresses or other
user data are printed.

## Critical limitation: observation timing

**This is POST-DllMain, NOT post-Init.**

The original 875-byte server Init method
normally acquires VEngineCvar002 and
GAMEEVENTSMANAGER002 from Source engine
factories; it performs ConVar registration,
developer lookup and sv_cheats lookup later
in the initialization sequence.

Therefore the original loaded DLL may
legitimately have NULL cached developer/
sv_cheats/engine provider pointers at
post-DllMain observation time. That does
NOT imply the runtime will lack them
when original ServerGameDLL003 Init runs.

The list-head size after DllMain can
still establish whether original static
initializers registered native ConVar
nodes before engine module Init. It cannot
establish actual in-game or post-Init values
without further authorized instrumentation.

## Native owner use, no original upload

Public GitHub Actions compiles the original
source SHA-gated probe as a native MSVC x86
PE32 EXE, performs original-free Python
source metadata checks and validates the
resulting file's Windows i386 machine type.
It never loads original commercial game files
or invokes the probe with retail paths.

After downloading the compiled artifact
named sin-phase1822-owner-convar-snapshot-win32-original-free
and extracting its EXE, the OWNER may run
it against the original unchanged locally
installed client.dll/server.dll:

    .\sin_pc_original_factory_abi_probe_phase657.exe "C:\SiN\bin\client.dll" "C:\SiN\bin\server.dll"

Use both exact retail 2006 PE32 DLL versions
identified by their whole SHA256 fingerprints.
All original runtime dependencies must be
available, and LoadLibraryEx can fail
without the proper game directory context.

The resulting phase1822_convar_runtime_snapshot
JSONL line is sufficient for comparing static
ConVar registry state. The original DLLs do
NOT need to be uploaded or shared.

## Public source verification

Private original-only source read audit:

    python3 research/tools/audit_sin_owner_convar_snapshot_phase1822.py --server /private/server.dll

Public original-free fake-retail self-test:

    python3 research/tools/audit_sin_owner_convar_snapshot_phase1822.py --self-test

Dedicated GitHub workflow builds the existing
Win32 owner probe only, not a game replacement
DLL or emulator; it uploads no game binaries.
The existing repository-wide PC Win32
compatibility workflow independently builds
the same Phase657 probe and checks its
public Windows native x86 binary output.

## Remaining original-game boot blockers

This runtime observer advances evidence
but does NOT turn missing Source engine
services into actual initialized objects.

A replacement original server.dll still
needs the full math subsystem, actual
ConVar registration and game-event provider
integration, AutoGameSystem initialization,
three later mandatory gate helpers and
shutdown sequence. The client must finish
its own AppSystem lifecycle and prediction
and HUD methods.

No original Windows map boot, playable
Android or Quest 3 engine has been
verified by the observer.
