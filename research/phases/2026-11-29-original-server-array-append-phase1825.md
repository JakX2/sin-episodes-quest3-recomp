# Phase1825: complete original 23-byte six-call server array append, wired into Phase660 AutoGameSystem

## New original 2006 PE32 evidence

Phase1824's authenticated entire 875-byte ServerGameDLL003 Init
identified 17 direct registration/helper calls and five additional
virtual registry calls between required sv_cheats resolution and
the second game-event resource. Six of those direct callsites
invoke the SAME tiny helper at original VA 0x221F56E0.

This phase fully reconstructs that original function's 23-byte
control flow, verifies all six source callers and their associated
six object-producing native function targets, and reuses the
already implemented Phase660 array insertion host. It does NOT
claim that the object producers or the rest of the original
registration block have been decompiled.

Original unchanged complete 2006 PE32 server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Original complete ServerGameDLL003 Init, VA 0x221E7640,
875 bytes, entire SHA256:

    abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680

Original complete shared array helper at VA 0x221F56E0,
23 bytes, entire SHA256:

    76cce08b11d37afa67eeda003f01b78d06106290ed4205c165cb6704622534d5

## Complete original x86 helper semantics

The entire original 23-byte function has this behavior,
presented in source terms, not original machine bytes:

1. Read the original registered-system array COUNT global
   DWORD[0x22510A64] into ECX.
2. Take EAX=&original caller's single DWORD stack argument
   (original ESP+4), which contains the actual pointer
   returned by an immediately preceding object factory.
3. Push that argument-pointer and the current array count.
4. Set native ECX=this=0x22510A58, the same source array owner
   used in Phase660's AutoGameSystem lifecycle reconstruction.
5. Call original native insertion helper at 0x221F54F0.
6. Return plain RET, **not RET 4**. Original caller performs
   argument cleanup later.

The function has NO special-case source checks for a null
object pointer or a failed insertion. Host-provided failures
are modeled as safe synthetic abort reports, not claimed
behaviors of native retail x86.

The original object-producer/append source calls are:

| Original object-returning function | Original callsite | 23B append callsite |
| --- | --- | --- |
| 0x221F3DB0 | 0x221E78D2 | 0x221E78D8 |
| 0x2220D900 | 0x221E78DD | 0x221E78E3 |
| 0x222F0FA0 | 0x221E78E8 | 0x221E78EE |
| 0x222B67D0 | 0x221E78F3 | 0x221E78F9 |
| 0x2225F8E0 | 0x221E78FE | 0x221E7904 |
| 0x221B4E50 | 0x221E7909 | 0x221E790F |

Each factory returns EAX; original caller PUSHes EAX and
calls the same 23-byte array helper. The caller deliberately
accumulates six original object DWORDs on its stack.
After all six, original source instruction 0x221E791C
performs exactly one ADD ESP,0x18, cleaning up 24 bytes.

A decompilation that assumes the common wrapper has
stdcall RET 4 and cleans each argument internally
would reconstruct the wrong original native ABI.

## Actual Phase660 reuse rather than new invented registry code

New header:

    include/sin_compat/original_server_array_append_phase1825.hpp

It declares all six caller VAs, their six exact producer function
VAs, the original 23-byte shared helper, and one portable
bounded AppendOne / AppendSix model.

The model reads source global 0x22510A64 via the existing
Phase660 AutoGameSystems IHost read_u32 callback, and
invokes the **same existing**
insert_original_221f54f0(arrayOwner,index,object)
callback for each source call, with array owner 0x22510A58.
The object tokens come only from the host fixture.

No original source pointer is dereferenced. The model
does not invent the internal allocation/constructor/
registration mechanics of the SIX original object
producer functions, which remain separate unknowns.

## Concrete integration improvement over Phase1824

The Phase1824 server Init composition previously stopped
at original 0x221E7861 and, under a synthetic-only opt-in,
could jump to the second game event and AutoGameSystem
without modeling any of the original registration-gap code.

Phase1825 adds one more separately explicit test-only option:
exerciseSixSourceArrayAppendsSyntheticOnly, with six
syntheticOriginalObjectTokens. This runs the actual
source-reconstructed six array append wrappers BETWEEN
the unresolved first dictionary registrations and second
game event, through the same Phase660 IHost. It still
does NOT claim the missing original object factories ran.

The earlier default remains fail-closed at 0x221E7861.
The explicit synthetic integration path can now initialize
SEVEN source-shape system objects:
one seeded fixture system plus six appended fixture objects.
It invokes the real existing Phase660
AutoGameSystems::initialize_all() and verifies all seven
source virtual slot-zero calls in order.

Even then, the result must stop at original still-unknown
boolean gate 0x221E7930. originalInitReturnedSuccess
and originalModuleRunnable NEVER become true.

## Tests

Standalone Linux and native Windows regression links:

    src/original_server_autogamesystem_phase660.cpp

This directly executes the ACTUAL earlier Phase660 model
rather than testing a second unrelated implementation.
Tests exercise:

- 257 complete six-object registration batches, each
  updating array count and preserving original append index;
- Exact six original callsite/producer VA pairs;
- Each batch followed by genuine Phase660 AutoGameSystem
  initialization of all seven synthetic source array slots;
- All seven original-shaped virtual slot-zero init callbacks;
- Single source-original six-argument 24-byte caller cleanup;
- Six separate host-rejected insertion points retaining
  only the earlier committed objects;
- Missing original count global at first helper invocation;
- Null source-object pointer propagated unchanged,
  not replaced with a guessed object.

The extended Phase1824 native x86 integration also tests
the six append callbacks in the source registration-gap
location, seven AutoGameSystem virtual init callbacks,
and failure of the fourth array insertion stopping before
the second game-event load.

Dedicated CI uses GCC, Clang ASan/UBSan, Ninja/CMake
CTest and native MSVC x86. Public CI uses only
invented synthetic tokens; the owner-private source
auditor verifies original whole server SHA, complete
875B Init SHA, complete 23B wrapper SHA,
all six factory/append direct rel32 edges, original
source push EAX instructions, exact source globals,
common insertion helper, plain RET and 24-byte
caller cleanup. The owner original DLL is never
uploaded or executed by hosted CI.

### Reproduce

    python3 research/tools/audit_sin_original_server_array_append_phase1825.py --self-test
    python3 research/tools/audit_sin_original_server_array_append_phase1825.py --server /private/server.dll
    cmake -S research/tests/phase1825 -B build-phase1825 -G Ninja
    cmake --build build-phase1825
    ctest --test-dir build-phase1825 --output-on-failure

Native Windows original-x86-sized selected source tests:

    cmake -S research/tests/phase1825 -B build-phase1825 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1825 --config Release
    ctest --test-dir build-phase1825 -C Release --output-on-failure

## Remaining source gaps and real engine boot blockers

This phase recovers ONE 23-byte shared helper used by SIX
original direct callsites, but leaves their SIX factory
functions' actual allocation/constructor behavior unmodeled.

Original five upstream virtual+0x24 dictionary registrations
and their direct object getters remain to be decompiled.
The other original required boolean init gates
0x221AD8A0 and 0x22149B60 also remain unknown.
Math/gamma requires original owner x87 byte-level
comparison, and client.dll/engine integration is
still necessary for an executable replacement module.

No full original ServerGameDLL003 Init success,
retail Windows map/gameplay, Android, Quest 3
or VR game boot is demonstrated by this work.
