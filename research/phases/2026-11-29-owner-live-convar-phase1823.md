# Phase1823: read-only ConVar status from an already running original Win32 SiN process

## Relationship to the earlier owner observer

Original 2006 PE32 server.dll has source-authenticated ConVar
registry helpers at 0x2225BC00 (54-byte named lookup),
0x2225B350 (36-byte registration traversal) and 0x221E6450
(35-byte optional developer lookup wrapper). Their entire original
method SHA256 hashes are authenticated by the private audit.

Phase1822 extends the existing owner-retail SHA-gated factory probe
with a POST-DllMain snapshot, before the original engine runs
ServerGameDLL003::Init. Null cached sv_cheats at this early stage
is expected and cannot prove whether initialized gameplay resolved it.

Phase1823 adds a SEPARATELY OPTED-IN read-only snapshot of an
ALREADY RUNNING original 32-bit Windows SiN process, reusing
the existing factory-probe executable, without loading or injecting
any additional code into the running game process.

## Owner-side Windows invocation

Native MSVC x86 host executable compiled by dedicated CI:

    sin_pc_original_factory_abi_probe_phase657.exe

With the original retail game already running on the owner's
Windows computer, supply its decimal process ID:

    .\sin_pc_original_factory_abi_probe_phase657.exe --observe-live-pid 12345

12345 is a placeholder for the owner-observed actual process ID.
The program verifies that the target process has a module named
server.dll with an UNCHANGED ON-DISK COMPLETE ORIGINAL SHA256
matching 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
before opening the process for read-only observation. Missing
module or hash mismatch refuses operation.

The observer uses CreateToolhelp32Snapshot to enumerate modules,
then requests PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ
via OpenProcess. ReadProcessMemory reads seven original server
globals at the loaded server DLL base + exact source RVAs:

| Original source RVA | Meaning |
| --- | --- |
| 0x57AC28 | pending ConVar linked-list head |
| 0x57AC2C | registration accessor pointer |
| 0x5721A0 | engine VEngineCvar002 provider pointer |
| 0x5721C4 | engine game-event provider pointer |
| 0x571C58 | cached developer pointer |
| 0x575E68 | cached sv_cheats pointer |
| 0x572CB8 | original AutoGameSystem initialized flag |

It follows at most 64 linked-list nodes through source-authenticated
DWORD[node + 4] and detects cycles, unreadable memory, and invalid
overflowing node addresses. The result is a momentary observation
only and may race with ongoing game initialization.

Only presence flags, bounded node counts, AutoGameSystem state
and read-status metadata are printed. The diagnostic does not print
original module addresses, process ID, pointers, ConVar names,
raw original RAM, game bytes, executable code or private paths.

The observer does not request remote VM-write/operation rights,
launch remote threads, debug-attach, hook game methods, call original
virtual methods or issue console commands. No game memory changes
are intentionally made by this observer.

### Important limitations

- An on-disk hash match establishes the module path's expected file
  bytes at inspection time, NOT immutable live process memory. The
  process image may have been relocated or modified by other code.
- A nonnull sv_cheats cached pointer does not independently prove
  original Init returned true or that a map is running.
- A null pending head may mean registration has consumed/altered
  the pending list; it does not prove no ConVars exist.
- This tool is Windows x86 only, for the matching original retail
  server.dll, not a reconstructed replacement or Android/Quest 3.

## Public original-free CI behavior

The new GitHub workflow builds the EXISTING Phase657 owner
diagnostic as native Win32, runs only --phase1823-self-test
(which validates safe numeric PID parsing without opening processes),
and authenticates compiled EXE as PE32 i386.

Linux runs source inspections requiring:
- exact original source global RVA labels;
- read-only OpenProcess permissions;
- disk SHA check before process open;
- bounded traversal, no remote write/injection/debug operations;
- no actual retail game DLL bytes in hosted tests; and
- counterfeit PE32 rejection.

The workflow uploads only the new host-compiled Windows EXE as
sin-phase1823-owner-live-readonly-win32-original-free.
It does not upload proprietary game files or memory snapshots.

Private owner-only source audit:

    python3 research/tools/audit_sin_owner_live_convar_phase1823.py --server /private/server.dll

Public source-only self-test:

    python3 research/tools/audit_sin_owner_live_convar_phase1823.py --self-test

## Port and startup implications

This collects real-runtime evidence for one missing question:
does the original engine populate the ConVar provider and
cached developer/sv_cheats pointers by the time the game is running?

This is NOT a complete ServerGameDLL003::Init reconstruction.
Original startup still includes math initialization, event
registration, the AutoGameSystem lifecycle and additional mandatory
boolean gates. Game client.dll likewise requires the full native
engine app-system lifecycle before a Windows replacement can
reasonably be tested. No native Windows game map boot, Android
executable, Quest 3 or VR game boot is established by this probe.
