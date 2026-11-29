# Phase1821: fully decompile two original server ConVar-registration startup helpers

## Actual original 2006 PE32 evidence

Phase1820 recovered the original 54-byte ConVar name lookup
required by ServerGameDLL003 Init to resolve sv_cheats.
The source original 2006 server startup order at
0x221E783F–0x221E785B also contains a preceding
ConVar register/developer-resolution helper at
original 0x221E6450.

This phase recovers BOTH its complete 35-byte
wrapper and the underlying complete 36-byte
ConVar registration traversal at original
0x2225B350, not just a synthetic no-op.

Unchanged whole original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Whole original ServerGameDLL003 Init:
875 bytes at VA 0x221E7640,
SHA256 abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

| Function | Original VA | Entire length | Complete original SHA256 |
| --- | --- | --- | --- |
| ConVar registration dispatcher | 0x2225B350 | 36 bytes | 50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79 |
| ConVar registration + optional developer wrapper | 0x221E6450 | 35 bytes | 93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470 |
| Phase1820 required sv_cheats lookup | 0x2225BC00 | 54 bytes | ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63 |

## Complete original 36-byte registration loop

Original function 0x2225B350 accepts ONE x86 stack DWORD,
a pointer to the registration-accessor interface context.
The wrapper passes original constant VA **0x22510164**.

The original 36-byte body:
1. Reads original linked-list head DWORD[0x2257AC28].
2. Writes its sole caller argument to
   registration global DWORD[0x2257AC2C]
   EVEN IF the list head is null.
3. For each node in that original linked list:
   - loads its x86 vtable pointer;
   - reads and SAVES its next pointer from
     [node+0x04] into ESI **BEFORE the callback**;
   - calls the current node's virtual byte offset
     **+0x20, slot8**, with no stack arguments;
   - moves to the previously SAVED next pointer,
     even if the registration callback rewired
     the node's linked-list next field.
4. Returns plain RET. There is NO native cycle
   guard, and no BOOL return is checked.
5. The original source includes no registry rollback
   and does not erase the head after traversing.

That save-before-callback operation is a crucial
lifecycle detail. A reconstruction that reads the
next pointer AFTER callback can silently skip
ConVars if the register method modifies its
own linked-list node.

The original helper stores the source pointer
VA 0x22510164, not a fully deciphered interface
identity. This phase preserves it as inert
opaque source metadata rather than guessing
its underlying registration object.

## Exact 35-byte wrapper + developer lookup

Original server Init at **0x221E7842** calls
0x221E6450 immediately after loading the first
game event resource. The 35-byte wrapper:

1. Pushes source context pointer 0x22510164
   and calls the 36-byte register traversal
   at source 0x2225B350.
2. Fetches the earlier acquired VEngineCvar002
   factory interface from original source global
   DWORD[0x225721A0], and calls the interface's
   native x86 THISCALL virtual byte offset
   **+0x0C (slot3)** with the original literal
   string **developer** from original VA 0x22441F34.
3. Stores the returned EAX pointer to original
   global DWORD[0x22571C58].
4. Does NOT immediately fail Init if the returned
   developer pointer is null.

The source then invokes the Phase1820 54-byte
required sv_cheats registry scan at 0x221E784C,
writing its result to 0x22575E68, and aborts
the original Init if sv_cheats is absent.

The source difference is important:
developer NULL is **not immediately fatal**,
whereas sv_cheats NULL is **immediately fatal**.

## Native MSVC x86 test implementation

Source:

    include/sin_compat/original_server_cvar_register_phase1821.hpp
    tests/test_original_server_cvar_register_phase1821.cpp

Original 2006 PE32 addresses are INERT host metadata.
The new code calls ONLY synthetic C++ test objects
provided by the native Win32 test EXE, never any
real original game DLL, Source engine or original
function pointer.

ConVar node has x86 vtable+0x20 Register method,
and next field at native byte offset+4.
The mock engine VEngineCvar002 object exposes
native x86 virtual+0x0C GetDeveloper method.
The previous Phase1820 native original-source
model supplies ConVar name getter +0x10,
linked list next+4, and game events virtual+0x04.

Tests specifically verify:
- Saved next pointer BEFORE register callback,
  including a first callback which deliberately
  mutates next to null but does not stop source
  iteration over the remaining nodes.
- Exactly three Register virtual slot8 callbacks
  in their original linked-list order.
- Original registration accessor global metadata
  stored before calls even on empty list.
- Optional developer lookup via engine virtual slot3
  and exact source literal developer.
- Developer return null is stored but does not
  prevent later sv_cheats required lookup.
- Missing sv_cheats suppresses the subsequent
  game-event resource call.
- Two original event resources have exact
  source names in source-selected order.
- Test-only cycle and null-provider guards,
  explicitly NOT attributed to retail x86.
- No claim that selected source steps amount
  to a complete actual game startup.

A private read-only source auditor verifies
whole original server SHA256, whole 875-byte
ServerGameDLL003 Init SHA256, complete 36B
registration function SHA256, complete 35B
wrapper SHA256, exact source registration
head/accessor globals, original saved-next
opcode BEFORE slot8 call, native developer
engine virtual slot3 and result global,
source developer name literal, and all
relevant original direct CALL edges.

Public GitHub Linux workflow runs only
original-free fake-PE rejector checks.
Native Windows CI compiles and executes the
real source-shaped x86 interface methods
against synthetic EXE objects.

### Reproduce

    python3 research/tools/audit_sin_original_server_cvar_register_phase1821.py --self-test
    python3 research/tools/audit_sin_original_server_cvar_register_phase1821.py --server /private/server.dll
    cmake -S research/tests/phase1821 -B build-phase1821 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1821 --config Release --parallel
    ctest --test-dir build-phase1821 -C Release --output-on-failure

## Remaining boot conditions

These two complete original x86 function
reconstructions remove another genuine
server startup source unknown. They do
NOT reconstruct Source engine's actual
VEngineCvar002 implementation or register
the game's real ConVars in a running engine.

The original math bootstrap, auto game-system
subsystem registration, three mandatory
late Init gates and game module shutdown
are still separate startup requirements.
The client still requires complete app-system
initialization. No playable Windows engine
replacement DLL, Android or Quest 3 boot
is demonstrated by this phase.
