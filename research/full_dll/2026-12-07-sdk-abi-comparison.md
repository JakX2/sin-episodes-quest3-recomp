# SDK ABI comparison checkpoint, 2026-12-07

Original SHA-256 verified. Compared indexed PE32 function ranges and registered
interface vtables with Valve SDK 2013 and AlliedModders Episode One SDK headers.
The Episode One headers have ServerGameDLL006 and VClient013, not SiN's exact versions.
No source-level equivalence or callable binary ABI is asserted.

| Audit | Server | Client |
|---|---:|---:|
| Registered interface slot records | 113 | 361 |
| SDK method-name candidates | 62 | 75 |
| Direct RET cleanup matches candidate | 56 | 60 |
| Direct RET cleanup unresolved | 5 | 15 |
| Direct RET cleanup mismatch | 1 | 0 |

Repeated registration and inherited slots share addresses; counts are slot
records, not unique recovered functions. RET cleanup does not prove a signature.
All 474 audit rows reproduced from the two input checkpoints with the included
Python script. The direct init-factory request inventory contains 17 server
and 22 client records; indirect and multiline requests excluded.

- ServerGameDLL003 vs SDK 2013 ServerGameDLL012; VClient011 vs VClient017.
- VEngineServer021 vs VEngineServer023; VEngineClient012 vs VEngineClient014.
- ServerGameClients003 slot 13 (0x221e8520) returns a cvar-like global field
  and RET 4, not the two-argument GetReplayDelay signature in the Episode One
  reference. Do not assign that SDK signature.
- GameMovement001: both retail vtables begin deleting destructor, movement
  routine, then three bounding-vector pointer getters. Server slots 2-4 at
  0x221eab80, 0x221eabb0, 0x221eabe0; client 0x24136330, 0x24136360,
  0x24136390. Each RET 4 and returns EAX pointer arithmetic. SDK 2013 places
  prediction tracking and DiffPrint before the vector getters and declares
  by-value return.
- VClientPrediction001: slot 8 (0x24195dd0) returns a local-player word at
  +0x1dc or zero and RET 0. View accessor candidates are at slots 9-14,
  displaced by one from SDK 2013. Exact name of slot 8 unknown.
- ServerGameEnts001 and VClientEntityList003: all 7 and 9 respectively have
  matching direct RET cleanup. Strong layout evidence, not proof of types.

## Weapon methods

19 candidate method pairs aligned on base weapon tables with a 14-slot
server/client displacement. Ammo type getters use exact 7-byte MOV/RET bodies
and matching network field offsets.

| Candidate | Server slot/address | Client slot/address |
|---|---|---|
| ItemPostFrame | 216 / 0x222aeed0 | 202 / 0x240934e0 |
| CheckReload | 221 / 0x222af450 | 207 / 0x24093a30 |
| FinishReload | 222 / 0x222af660 | 208 / 0x24093c10 |
| AbortReload | 223 / 0x222af810 | 209 / 0x24093d80 |
| Reload | 224 / 0x222af3d0 | 210 / 0x240939c0 |

Server Magnum overrides slot 216 at 0x22316b30. Before invoking its HL weapon
frame routine (0x222cd050), it checks a positive count at +0x57c and a due
clock at +0x580. If due, saves primary deadline, writes current time to that
deadline, decrements count, calls slot 226 (primary attack), restores saved
deadline, and if count remains, schedules +0x580 using current time plus
the f32 constant at 0x22478748 (0.05 seconds). Producer of count and original
member names remain unresolved. HL frame calls base frame then conditional
additional virtual hook and helper. Client Magnum slot 202 is 0x2420d9d0;
do not assume same override.

Retail base reload uses explicit stage values 2/3 and ACT_VM_RELOAD_START /
ACT_VM_RELOAD_END lookup, unlike the default SDK 2013 reload entry point.
FinishReload candidate transfers primary then secondary ammo with capacity
and reserve limiting, including server dirty notifications. Signed paths
and exact callback sequencing need verification before portable implementation.

References:
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/eiface.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/cdll_int.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/icliententitylist.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/iprediction.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/shared/igamemovement.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/game/server/iplayerinfo.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/shared/basecombatweapon_shared.h
- https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/game/shared/basecombatweapon_shared.cpp
- https://github.com/alliedmodders/hl2sdk/blob/episode1/public/eiface.h
- https://github.com/alliedmodders/hl2sdk/blob/episode1/public/cdll_int.h

Private archive sin_sdk_abi_recovery_20261207.zip (SHA-256
15a84034ad2c873ebcb31e4980429d4d85599171cf86fb7a5428a776baacc5db) contains
CSV inventories, reference hypotheses and reproducible slot audit.
No new raw decompiler functions, engine load or gameplay test. No original DLLs
or raw pseudocode committed. Main unchanged.
