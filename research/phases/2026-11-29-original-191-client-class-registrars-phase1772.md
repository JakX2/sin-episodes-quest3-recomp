# Phase 1772: 191 directly registered original client network classes

## Source identity and scope

The only original used is the unchanged 2006 PE32 SiN Episodes
\`client.dll\`, SHA-256
\`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d\`.

This phase extends Phase1771's 66-function inventory and original CRT
order with a **second** complete registration family.

| Source family | Function count | Original full body | Record initialization |
| --- | ---: | ---: | --- |
| Direct simple | 66 | 21 bytes each | Existing static \`ClientClass\` record |
| Direct inline | 125 | 61 bytes each | Writes all four pointer fields during CRT startup |
| **Source-proven direct total** | **191** | | **191 unique descriptors and network names** |

All 191 functions are called exactly once from the authenticated **1,582
non-null function-pointer** CRT initialization table at original
\`0x242F3000..0x242F48BC\`. Their *relative* initializer order and
individual input fields can be reconstructed from their original code
and the exact array.

The 61-byte inline family uses the following source sequence:

1. Load the old \`ClientClass\` list head global at \`0x2433FD90\`.
2. Initialize the class record's network-name pointer at \`+0x08\`,
   creator at \`+0\`, event creator at \`+0x04\`, and RecvTable at \`+0x0C\`.
3. Link the old head at descriptor \`+0x10\`.
4. Store this descriptor's source address in global \`0x2433FD90\`.
5. Return. The original source instructions do not assign classId at \`+0x14\`.

The 21-byte simple family performs only steps 1, 3, 4 and 5, because its
24-byte class records already contain the four pointer fields in the
original initialized \`.data\` section.

## Authentic manifest and uniqueness

The original 191-class inventory, ordered by **CRT ordinal** rather
than source code address, hashes to

\`a203815497aac4e43cb927ee28b588177162a2218693e0a0c972079d36176464\`.

The manifest locks each initializer's CRT position, original function
address, family, original class-record address, creator/event-creator
pointers, network-name pointer, original RecvTable pointer and readable
network class name.

The exact original contains **191 unique class records** and **191
unique network names**. In these two families, **149 use ordinary class
creators** and **42 use event creators**, with none having both creator
pointers non-null. The 42 event creators correspond to temporary or
effect-style network entities.

Examples from the authenticated source manifest:

| Original network class | CRT ordinal | Family |
| --- | ---: | --- |
| \`CBaseTempEntity\` | 2 | 21-byte static |
| \`CPrecipitation\` | 16 | 61-byte inline |
| \`CTEGaussExplosion\` | 40 | 61-byte inline |
| \`CWorld\` | 597 | 21-byte static |
| \`CPlayerHand\` | 1250 | 21-byte static |
| \`CNPC_EliteGrunt\` | 1291 | 21-byte static |
| \`CPropAirboat\` | 1339 | 61-byte inline |
| \`CWeaponPistol\` | 1432 | 61-byte inline |
| \`CWeaponCrowbar\` | 1462 | 61-byte inline |

The original text section has precisely **191 direct absolute-address
writes** of the constant class-head global, **192 matching EAX head
loads** (191 registrars plus the VClient011 getter), and **one**
register-based direct global head store in the separately authenticated
generic 46-byte \`ClientClass\` constructor. Thus all **direct
absolute-address static registrations** have been classified.
This does *not* prove there are no indirect writers or runtime
class additions through the generic constructor or other mechanisms.

## Engine and decompilation implications

The synthetic model validates both registration families and their
24-byte record layout under explicit test-controlled CRT ordinal order.
It models class ID preservation and fail-closed rejection of invalid,
duplicate and non-monotonic test registration data. Those additional
refusals are **host safety gates**, not claims about the original
source's unchecked absolute writes.

The original RecvTable pointers are still *source address labels* and
must not be passed to a game engine. A completely populated host-owned
Phase1770 \`DT_BaseEntity\` table does not mean original networking
works. The runtime decoder, class IDs, entity ownership, engine-side
callbacks, and the final linked-list state after all possible dynamic
registrations remain unverified.

**No retail \`VClient011.slot5\` or \`ClientClass.recvTable\`
publication. No commercial DLL bytes committed. Not playable.**

## Reproduction

Public original-free:
\`python3 research/tools/audit_sin_original_client_191_registrars_phase1772.py --self-test\`

Owner-original:
\`python3 research/tools/audit_sin_original_client_191_registrars_phase1772.py --client /private/original/client.dll\`

Optional complete line-oriented manifest, which requires the unchanged
owner binary:
\`python3 research/tools/audit_sin_original_client_191_registrars_phase1772.py --client /private/original/client.dll --show-class-manifest\`

Next: independently authenticate Source's network decoder, the
generation/assignment of class IDs, and game engine class-enumeration
lifecycle before making any game-facing ClientClass list available.
