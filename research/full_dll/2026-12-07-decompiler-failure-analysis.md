# Instruction-level follow-up for normal decompiler failures

Based on the original authenticated PE32 bytes and MSVC RTTI inventory.
These are behavioral descriptions, not recovered source names.

## Server 0x222b64d0, 0xDA bytes

Creates/emits a dynamic_difficulty event. Manager global 0x225721c4,
vtable +0x18 called with ("dynamic_difficulty",0); null result exits.
Helper 0x22288a40 returns an object or null; if non-null call its
vtable +0x08 and dereference the returned word for owner; otherwise -1.

Event calls in observed order:

| Key | Vtable byte offset | Value |
|---|---:|---|
| descriptor | 0x28 | argument 1 |
| owner | 0x28 | helper-derived word or -1 |
| subject | 0x28 | -1 |
| name | 0x30 | argument 2 |
| decision | 0x28 | argument 4 |
| value | 0x2c | argument 3, raw 32-bit word |
| x | 0x2c | argument 5 points to word +0 |
| y | 0x2c | argument 5 points to word +4 |
| z | 0x2c | argument 5 points to word +8 |

Then manager vtable +0x1c receives (event,0). Plain ret (caller cleans
arguments). Likely integer/string/float/integer/vector-pointer signature;
exact type and original name not independently authenticated.

## Client 0x2412e5c0, FX_Cube virtual slot 1

RTTI candidate vtable associates the routine uniquely with FX_Cube.
ECX is saved to ESI. Global interface object at 0x2433f69c, virtual
offset 0xc4, called with (this->word_34,0). Three local floats initialized
to -1,-2,-3; indirect call through 0x242fc498 with ECX pointing to local
vector, x87 result discarded. Six calls to 0x2412e760 use axis permutations
and words at this+0x0c..0x20, with scalar expressions (L+1)*0.5 and
0.5-L*0.5 for each local L. Confirmed constants at 0x242de308 and
0x242de348 are 1.0 and 0.5. Final operation subtracts the stack double
argument from this+0x30 (f32); ret 8. Likely cube effect update, exact
method name and helper contract unknown.

## Client 0x242488c0, math runtime dispatch

Tests global 0x2438f300, checks MXCSR mask 0x1f80 and x87 control-word
mask 0x7f; tail-jumps to 0x2424cba9 when enabled and both match,
otherwise takes 0x24248954. Neighbor 0x24248900 has similar dispatch,
with optimized tail 0x2424cb90. Later FYL2X and IEEE-754 exponent tests
indicate floating-point math implementation; no exact function name
claimed. x87 stack contract and exceptions unresolved.

Assembly preserved for every failed C export in the private final archive.
No SDK signature or gameplay execution claim.
