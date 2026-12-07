# Native difficulty weighted selection, 2026-12-07

Reopened original server.dll from local retained input and verified SHA-256
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
Decoded the following contiguous instruction ranges using GNU objdump and
hashed each range using the original PE section mapping.

| Entry VA | Bytes | SHA-256 |
|---|---:|---|
| 222bf3c0 | 114 | 4d2cf5193934b1cdcf33f031af911103218bdf0ed38f2bba7e5b3fe4727c53f3 |
| 222bf540 | 30 | 6364672c027d2ed3cce027e889552d2d697cfc011549242d94e1e710e0472fcb |
| 222bf510 | 16 | e4769363fafbe32a5041c1d57d71fedef77cf38c8feda0abb81c6533a5c4feaa |
| 222bb0b0 | 443 | d6c80585e214c79791c5300acbe0e20a19d44d5dc0d03a4df4cee77ba5bed356 |
| 222baf30 | 379 | 711303f4db1f9f4a228d8d06878c7876396dffeffc27d3915257b06517869a3b |
| 222ba470 | 109 | a6448b7067b3824ba6b5cf40a3c370b47429f2790a272d728da2bb6907da0c9f |

0x222c0700 indexes the original binary32 multiplier table at 0x22521d84:
15,12,0,18,20 for valid decision levels 0..4. Builder 222baf30 bypasses
level 2, otherwise multiplies the direction-specific base value by this
multiplier and appends candidate records. The record's channel, adjustment,
advisor value and weighted score reside at +0/+4/+8/+0xc. Exact advisor
metric, candidate enumeration and the bound-check logic remain unresolved.

222bf540 adds the record weight to the stored binary32 total before
inserting the record. 222bf3c0 calls the RNG slot 1 with [0,total] even
when empty, stores draw as binary32, scans nonnull slots accumulating
weights in x87, selects on ordered draw <= cumulative (equality allowed),
subtracts selected weight from stored total and nulls that slot. It does
not compact slots or apply a positive-weight filter. 222bf510 clears total
and two bytes before clearing owned list entries. Native implementation
models valid candidate records with value semantics, not raw pointers,
allocation failure in append, or original allocator/vector internals.

222bb0b0 repeats until two accepted attempts or pop returns null. Reads
live filtered channel decision, applies through 222ba470, discards rejected
candidate without consuming a pending slot. On success re-reads live
decision, builds 32-byte pending record with opaque helper calls and
stores to slot +0x94 or +0x98. Allocation failure stores null but consumes
the accepted attempt. Native select_two preserves those control-flow
semantics with explicit read/apply/record callbacks; no claim that record
contents or adjustment mutation are implemented. The host must clear
pending records beforehand per 222bc0e0. Callback implementations must
not mutate pool during the draw. Bounds checks on invalid level input and
native ownership are intentional host policies; long double accumulation
approximates x87 and is not universally bit-identical.

Local GCC and Clang C++17 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic
-Werror -fsanitize=undefined both compiled and executed the new tests
with exit 0. Tests cover table, empty draw, equality, holes, zero/negative
weights, unordered draw, no-match draw, retry, live decision reread, two
accepted attempts and a record callback that publishes nothing. These
are semantic tests, not execution of original retail code. Workflow
updated at eea7fdc to run both scheduler and weighted selection tests on
x86-64 GCC/Clang and ARM64 GCC.

No new whole-module pseudocode exports; raw inventory unchanged at
63565. No original binaries or raw machine code published. Main unchanged.
Next: resolve adjustment direction/bound admission in 222baf30 and
222ba470/222d3600, candidate enumeration, and actual gameplay mutation
before claiming full adaptive difficulty reconstruction.
