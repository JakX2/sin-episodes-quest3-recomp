# Phase1806: actual native Win32 x86 CreateInterface and vtable loading smoke

## Why this differs from the earlier C++ reference model

Phases 1796–1805 reconstruct original game message behavior in
source-shaped **host-native** C++ reference models. They do NOT
produce DLLs that a Windows x86 loader can load. This phase tests
the next separate boundary using **two newly compiled native Win32
DLLs**, and a third native Win32 executable that actually calls
Windows LoadLibraryA/GetProcAddress/CreateInterface and selected
virtual methods.

These are **synthetic test-only DLLs** deliberately named
sin_phase1806_stub_client.dll and sin_phase1806_stub_server.dll.
They do not load, execute or forward to the commercial game DLLs.
They MUST NOT be renamed client.dll/server.dll or installed into the
original game folder. Other original engine callback slots remain
unimplemented and invoking them as if they were original methods
would not be a valid engine launch.

## Original 2006 PE32 evidence

Unchanged owner originals:

- client.dll SHA-256:
  6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d
- server.dll SHA-256:
  568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

The original exported CreateInterface functions are plain CDECL
entrypoints, and their exact original complete function hashes
have been independently authenticated in Phase177 and Phase657.
The newly included original-only auditor repeats four complete
source function hashes and vtable pointer witnesses:

| Original source | DLL | Original VA | Complete method SHA-256 |
| --- | --- | --- | --- |
| CreateInterface | client | 0x24164180 (114B) | f74837ce59ab917becd4c214e627ed91762085cb52883617278a206118267eec |
| CreateInterface | server | 0x221FB5F0 (114B) | 39ed7fe9be839faa563964d7f5c2ad810dcd1992511131659da7fe823194b98a |
| DispatchUserMessage wrapper | client | 0x240FDCD0 (11B) | 752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef |
| GetUserMessageInfo | server | 0x221E7C80 (81B) | 8c35de3ff69781c708df928862510e1c0ac14bfe879663a98abc61a254f43660 |

Original client factory 0x240FD840 returns singleton 0x242FA4B8,
whose original vptr is 0x24296C6C and whose virtual byte offset
**+0x84 (slot 33)** points to original 0x240FDCD0. This source
game-client callback takes a dynamic signed ID and an original
bf_read* pointer.

Original server factory 0x221E7630 returns singleton 0x22510650,
whose original vptr is 0x22442EFC and whose virtual byte offset
**+0x70 (slot 28)** points to original 0x221E7C80. This
ServerGameDLL003 method takes the registered ID, a name buffer,
its capacity and an output for declared signed byte length.

The original 2006 x86 bf_read object is 24 bytes, SIX native
32-bit words. Its pointers are not valid host pointers outside
the original x86 runtime. This test passes a fully synthetic
24-byte image and does not execute original bf_read methods.

## Test-only native interface structures

- A C++ class with 33 **explicit unsupported** placeholder virtuals
  preceding a source-shaped DispatchUserMessage method. The method
  recognizes ONLY a synthetic test ID 71 and a nonnull test reader.
- A separate server class with 28 unsupported placeholder virtuals
  preceding GetUserMessageInfo. It reports name DDDecisionMade and
  signed declared length -1 for the SAME **synthetic** ID 71.
- Both compile to a native **4-byte** C++ object whose first DWORD is
  a genuine MSVC x86 vtable pointer. The test fetches function
  pointers at exact bytes +0x84 and +0x70 and invokes them with
  native x86 THISCALL, not through a source simulator.
- Both independently built DLLs export exactly the intended
  undecorated CreateInterface name through a .def file. Host factory
  lookup requires case-sensitive full match and returns success
  code 0 on hit, missing-name code 1 on miss, matching the original
  Phase177 factory-return contract.
- The LoadLibrary test loads both new DLL files, resolves their
  actual exported CreateInterface functions, verifies distinct
  interface objects, calls both genuine native method slots,
  tests unknown messages and short name buffer refusal, and
  checks that the 24-byte synthetic reader remains unchanged.
  It unloads the test DLLs with FreeLibrary.

No unverified retail vtable method is invoked. No server/client
network packet or original engine interface initializer is executed.
This is **native Windows module ABI smoke**, not a playable SiN
Episodes replacement or VR port.

## Build and verification

    cmake -S research/tests/phase1806 -B build-phase1806 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1806 --config Release --parallel
    ctest --test-dir build-phase1806 -C Release --output-on-failure

The dedicated GitHub Actions workflow builds/tests on
windows-2022 with **native MSVC Win32** and uploads only the
synthetic test modules and loader executable for inspection.
Hosted exact-commit check results must be verified before
reporting success; Windows validation cannot be replaced by
a Linux-only compile.

For owner-private original source verification, never in CI:

    python3 research/tools/audit_sin_original_native_win32_message_vtables_phase1806.py --self-test
    python3 research/tools/audit_sin_original_native_win32_message_vtables_phase1806.py --client /private/client.dll --server /private/server.dll

## Gates before genuine original-game Windows loading

Original VClient011 and ServerGameDLL003 have many required methods
that are NOT implemented by the test DLLs. A successful test-only
CreateInterface export and selected native slot invocation does NOT
prove the original Source engine can call Init/Shutdown, load a map,
spawn a player, or deliver a live DDDecisionMade packet.

The next genuine retail-compatible milestone requires a complete
engine-consumed vtable ABI, correct factory registry and initialization
order, properly implemented engine callbacks, and execution against
an owner-held legally installed original game in a controlled Windows
test environment. Keep original game DLL binaries out of public
source repositories and CI. Android and Quest 3 remain future stages.
