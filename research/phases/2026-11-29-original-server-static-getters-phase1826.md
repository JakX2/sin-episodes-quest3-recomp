# Phase1826: eleven complete original 2006 PE32 static object getters, five dictionary registrations, six AutoGameSystem appends

## Discovery: registration object factories do NOT allocate

Phase1824's authenticated entire 875-byte server Init method
identified an unimplemented 17-call registration block between
the required sv_cheats lookup and second GAMEEVENTSMANAGER002
resource file. Phase1825 recovered the complete 23-byte shared
array append helper invoked six times inside that block.

Now ALL ELEVEN original object-producing direct calls are
recovered **fully** from unchanged 2006 server.dll:
five return object addresses passed into the same original
dictionary provider's virtual byte offset +0x24; six return
addresses passed into the Phase1825 23-byte array append
wrapper. Each getter is exactly six bytes long and has this
complete source semantics:

    uint32_t Getter() { return FIXED_ORIGINAL_STATIC_OBJECT_VA; }

Each is the original x86 MOV EAX, immediate address;
RET. None of these eleven getter bodies allocates memory,
constructs an object or queries another service at Init time.
The referenced objects must already exist in the original
process's static memory space. This DOES NOT prove
all eleven static object constructors completed correctly.

Unchanged whole original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Complete original ServerGameDLL003 Init source:
VA 0x221E7640, 875B, SHA256
abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

## Exact five dictionary static source addresses

| Complete native 6-byte getter VA | Original Init CALL site | Returned static object VA |
| --- | --- | --- |
| 0x22273BE0 | 0x221E7868 | 0x2251BA84 |
| 0x2222ECA0 | 0x221E787F | 0x22575288 |
| 0x2209DF20 | 0x221E7896 | 0x224E250C |
| 0x221C2F90 | 0x221E78AC | 0x2250967C |
| 0x22091790 | 0x221E78C3 | 0x224E1E4C |

The original Init loads the dictionary provider pointer
from source global **0x2251BA80**, whose original
file-backed DWORD is **0x2251BA90**. The object's
native x86 vtable pointer at 0x2251BA90 is
**0x22454CBC**, with virtual slot9 (byte offset +0x24)
pointing to original method **0x22278BD0**.

That function is entirely 16 bytes, original SHA256
3a8efb448db7c64e88254d2123072b7b63b49173c387e266358e52b0fc96fce2.
It takes the one original pointer argument, forwards
a pointer to its x86 stack argument to an internal
registration helper, then returns RET 4.

Each dictionary getter is invoked by its original
x86 callsite, then the returned EAX is PUSHed and
the provider is called via native x86 THISCALL
virtual byte offset +0x24 at original
0x221E7874, 0x221E788B, 0x221E78A2,
0x221E78B8 and 0x221E78CF. The original does not
inspect a BOOL return after these calls.

The dictionary provider's complete underlying
vector allocation and insertion is NOT reconstructed
in Phase1826. The test only checks the observed
source virtual callback ABI and source address
arguments against synthetic provider objects.

## Exact six AutoGameSystem static source addresses

| Complete native 6-byte getter VA | Original Init CALL site | Returned static object VA |
| --- | --- | --- |
| 0x221F3DB0 | 0x221E78D2 | 0x22572AE0 |
| 0x2220D900 | 0x221E78DD | 0x22513AE0 |
| 0x222F0FA0 | 0x221E78E8 | 0x22595F58 |
| 0x222B67D0 | 0x221E78F3 | 0x22521864 |
| 0x2225F8E0 | 0x221E78FE | 0x2257AE9C |
| 0x221B4E50 | 0x221E7909 | 0x22507558 |

Each returned source original address is passed to the
same fully reconstructed Phase1825 original 23B array
append helper through direct CALLs at
0x221E78D8, E3, EE, F9, 7904 and 790F.
The source original 24-byte caller stack cleanup at
0x221E791C remains relevant and unchanged.
The original array append helper invokes the existing
Phase660 native insert callback at 0x221F54F0.

## Implementation and strict source safety

New code:

    include/sin_compat/original_server_static_getters_phase1826.hpp

A constexpr eleven-entry original-static-address
source manifest covers the complete getter/callsite
pairs and identifies dictionary vs AutoGameSystem
objects. All original source virtual addresses are
INERT uint32 labels, not host memory pointers.

A bounded test-only selected-source function:
1. Requires an EXPLICIT synthetic test fixture assertion
   that the eleven static objects are already initialized.
   Without this assumption, it refuses immediately.
2. Calls an ACTUAL native synthetic x86 C++ dictionary
   provider's vtable slot9 with each of the five
   original static object addresses as opaque tokens,
   verifying order, pointer size and virtual ABI.
3. Invokes the Phase1825 AppendSix wrapper with the
   SIX source-authentic original pointer tokens,
   using existing Phase660 array insert callbacks.
4. DOES NOT claim actual original static constructors
   ran, or that the original retail dictionary provider
   is reconstructed or executable.

The existing Phase1824 startup integration has a new
separate test-only option to use all eleven source
static object tokens rather than invented six-factory
returns. Its normal mode STILL stops at the original
first missing registration source site 0x221E7861,
since real static object construction and dictionary
insertion semantics need more evidence. Even the
fully-synthetic selected-source mode STOPS at the
two remaining mandatory BOOL startup gates, never
returning a successful game DLL Init result.

## Verified host-only regression design

Native MSVC x86 tests compile actual C++ vtable+0x24
dictionary slot9 and call the previously existing
Phase660 AutoGameSystems implementation using a
seven-entry synthetic array:
one seeded fixture system plus all six
source-authentic game-system singleton addresses.

- 256 independent selected-source registration runs.
- Exactly 5 dictionary callback invocations with the
  original five absolute source labels and in order.
- Exactly 6 original Phase1825 source array appends with
  the six static source object labels, count updates.
- Seven Phase660 source virtual slot0 initialization
  callbacks for each synthetic array.
- Fail-closed when original object construction state
  is unverified (the DEFAULT).
- Fail-closed without synthetic dictionary provider.
- Six source-ordered partial array insertion failures.
- Extended full Phase1824 native x86 Init integration
  with explicit synthetic static-construction assertion,
  still refusing missing final original BOOL gates.

Owner-only read-only original PE32 auditor:

    research/tools/audit_sin_original_server_static_getters_phase1826.py

It authenticates complete whole original server.dll SHA,
complete 875-byte Init SHA, ALL ELEVEN complete six-byte
function SHA256s, their exact returned 32-bit original
object addresses, 11 direct original callsite rel32
targets, five +0x24 virtual-call instructions, source
provider global and static object vtable data, the
entire 16-byte slot9 method SHA256 and six Phase1825
array call edges. Public hosted CI uses ONLY
--self-test fake-original rejection and synthetic
native C++ test objects, without any commercial DLLs.

Reproduce:

    python3 research/tools/audit_sin_original_server_static_getters_phase1826.py --self-test
    python3 research/tools/audit_sin_original_server_static_getters_phase1826.py --server /private/server.dll
    cmake -S research/tests/phase1826 -B build-phase1826 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1826 --config Release --parallel
    ctest --test-dir build-phase1826 -C Release --output-on-failure

## Remaining boot conditions

All eleven helper-return values are known, but their
original object constructors, object vtables and the
dictionary registration backend need further original
source analysis or owner original runtime verification.
The two original required BOOL startup gates
0x221AD8A0 and 0x22149B60 remain unimplemented.
Math/gamma requires exact original x87/FPU output
verification, and the original client.dll still
requires complete startup to create a playable
Windows engine replacement before Android/Quest 3.

No game DLL Init success, Windows map load,
Android/VR renderer, Quest 3 scene or
working playable reconstructed client/server
DLL is claimed from Phase1826.
