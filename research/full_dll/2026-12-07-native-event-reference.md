# Native game event reference, 2026-12-07

Original engine, server and client SHA-256 digests match prior checkpoints.
Reopened original binaries and recovered engine table 0x202b0a60 for
GAMEEVENTSMANAGER002 and CGameEvent table 0x202b09e8. Disassembled with
GNU objdump. The prior callsite inventory contains 134 event-manager
call patterns, not necessarily every use. No new whole-module pseudocode.

## Reviewed contiguous original instruction ranges

| Module | Entry VA | Bytes | SHA-256 |
|---|---|---:|---|
| engine | 20090c90 | 98 | aa56eb96a7ae60ddba553df247290815b6d3f12565c83a914143ae2983a5d6d4 |
| engine | 20090d00 | 22 | d90dad3c1246e723b97e2bb15a2a12824241115d5a6c91a59d9fe3f00fc4ac0b |
| engine | 20090d20 | 19 | b1729d9a71e26fb955e43ec672c2af092d61b699dd730e4ce1f74cfb6b2d354d |
| engine | 20090ea0 | 269 | 5ad16898da5364a89390193163449e7e8c668d9584c4bdabf0e2ea1424c1cd36 |
| engine | 20091aa0 | 23 | 4e8bdfad8263f80af60997088d7dbd6b387e0161e41cd8472727345ac72c1ef6 |
| server | 222b64d0 | 218 | ced0637d1c68f71408cb3836f6d6f4757fead802a02b6cef6cd36350d815db65 |
| engine | 20090380 | 36 | bacefe84bbf4156ba2c615df897f80cdd46c14fa00fa71fabcb3f0596590b06b |
| engine | 200903b0 | 36 | df31527b0de4af51c1ab42d75b5d70cd804f2b025fd95e601d2562c425dbc741 |
| engine | 200903e0 | 19 | 9261a6fa33a70a2836a8e50f5aea537782ee7432486bc2ce41606c0e3c344008 |

Manager slot 6 rejects null/empty name, then unknown descriptor (lookup
0x20091ac0 is exact case-sensitive). Descriptor +0x38 equal to zero
rejects unless force byte set; negative raw count passes this gate.
Then allocates and constructs a 12-byte original event. Allocation
failure returns null. Slot 7 passes BL=0 and caller flag into shared
dispatch; slot 8 passes BL=1 and flag=0. Shared dispatch rejects null,
rejects invalid descriptor and releases invalid non-null event, then
visits listener records and releases the valid event after dispatch.
Manager slot 10 tail-jumps to event deleting destructor for non-null.

Listener numeric kind admission:
0 and 3: server only; 1 and 4: client only; 2: server only and no-broadcast
false. Kinds 3/4 receive underlying KeyValues pointer, other admitted
kinds receive event pointer. Other numeric values fall through to the
event-pointer dispatch. No original enum names asserted.
Debug logging, live iteration/reentrancy and networking are not modeled.

## Dynamic difficulty producer

Server 0x222b64d0 calls manager slot 6 with dynamic_difficulty and false.
Null exits without resolving owner. Calls helper 0x22288a40, then writes
descriptor, then reads resolved owner's virtual ID (or -1 when null).
Writes owner, subject=-1, name, decision, value and x/y/z in that order.
Manager slot 7 gets event and false, result ignored. Original slot 10
of CGameEvent sets integer via key creation helper, slot 11 sets float
word, slot 12 delegates string setter. Verified literal key strings
directly from original PE data. Original game resource GameEvents.res
SHA-256 23cc8c5db6c14ed640e9e4f602803b3c551972fe4fb6414c77c59fe2cd63f3ca
declares descriptor/advisor/decision/value as local. The server producer
instead writes nine fields, without advisor. serverevents.res does not
contain this event. Do not equate declaration with actual payload or
infer wire serialization. Resource is not modified or redistributed.

## Portable reference

native_events/event_reference.hpp implements creation predicate, dispatch
payload selection and the dynamic difficulty producer. Host owns event
creation, owner identity and fire. Native unique_ptr ownership and
string_view are deliberate host policy, not a retail ABI. Original global
manager can be reloaded before firing; the reference uses one stable host.
Owner borrowed lifetime must span the descriptor write and ID read.
No full event manager, schema parser, listener registration/removal,
KeyValues implementation, network serialization, or difficulty algorithm
claimed. No root build integration yet.

Local GCC and Clang C++17 -O2 -Wall -Wextra -Wpedantic -Werror
-fsanitize=undefined: 24 creation cases, 22 dispatch cases, 3 producer
scenarios passed per compiler. These are semantic fixtures, not live
retail differential tests. CI run 47774586305 in progress at check.
Cumulative successful pseudocode inventory unchanged at 63565.
No original binaries or raw code published; main unchanged.
