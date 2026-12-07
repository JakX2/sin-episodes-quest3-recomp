# Native difficulty adjustment reference, 2026-12-07

Original server.dll was reopened and SHA-256 verified:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
Decoded original instructions with objdump and mapped preferred addresses
to PE section bytes.

| Entry | Length | SHA-256 |
|---|---:|---|
| 222d3490 | 181 | d4fd1d9de9e127ffd591c1436b62b791600b9bd874e6b07b51129822840d41da |
| 222d3550 | 167 | f1ff3f6df27dceef794600d8d08f59d4a60234b66851637484d12ad0d93288f2 |
| 222d3600 | 36 | ef076e4bdfd45c700dbab55deac9cc90b02023c96892956e492fea24c6cc4374 |
| 222ba470 | 109 | a6448b7067b3824ba6b5cf40a3c370b47429f2790a272d728da2bb6907da0c9f |

Recovered fourteen original literal parameter names via 222d3360 and the
pointer table at 2245f04c. Each 28-byte record at 22523478 contains current,
two interpolation endpoints, two ordinary bounds, two alternate bounds.
222d3490 computes endpoint0*(1-t)+endpoint1*t for all fourteen, without
clamping t. 222c09a0 maps ten adjustment indices to parameter indices
via 22521e80; 222c0a90 reads five signed float deltas per adjustment from
22521ea8. Compiled native table dump compared byte-for-byte against
original 392+40+200=632 bytes, exact match. These are stored defaults,
not a claim about values after runtime initialization.

222d3550 selects ordinary or alternate pair based on flag, swaps the
selected endpoints when the alternate pair is reversed, adds delta to
current using x87, checks upper bound before narrowing to binary32,
then lower bound after narrowing. Writes the result regardless of
whether the change exceeds the original binary32 epsilon at 22436230
(0.0001f). Reports success only for a strict change beyond old +/- epsilon.
222ba470 reads +0x8c when level>2 and +0x8d otherwise, looks up the
parameter and signed delta, invokes mutation via 222d3600 and calls
222b9de0 only on success. The latter resolves the player and has
additional side effects; represented by host callback, not reconstructed.
No claim that the flags' generation, candidate enumeration, advisor
scoring, or downstream NPC/damage consumers are complete.

Native header uses bounds-checked indices as a deliberate safety
policy and long double as an approximation of x87, not exact emulation.
Local GCC and Clang C++17 -O2 -ffp-contract=off -Wall -Wextra -Wpedantic
-Werror -fsanitize=undefined both passed the test executable. 200
adjustment/level/flag combinations check routing, callback and unchanged
unrelated parameters against the native primitive; separate assertions
exercise interpolation, clamping, reversed bounds, epsilon equality
and NaN. Not retail differential execution. CI extended in 3ee0033.
Research-only; no active gameplay module changes, no device tests,
no new pseudocode exports. Main unchanged. Next: candidate flag
generation and original adjustment consumer/reporting paths.
