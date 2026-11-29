# Phase1823: SHA-gated READ-ONLY live original SiN process ConVar snapshot

## Purpose

Phase1822 extends the existing owner-held 2006 PE32
server.dll native Win32 factory diagnostic with a
bounded post-DllMain ConVar registry snapshot.
**This is NOT necessarily after the original
ServerGameDLL003 Init has run**, so cached provider
and named ConVar pointers can be null even when
the game's later startup would succeed.

Phase1823 adds a second, explicitly owner-invoked
runtime inspection mode to that SAME existing
Phase657 factory probe executable:

    sin_pc_original_factory_abi_probe_phase657.exe

It can inspect an ALREADY RUNNING 32-bit original
SiN Episodes: Emergence Windows process after
the user has started a game level. It does so
WITHOUT loading any DLL into the process,
injecting a thread, altering game memory,
calling a game virtual method or invoking
the original ServerGameDLL003 Init.

This is evidence collection, not a way to
circumvent original game setup, auto-initialize
a replacement DLL or run original code remotely.

## Original 2006 PE32 source provenance

Unchanged original 2006 PE32 server.dll full SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

The corresponding native original functions
were completely authenticated in Phases1820–1821:

- ConVar named registry lookup original
  VA 0x2225BC00, 54 bytes,
  SHA256 ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63
- ConVar registration traversal original
  VA 0x2225B350, 36 bytes,
  SHA256 50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79
- ConVar registration/developer wrapper original
  VA 0x221E6450, 35 bytes,
  SHA256 93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470

The new live observer reads exact original
source field RVAs relative to the ACTUAL
mapped original server.dll base:

| Original source RVA | Source variable | Output type |
| --- | --- | --- |
| 0x57AC28 | ConVar list head | presence and bounded number of nodes |
| 0x57AC2C | ConVar registration accessor | boolean |
| 0x5721A0 | VEngineCvar002 interface pointer | boolean |
| 0x5721C4 | GAMEEVENTSMANAGER002 pointer | boolean |
| 0x571C58 | cached developer lookup | boolean |
| 0x575E68 | cached sv_cheats required lookup | boolean |
| 0x572CB8 | AutoGameSystem initialized flag from Phase660 | byte value |

The engine provider/cache fields come from
actual original module global locations.
Source ConVar list traversal uses only
native DWORD[node+4] NEXT, not vtable calls.
The original registry itself has no cycle
guard, so the observer's 64-node limit and
cycle/read checks are ADDED host protection.

## Strict owner-only read contract

The existing Win32 EXE now accepts a NEW,
explicit opt-in command:

    .\sin_pc_original_factory_abi_probe_phase657.exe --observe-live-pid 12345

Replace 12345 with the actual PID of your
ALREADY RUNNING original SiN Episodes
Windows process, found through Task Manager
(Details tab) or your normal process viewer.
Do not invent a process ID or use an
unrelated application.

The new source code takes these steps:

1. Parse the decimal PID with bounded
   length and reject zero, negative,
   nonnumeric and overflowing values.
2. Enumerate the requested PID's Windows
   modules via CreateToolhelp32Snapshot
   with TH32CS_SNAPMODULE/TH32CS_SNAPMODULE32.
3. Identify the actual loaded module whose
   filename is server.dll (case insensitive).
4. Confirm the source PE32 reported module
   size covers all seven original RVAs.
5. Verify the **ENTIRE ON-DISK original
   server.dll file at that module's actual
   path** matches the known unchanged
   whole-retail SHA256. A substituted DLL
   is rejected BEFORE the process is opened
   for memory reads.
6. Open target process with ONLY
   PROCESS_QUERY_LIMITED_INFORMATION
   and PROCESS_VM_READ permissions.
7. Read the six DWORD globals and the
   one AutoGameSystem initialized byte
   using ReadProcessMemory only.
8. Traverse no more than 64 ConVar list
   nodes using original next at node+4,
   with cycle/read/overflow protection.
9. Close all snapshot and process handles,
   log ONLY source-type boolean flags,
   list count, one initialized-flag byte,
   status and zero remote writes/calls.

There is NO call to OpenProcess with
PROCESS_VM_WRITE, VM_OPERATION, all-access
or debug permissions, no VirtualAllocEx,
WriteProcessMemory, CreateRemoteThread,
original DLL module injection or external
debugger attach.

The disk SHA authenticates which original
2006 game file is mapped at the observed
module path. **It does not independently
prove the live in-memory image has never
been modified by a different runtime
component.** The observer does not claim
to authenticate remote memory code bytes.

## Timing and evidence interpretation

Unlike the Phase1822 post-DllMain
observation, this snapshot is taken
from an OWNER-SUPPLIED RUNNING process.

For best interpretability, the owner
can start a normal original game level,
then inspect that existing process.
The tool does not know which game menu,
loading phase or map is active, and
does not determine whether the
original GameDLL Init returned success.
It reports the Phase660 AutoGameSystem
initialized flag as additional context,
not as an authoritative overall boot
witness.

- Nonzero cached sv_cheats pointer
  is direct evidence of a source original
  ConVar lookup/cache at observation time.
- Zero cached sv_cheats pointer may mean
  lookup has not occurred yet, failed, or
  source global was reset; it is NOT
  proof the ConVar does not exist globally.
- A post-level snapshot offers better
  evidence than a post-DllMain snapshot
  but is not atomic across the engine's
  background modifications. A racing
  linked list can become unreadable or
  inconsistent without the source being
  incorrectly reconstructed.

JSONL status provides only counts/booleans,
NO process ID, executable path, source
function bytes, actual pointer values,
ConVar names, content, user data or
other private game internals.

## Public original-free verification

The public Linux auditor checks:
- Exact original source metadata for
  three completed ConVar native methods;
- Seven expected RVA reads and the
  64-entry linked-list cap;
- On-disk original server SHA gate
  before OpenProcess;
- Absence of remote write permissions,
  virtual calls, injection, debug attach
  and memory dump methods;
- Explicit opt-in PID command and
  public fake-source rejector.

    python3 research/tools/audit_sin_owner_live_convar_phase1823.py --self-test

Owner-private original PE32 evidence:

    python3 research/tools/audit_sin_owner_live_convar_phase1823.py --server /private/server.dll

Hosted GitHub Windows MSVC Win32 builds the
existing factory-probe executable, runs
ONLY its --phase1823-self-test path
(no game process or original DLL involved),
checks PE32 x86 machine type and uploads
ONLY the newly compiled host executable.

The executable also retains its earlier
usage mode for owner original files:

    .\sin_pc_original_factory_abi_probe_phase657.exe "C:\SiN\bin\client.dll" "C:\SiN\bin\server.dll"

Those earlier positional arguments load
the SHA-pinned unchanged original DLLs
locally into the probe process, including
DllMain, and provide Phase659/660/664/1822
source-based post-load observations.
The NEW --observe-live-pid mode instead
does not call original module code at all.

## Remaining original-game boot blockers

This is a noninvasive observation path,
not reconstructed engine startup logic.

The original replacement server.dll
requires complete math/gamma fidelity,
ConVar and game-event integration,
AutoGameSystem startup and remaining
mandatory Init gates, and later map/
gameplay lifecycle callbacks.
Client Init and rendering/entity-facing
services must also be completed.

No original Source engine loading our
new client.dll/server.dll replacement,
Windows campaign map gameplay, Android,
Quest 3 or VR initialization is
demonstrated by this source-only work.
