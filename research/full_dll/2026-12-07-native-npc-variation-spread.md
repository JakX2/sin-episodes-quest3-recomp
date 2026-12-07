# Native NPC variation and attack spread, 2026-12-07

Original server.dll was reopened locally and SHA-256 verified:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
The following original ranges were decoded with GNU objdump and SHA-256
hashed directly from PE-backed bytes.

| Entry | Bytes | SHA-256 |
|---|---:|---|
| 222d7180 | 409 | fc716c7e2f0bf27fcd2e3d99f595b5db422e9698409c0c687cfcad080d7f9227 |
| 222d7070 | 99 | 7bee93f4ed64cad1b6196b256a168c4c8c4e63fe6fcf8ca5301d78a22e2d74e5 |
| 222d70e0 | 99 | 1c73c1193f5aba258e04638ea2247a40d4c6225bbb46c96ef449debcebc3b127 |
| 222d6e70 | 113 | 5f915b8da5f297335f754c077ecbf7e66a3869cb34bd1f92d7f97c633a1bfb77 |
| 222d3420 | 21 | fa565c44050e372741a1855d9aff6a39ba3b9c724726a7629391b041644dd38b |
| 222d4bd0 | 155 | f0076d82b38510150678bd0a8eb32ace1c0ab7075d2093440190439f5ada7029 |
| 222d7ee0 | 631 | e3189ca6fd7ef55db8d3ed4e2bcd35602c13599f32b51a074062bdd96cf2c7c8 |
| 222d7dc0 | 107 | db1a844efe66adec372fde33ef3b24410c48999b384dd5d02cbb974f22df0237 |

## NPC type variation

CSE1Rules table 2245f74c slot 99 points to 222d7180. Initial symbol
lookup must find a registered record; otherwise returns original
name before any probability operation. Reads parameter 6, and if
manager mode byte +0x1c is set, divides by wide endpoint1 (222d3420,
22523490 + index*28). Runs original zero/absolute probability gate.
Re-reads mode, multiplies threshold by 1.0 or binary64
0.699999988079071 (2245f3d0), narrows to float. Fresh parameter 6
sign determines direction: positive reads pair second, otherwise
first. Helpers 222d7070/222d70e0 use string inequality to determine
whether a replacement differs. Then a separate pair lookup retrieves
the selected replacement. 222d6e70 returns the input in both
positions when lookup misses; otherwise reads record +0x14/+0x18.
Re-read mode after every replacement; clear mode stops immediately,
set mode repeats probability gate and can continue along chain.
No hard iteration cap in reviewed retail routine. Host supplies
registry and terminating chain/draw behavior. Native strings model
values, not pointer identity.

Slot 105 (222d4bd0) is a separate probability gate based on manager
float +8, not the accuracy parameter. Computes binary32-constant
0.2 - (measure-1)*0.3 in x87, clamps above 0.5 before narrowing,
clamps below 0.2 after narrowing. No inferred gameplay label.

## Attack spread

222d7ee0 resolves three 32-bit name-pointer tokens from supplied
objects, folds each by XOR with its upper 16 bits, packs into a
48-bit key in NPC/weapon/target order. Null object contributes zero;
present object with null +0xc substitutes original empty-name token.
Cache hit returns stored three-float vector without reading current
accuracy or rule resource. On miss, original KeyValues lookup uses
class_names, weapon_class_names, target_class_names; on failure
logs warning and uses float 0x3e05a9a8 (0.13053f). Reads parameter 12
after rule resolution, multiplies base spread, narrows to float,
writes same scalar to all three vector coordinates, and caches it
through 222d7dc0. The fallback is also cached.

The original CSE1Rules constructor at 222d7e30 loads the path
scripts/rules_combat.txt (pointer at 22523608) with GAME search path.
Fetched original rules_combat.txt from the supplied Drive scripts
directory and confirmed the hierarchy and values: player rule zero,
generic NPC targeting player 0.13053, assault rifle/scattergun grunt
targeting player 0.08716, jetpack/elite targeting player 0.11320,
generic NPC target fallback in defined rules 0.04362. Source resource
is not modified or redistributed. Rule loader and exact name fallback
semantics are still separate host work.

## Native implementation and validation

native_difficulty/npc_variation.hpp and test_npc_variation.cpp add
semantic variant selection, manager probability, folded cache key and
spread cache. Host provides abstract 32-bit tokens and rule lookups;
never cast ARM64 pointers to retail addresses. Cache clear is an
explicit host action, not an authenticated invalidation event.
X87 floating-point fidelity is approximate. No live engine or
Android tests, no original code/binaries included, no root build
integration or new whole-module pseudocode. Main untouched.

CI run 47829397846: all three jobs completed successfully (x86-64
GCC/Clang, ARM64 GCC), including all existing difficulty tests and
new NPC/attack-spread tests with UBSan. No independent execution of
the original instructions claimed.

Next: recover original combat-rule fallback and cache invalidation
callers, NPC variant registry loading, and advisor scoring.
