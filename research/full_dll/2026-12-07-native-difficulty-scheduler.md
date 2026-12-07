# Native dynamic difficulty scheduler, 2026-12-07

Previous event reference run 47774586305 completed all three jobs successfully.
Reopened original server.dll, SHA-256
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650,
indexed pseudocode and recovered static datamap CSV. CDynamicDifficulty
has 19 named datamap fields. Reviewed original objdump instructions.

| Original entry | Length | SHA-256 |
|---|---:|---|
| 222ba360 | 186 | 33bfd10766f781da17ad0e52563ca20394c938da75d6725c0e8715ff18e28bb3 |
| 222ba420 | 79 | 08528353ac7ea4bc0520ce517f628962da2a6f54a8857b0a8449644de14d6760 |
| 222bbbd0 | 149 | dc592ed8460138b92c2e68618039df0be8d6c9f687937a47e41469bc7b1ac172 |
| 222b9350 | 72 | d43dc96930398e9fe51f27308dcdd69f0d70e147aaea9dd26337d69d5163a699 |
| 222bc0e0 | 78 | eaed0b69c537c6276c01535bf0006e9e24a4cfb8b3cb5b3a609246250c94464c |

The timing tail of 222ba360 uses mode byte +0x1c: normal intervals
120/10, alternate 20/5, and copies intervals into next-decision and
next-combat fields. Full initializer and mode variable naming not claimed.
222ba420 tests ordered deadline <= input clock; if due, decrements positive
m_numSpedUpDecisions and multiplies interval by 0.5 (PE 223d9778),
schedules relative to supplied clock, calls 222b9e80 and then reads
m_canMakeDecision. True consumes permission; false still advances deadline.
The six-channel filter at 222bbbd0 and 222b9e80 uses expected level +0x40
and channel proposal +0x20. Channels 4/5 bypass; otherwise proposals
on same side of 2 but no farther from 2 than the expected level become 2.
222bbbd0 calls candidate builder 222baf30 for each channel in order.
A false result clears the low (<2) flag +0x8d or the other flag +0x8c.
Both flags start true, published after the loop.

222b9350 compares sample time strictly > +0x2c, then measure strictly
> +0x34. On increase, subtract one from m_flailingDeaths +0x24 and
clamp signed nonpositive result to zero (INT_MIN wraps to INT_MAX).
Regardless of measure comparison result on a due sample, stores measure
and clock +60 (PE 2245ca48). Exact meaning of measure unknown.

222bc0e0 invokes admission and only on true runs 222bae60, zeros two
pending fields +0x94/+0x98, calls 222bbbd0, 222bb0b0, 222bf510 on +0x78,
222bbac0 and 222ba4e0. Portable coordinator models order only; those
opaque stages must be supplied by a host. No weighting or candidate
selection logic inferred.

Local GCC and Clang C++17 -O2 -ffp-contract=off -fsanitize=undefined
passed all assertions, including 150 channel/level combinations, signed
edges, due/equality/NaN cases, refresh ordering, live candidate inputs,
death decay and coordinator order. New dedicated cross-platform workflow
at commit 3618d1b. Semantic tests, not retail differential execution;
native floating arithmetic may differ from x87 at edge cases.
Research-only header/test, no root build changes. No new pseudocode
exports, no game boot or Android device validation. Main untouched.
Next: recover candidate weight construction and selection, then gameplay
variable mutation/limits and advisor scoring.
