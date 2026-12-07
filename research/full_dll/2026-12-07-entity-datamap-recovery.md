# Entity factories, datamaps and original engine interfaces — 2026-12-07

Authenticated five inputs against the game/SDK intake checkpoint: both gameplay DLLs, engine.dll, SinEpisodes.fgd and base.fgd. Reused the indexed pseudocode and RTTI inventory.

## Recovery counts

- 510 unique server entity names with exact static registration instruction patterns, PE-backed factory objects and matching CEntityFactory<T> RTTI; 470 distinct factory RTTI types. Two executable virtual methods per factory.
- 452 FGD declaration headers, including 387 non-base declarations. 360 non-base declaration records match static entity names (359 distinct names). 27 non-base declaration records unmatched. This is not a full editor grammar or proof of runtime availability.
- 37 original engine static interface registration records, using the inlined linked-list registration pattern. CreateInterface export 0x200cc100; registry head 0x203e4370. Both VEngineClient011 and VEngineClient012 are actually registered, not merely string references.

| Metric | Server | Client |
|---|---:|---:|
| Candidate datamap initializers | 509 | 35 |
| Distinct map class names | 503 | 34 |
| Declared 52-byte records | 5162 | 421 |
| Static named records | 3639 | 325 |
| Records without static name pointer | 1523 | 96 |
| Named handler records with executable pointers | 481 | 0 |
| Distinct named handler addresses with existing pseudocode | 468 | 0 |

Datamap match requires an indexed function returning the map address and assigning array pointer and numeric count at map+0/+4. Class name read from original PE at map+8. The 52-byte records preserve type code, raw flags, normal and packed offset words, member/external names, count, byte size and submap pointer. Repeated class names, save/restore and prediction maps are not merged. No-name records may be dynamically initialized; no assumption of complete layout or modern SDK type enumeration. All 468 distinct handler addresses resolve to already-exported C blocks.

## Selected original datamap names

CBaseCombatWeapon: m_reloadState +0x4a8, m_bInReload +0x4ac, m_bReloadsSingly +0x508, m_fFireDuration +0x50c.
CTriggerDynamicDifficulty: m_estimatedTimeToGetHere +0x470, m_estimatedDifficulty +0x474, m_finishesPlaythrough +0x478 (record byte size 1; raw type code 5; do not assume int).
CNPC_Jessica: m_throwName +0x144c. InputThrowItemAtPlayer 0x223622d0; InputSetPrimaryAmmoCountToThrow 0x22362320; InputSetSecondaryAmmoCountToThrow 0x22362350; InputHolsterWeapon 0x22362300. Primary/secondary count handlers write +0x1450/+0x1454 if input variant type is 5, otherwise zero. Exact member names for those two offsets not established by this datamap pass.

Original factory create entries (return interface subobject rather than necessarily complete object):
weapon_magnum 0x22316aa0; weapon_scattergun 0x2231bcf0; weapon_assault_rifle 0x22314920; npc_jessica 0x22362f10; trigger_dynamic_difficulty 0x221d54a0.

The private archive sin_entity_datamap_recovery_20261207.zip contains the complete CSV evidence, reproducible Python extractor and summary. SHA-256 e60e330d1fb3bec3be6edeed0b79ba099518a62f8855d9312ad1494c63ed1305; ZIP integrity passed and independent invocation of extractor reproduced counts. The raw decompilation inventory remains 63,530 successful exports. This pass recovers names and metadata, not new C exports. No live engine execution or gameplay validation. No proprietary inputs or raw pseudocode committed; main unchanged.

Next: recover the dynamically populated datamap rows, use input handlers to anchor original NPC and campaign method names, map engine-side factory vtables, and reconcile the save/restore and prediction declarations.
