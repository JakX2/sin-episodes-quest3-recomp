# Phase1820: decompile original server required sv_cheats registry lookup and native game-event interfaces

## Original 2006 PE32 evidence

Phase1811's authenticated ServerGameDLL003 Init tail proved that
the original server registers two event-resource files through
GAMEEVENTSMANAGER002 and REQUIRES a nonnull pointer to the
convar named sv_cheats before further startup.

This phase moves inside the original source lookup function
instead of simulating a magical lookup service. The actual
2006 PE32 server.dll function at VA 0x2225BC00 is only
**54 bytes**, with whole-function SHA256:

    ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63

Unchanged whole original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

The original 875-byte ServerGameDLL003 Init method is SHA256
abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

Original Init calls lookup at VA 0x221E784C with
string literal sv_cheats from 0x224428E4, then
writes the result to original global 0x22575E68.
The original immediately branches to failure
VA 0x221E79A1 if EAX is null.

## Exact original 54-byte lookup semantics

The retail function at 0x2225BC00 performs the following
source-proven steps in native x86:

1. ESI = DWORD at the original linked-list
   head **0x2257AC28**.
2. If the head is NULL, return EAX=0.
3. For each node, call the object's
   x86 THISCALL virtual byte offset **+0x10**
   (slot 4), which returns a name pointer.
4. Push that returned name and the requested
   name, then call source CRT helper 0x223A5574,
   which implements case-insensitive comparison.
   The original helper itself calls native
   byte case-conversion routine 0x223A72DA.
5. If comparator EAX==0, return the actual NODE
   pointer, not the name pointer or a copied value.
6. If unequal, advance ESI to DWORD[node+0x04]
   and continue until null. A null result is failure.

Original register/list node starts at [node+0x00]
with its C++ x86 vtable pointer, and its linked
next pointer is [node+0x04]. The original loop
has NO cycle guard. This source reconstruction
adds a maximum 64-node/cycle safety limit for
synthetic tests, never claiming original behavior
would abort a cyclic list.

The original 2006 CRT comparer uses locale
case mapping. The portable synthetic subset
only uses ASCII case-folding, which is sufficient
to test literal sv_cheats and its ASCII casing
variants. Non-ASCII equivalence is NOT proven.

## Game-event resource virtuals

The same original 875-byte server Init method
calls an engine-supplied GAMEEVENTSMANAGER002
virtual byte offset **+0x04 (slot1)** twice:

| Original Init VA | Original literal | Original event manager pointer |
| --- | --- | --- |
| 0x221E783F | resource/gameevents.res | original global 0x225721C4 |
| 0x221E7924 | resource/ModEvents.res | original global 0x225721C4 |

Both original calls take a single resource path
string argument and neither callsite immediately
checks its return value before continuing.
There are MANY original bootstrap operations
between these two event virtual calls.
In particular, one opaque native helper
0x221E6450 runs after the first event resource
but BEFORE the sv_cheats lookup, and a long
series of game subsystem registrations occurs
between lookup and the second event file.
Those operations remain to reconstruct.
The new mock test calls these three selected
events in source order but DOES NOT represent
a complete successful ServerGameDLL003 Init.

## Native test-only implementation

Header:

    include/sin_compat/original_server_events_svcheats_phase1820.hpp

It uses actual native 32-bit Windows interface
objects from the synthetic test EXE, with exact
original C++ 4-byte vtable pointers and offsets:
- ConVar item name getter THISCALL virtual slot4;
- ConVar linked-list next pointer byte offset4;
- Game event loader THISCALL virtual slot1.

A test-only routine visits the list and returns
the original matching node pointer/token.
Another selected-startup probe models only:
first game-events resource call, required
sv_cheats lookup, and second resource call
only if the required lookup found a node.

Even if both event calls and sv_cheats lookup
succeed, the test reports
**fullOriginalInitImplemented=false** because
the original math initialization, intervening
helpers and THREE additional later mandatory
boolean startup gates remain unimplemented.

No original file or engine virtual method is
invoked in the native Win32 test; the objects
and code are all generated independently
for this regression.

## Tests

Native MSVC x86 tests include:
- Actual x86 virtual +0x10 name getter on a
  three-node linked list with next at native +4.
- Source case-insensitive match for sv_cheats
  (including uppercase/mixed-case examples).
- First-node, middle-node and last-node
  selection; null/no-match returns failure.
- Original-linked-list cycle host safety guard.
- Two actual game-event virtual+4 resource
  calls, with exact original file path names.
- Event provider callbacks returning false
  are not treated as original immediate failure.
- Empty or nonmatching convar registry
  prevents the later event-resource call.
- Null event-provider host safety refusal.
- No successful retail Init, map boot or
  proprietary engine code executed.

A read-only owner-private Python auditor
verifies the entire unchanged original 2006
server.dll SHA, whole 875-byte Init SHA,
whole 54-byte lookup function SHA,
the original registry head load, vtable+0x10
get-name opcode, linked node+4 traversal,
native case-insensitive CRT rel32 target,
sv_cheats required lookup branch,
two original GAMEEVENTSMANAGER002 virtual+4
callsite opcodes and three original literals.

Public Linux CI runs its invented-byte
counterfeit-original rejector without
any proprietary game DLL bytes.
Dedicated Windows MSVC Win32 CI runs
real x86 interface calls with synthetic
objects, and earlier math/Init regressions.

### Reproduce

    python3 research/tools/audit_sin_original_server_events_svcheats_phase1820.py --self-test
    python3 research/tools/audit_sin_original_server_events_svcheats_phase1820.py --server /private/server.dll
    cmake -S research/tests/phase1820 -B build-phase1820 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1820 --config Release --parallel
    ctest --test-dir build-phase1820 -C Release --output-on-failure

## Remaining boot dependency

The original ConVar list must be populated
at the appropriate retail runtime point and
original game-event manager must be provided
by actual engine factories. This phase only
proves the original source ABI and selected
behavior with synthetic providers, not that
the real engine has completed its
game-event registration or sv_cheats
initialization.

The original server still has other unresolved
native helper functions and later required
bool startup gates. The client must finish
app-system registration and HUD/entity systems.
No executable non-forwarding original
Windows game DLL, Android or Quest 3
engine startup is proven.
