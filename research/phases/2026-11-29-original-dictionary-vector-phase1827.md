# Phase1827: reconstruct original dictionary provider's vector append and growth semantics

## What the real 2006 PE32 code does

Phase1826 authenticated eleven original 6-byte server singleton
address getters: five are registered through a dictionary
provider vtable byte offset +0x24 and six are appended to
the AutoGameSystem array through the previously recovered
23-byte Phase1825 wrapper.

Phase1827 moves INSIDE the actual original native dictionary
provider instead of logging the five virtual callbacks. The
original slot9 method at 0x22278BD0 forwards each source
static object pointer into an internal C++ array.

Unchanged whole original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Complete original ServerGameDLL003 Init at 0x221E7640:
875 bytes SHA256
abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

Five completely SHA-authenticated native source functions:

| Original source helper | VA | Exact bytes | Entire source SHA256 |
| --- | --- | ---: | --- |
| Native dictionary vtable+0x24 one-pointer wrapper | 0x22278BD0 | 16 | 3a8efb448db7c64e88254d2123072b7b63b49173c387e266358e52b0fc96fce2 |
| Inner source array append | 0x22278BE0 | 46 | b9d40877af9af3a9c8c97ecc1449a68186058a400fcd929b5ecfd5ea47ec0887 |
| Move/shift potential remaining elements | 0x22278C10 | 53 | a92fe9cd0c3a2c67e262c2600be374abd0842b7824889a56e473d5b1617268b6 |
| Count increment and capacity ensure | 0x22278C50 | 46 | cbf299c9e47c91e3792dc81f460ecce773b43976c7bcb95915ebb0e544026ca0 |
| CRT allocate/reallocate and capacity policy | 0x22278C80 | 110 | fcda59f975d0fdc4d46e2faee1f7a066703af93fa28ab84a690ba54060059267 |

The source original provider global 0x2251BA80 contains
pointer 0x2251BA90. That object's original vtable
pointer is 0x22454CBC, whose slot9 points to
0x22278BD0, exactly as recovered in Phase1826.

The native x86 method at 0x22278BD0 uses THISCALL,
one pointer argument, and RET 4, forwarding its
original stack argument by ADDRESS to an internal
array object at this+0x24. The array owner is therefore
original static global **0x2251BAB4**.

## Exact source vector field layout

| Original static address | Offset | Meaning |
| --- | ---: | --- |
| 0x2251BAB4 | +0x00 | DWORD pointer to allocated array of 32-bit pointer tokens |
| 0x2251BAB8 | +0x04 | Capacity |
| 0x2251BABC | +0x08 | Signed grow-by policy |
| 0x2251BAC0 | +0x0C | Count of registered elements |
| 0x2251BAC4 | +0x10 | Cached array pointer |

The five complete original file-backed DWORDs at
0x2251BAB4..0x2251BAC7 are initially zero in
the original DLL image, though DllMain static
constructors or earlier source code could alter
these before ServerGameDLL003::Init runs.

The original 46-byte inner append reads the old
count from [array+0x0C], then calls the source
grow/increment function at 0x22278C50.
The original ensures at least one new slot exists,
increments the count, calls shift/move function
0x22278C10 with (oldCount, one element), and
writes the original source object pointer from
the caller's stack argument to array[oldCount].
Because oldCount is exactly the index BEFORE
the newly incremented count, the native shift
helper has zero remaining elements to move in
this append-only use. It returns the old index.

The original capacity helper at 0x22278C80
starts empty normal-policy arrays at capacity
**eight**. When already allocated, normal
growPolicy=0 doubles capacity until sufficient.
A positive grow policy increments capacity in
steps. A negative -1 policy enters a different
branch not faithfully reconstructed by the
host model.

The original capacity helper uses native CRT
allocation/reallocation; these original
allocator routines are NOT copied, called or
claimed bit-identical in Phase1827.

## New bounded source-shaped implementation

New portable C++17 header:

    include/sin_compat/original_dictionary_vector_phase1827.hpp

It reconstructs:
- Original 5-DWORD source array state layout;
- OldCount/newCount, initial capacity eight and
  normal capacity doubling;
- One pointer-token append at oldCount, with
  source count increment before the final
  array entry assignment;
- Empty array and a bounded host-owned 64-entry
  pointer table, never dereferencing original VAs;
- A host-supplied reserve callback instead of
  invoking the original CRT allocator;
- Added safe guards for unavailable capacity
  allocation, overflow and unmodeled negative
  growth policy without asserting this behavior
  was a native game error-return contract.

This models only source pointer-array behavior,
not actual original retail allocations, memory
addresses, construction lifecycles or database
lookups through the dictionary provider.

## Cross-phase end-to-end native Win32 proof

The new native MSVC x86 regression connects:
1. Phase1826 exact eleven source getter return values;
2. A real synthetic C++ THISCALL dictionary vtable+0x24
   method that forwards the FIVE original static
   dictionary object pointer tokens into the Phase1827
   source-shaped vector append model;
3. Phase1825 original six 23-byte shared array appends
   through the existing Phase660 insertion host;
4. The REAL earlier Phase660 AutoGameSystems model
   initializing seven synthetic source-shaped objects.

For each complete synthetic test case, the dictionary's
five static returned object tokens occupy indexes 0..4,
count becomes five, capacity becomes eight and
only one reserve is requested. The independent
AutoGameSystem array ends with seven objects
(one already seeded plus six original static labels).
No original source pointer is dereferenced by a
host provider.

Standalone portable regression runs:
- 257 five-static-getter insertion batches.
- Normal capacity transitions 0→8→16→32→64,
  through 64 host-owned pointer elements;
- Overflow refusal on 65th entry;
- First/9th allocation failure injections,
  preserving earlier accepted entries;
- Source grow-policy positive and unsupported
  negative paths with explicit host safety;
- Null original object token passthrough.

Native x86 regression executes 128 five+six selected
source batches and seven AutoGameSystem virtual Init
callbacks each, plus negative cases where static
construction has not been asserted or the native
dictionary provider is missing.

## Source auditor

Read-only owner-original source witness:

    research/tools/audit_sin_original_dictionary_vector_phase1827.py

It pins whole original 2006 server SHA, complete original
875B Init method, all five complete native source
method SHA256s, direct internal relative call targets
and exact opcode windows for pointer append, count
increment, cached pointer store and initial capacity8.
It also confirms original provider global/vtable and
five zero-valued original file-backed array fields.

Public CI runs only the --self-test fake-original
rejector, GCC, Clang ASan/UBSan, Ninja/CMake CTest
and native MSVC Win32 tests. It uploads no private
game executable bytes and does not execute any
original 2006 owner DLL.

### Reproduce

    python3 research/tools/audit_sin_original_dictionary_vector_phase1827.py --self-test
    python3 research/tools/audit_sin_original_dictionary_vector_phase1827.py --server /private/server.dll
    cmake -S research/tests/phase1827 -B build-phase1827 -G Ninja
    cmake --build build-phase1827
    ctest --test-dir build-phase1827 --output-on-failure

Native Win32:

    cmake -S research/tests/phase1827 -B build-phase1827 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1827 --config Release
    ctest --test-dir build-phase1827 -C Release --output-on-failure

## Remaining game startup blockers

This phase recovers the normal five-element dictionary
vector append behavior. It does NOT prove that the
five original static dictionary objects and six
AutoGameSystem objects completed their original
DllMain/static constructors before Init, nor that
the engine's actual dictionary registration services
are equivalent to the bounded host model.

Original later mandatory BOOL gates at 0x221AD8A0
and 0x22149B60 call much larger configuration-loading
functions, not yet decompiled. Exact retail x87 gamma
bytes remain to be compared on the owner's original
Windows runtime. Client.dll original app-system
initialization and real engine-facing replacement
DLLs remain incomplete.

No retail Windows game map boot, player spawn,
Android, Quest 3 or VR gameplay is claimed by
this source-derived host model.
