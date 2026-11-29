# Phase1812: decompile original server 3-DWORD initialization context helpers

## Discovery and original source provenance

Phase1811's source-authenticated server Init tail catalog marked two
native helper calls after VSoundEmitter001. This phase recovers
ONE of them **completely**: the small original 2006 PE32
server.dll function at 0x22263C30.

Unchanged original owner game server.dll has whole SHA256
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
Its ServerGameDLL003 Init is original VA 0x221E7640,
875 bytes, entire SHA256
abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

There is also a neighboring complementary original function at
0x22263C50 that reverses the write direction.

| Original native function | VA | Complete body size | Whole SHA-256 |
| --- | --- | ---: | --- |
| Store three context tokens to fixed globals | 0x22263C30 | 30B | 6afe433d107efed129d77950d3fb9c8049e684409fc86dc8c45822c09f3349d8 |
| Copy three context globals to a caller buffer | 0x22263C50 | 31B | 5a6c4380b9a88aebebde8b26ca38666570c77d503b182b6db5d0ec0301941384 |
| Original caller's stack-based triple preparation | 0x221E7815 | 21B | d542183fc318791370fc4579dc7d086d0818ac65dca850e59ba6173f2901a0b1 |

Both original native functions return plain RET (cdecl) and use
one pointer-to-three-DWORD argument. The writer has source
global stores at original addresses 0x2257F18C, 0x2257F190,
0x2257F194, in that exact source order. The reader retrieves
the same globals and writes three DWORDs to the output at
offsets +0,+4,+8. Both full original function hashes are
checked independently, not inferred from snippets.

## Exact source caller/argument relationship

The original server Init source at 0x221E782A directly calls
0x22263C30, with one stack argument pointing to a local
three-DWORD stack buffer. Instructions 0x221E7815–0x221E7829
initialize that buffer BEFORE the call:

- buffer +0: original ESI, the FIRST ServerGameDLL003::Init
  x86 stack argument, the engine interface factory function;
- buffer +4: original EDX, loaded from source [ESP+0x3C]
  after the eight temporary argument pushes for the PREVIOUS
  bootstrap function. Accounting for the 12-byte local stack
  allocation and two saved registers, this is the SECOND
  ServerGameDLL003::Init stack argument;
- buffer +8: original EDI, the THIRD ServerGameDLL003::Init
  stack argument, the distinct filesystem interface factory.

The separate fourth Init argument is the global-vars pointer
recorded at source global 0x22572190 after sound-emitter
success; it is **NOT** a member of this three-DWORD context
buffer. Conflating those arguments would yield the wrong
original engine/game init ABI.

The source relationship is therefore:

    context[0] = engine_factory
    context[1] = original_Init_argument_2
    context[2] = filesystem_factory

    original_global[0x2257F18C] = context[0]
    original_global[0x2257F190] = context[1]
    original_global[0x2257F194] = context[2]

The second Init argument's semantic interface name is still
unproven; this source establishes its storage location and
transfer, not its eventual use. Nothing in the source authorizes
guessing it is a particular engine service.

## New source-shaped C++ reconstruction

Header: include/sin_compat/original_server_init_context_triple_phase1812.hpp

It declares the exact source 12-byte x86 three-DWORD structure,
fixed original global labels and a bounded host callback interface
for reads/writes. The writer:
- Reads the three input DWORD tokens and writes them to the
  original-address-labelled HOST scratch store in source order;
- Preserves previously committed global writes if a host-only
  callback refuses later writes (the original has no such guard);
- Accepts zero-valued x86 tokens exactly as source copies them.

The reader loads all three host-owned global words and writes
the caller's 12-byte output, preserving output transactionally
on a host-only read failure. This transactional guard is
ADDED host safety; the 2006 x86 reader does not have a
general error-return interface and does not promise rollback.

All original 2006 PE32 virtual addresses are inert integer
metadata and are never dereferenced or called by the host.

## Source auditor and regression

The owner-only read-only Python source auditor verifies:
- The entire original server.dll SHA256 and complete original
  ServerGameDLL003 Init SHA256;
- Both 30B/31B complete original native helper method SHA256s;
- The entire 21B caller stack-construction window SHA256;
- Exact original address operands for three forward and reverse
  global DWORD reads/writes;
- Original caller rel32 target at 0x221E782A;
- Original source function RET boundaries and adjacent INT3.

Public CI validates the counterfeit-original rejector without
any proprietary original binary. GCC, Clang ASan/UBSan and
MSVC Windows Win32 compile the source-shaped C++ tests.
Tests exercise 10,000 independent three-token store/restore
round trips, zero and maximal DWORD values, source write
ordering, host-only partial-write preservation, read-failure
transactionality, and disabled retail networking/module gate.

### Reproduce

    python3 research/tools/audit_sin_original_server_init_context_triple_phase1812.py --self-test
    python3 research/tools/audit_sin_original_server_init_context_triple_phase1812.py --server /private/server.dll
    cmake -S research/tests/phase1812 -B build-phase1812 -G Ninja
    cmake --build build-phase1812 --parallel
    ctest --test-dir build-phase1812 --output-on-failure

Native Windows original-x86-sized test:

    cmake -S research/tests/phase1812 -B build-phase1812 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1812 --config Release --parallel
    ctest --test-dir build-phase1812 -C Release --output-on-failure

## Remaining boot blocker

Phase1811's previous classification of 0x22263C30 as an unknown
helper is SUPERSEDED by this exact function decompilation.
The earlier helper at 0x2226DCC0 remains a much larger native
bootstrap function with CPU-feature-dependent pointer-table
initialization and several downstream calls. It is not
reconstructed here. The server's later event-resource
registration, sv_cheats required lookup, internal subsystem
initialization, and three mandatory boolean startup gates
also remain separate original code to recover.

Neither this decompilation nor the prior synthetic native Win32
tests means original server.dll replacement Init returns success
or can run a test map, player spawn, network simulation, Android
or Quest 3 VR gameplay. No proprietary executable bytes are
committed or executed by hosted CI.
