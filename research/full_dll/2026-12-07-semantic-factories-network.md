# Semantic recovery checkpoint: factories and network properties, 2026-12-07

Input SHA-256 verified against the indexed checkpoint. Semantic analysis of the private indexed export found 14 registered client material-proxy factory targets outside the original candidate set. SeedSinVirtualFunctions.java was run on those targets plus one registration-site candidate; all 14 were created/exported successfully, and the registration site 0x2426c0f3 was inside existing FUN_2426c0f0. Client project saved. Accumulated unique normal pseudocode exports: 63,530 (server 37,607, client 25,923), with three prior failures retained separately. This is not a new whole-project re-export.

New factory targets: 240895f0 240de8d0 240fd660 2410f200 24167100 24167270 2416f260 2419c4c0 2419db30 241cd830 241e6530 241e8de0 24215e80 2422eca0.

| Evidence | Server | Client |
|---|---:|---:|
| Static registrations with exported factory | 10/10 | 55/55 |
| Factory-to-RTTI class binding | 9 | 52 |
| Exact RTTI-matching class-name accessor | 120 | 146 |
| Name accessor and descriptor with same name at +8 | 109 | 36 |
| Distinct DT_ strings in PE data | 182 | 209 |
| Distinct table names with recognized initializer | 174 | 202 |
| Direct numeric property-offset records | 754 | 957 |

180 distinct DT_ names occur in both binaries. Factory class bindings use a PE-backed singleton vptr, relocated absolute vptr store, or direct first-word vptr store in factory pseudocode with matching relocation and RTTI. Remaining four singleton bindings unresolved: HLTVDirector001, VClientEntityList003, ClientLeafSystem001, VClientPrediction001.

Server table initialization helper 0x2225e850 stores property pointer, count, name, null field and flags. Server property records are 0x4c bytes (copy helper 0x2225e6d0); client initializer 0x24126a30 and property records 0x3c bytes (reviewed helpers copy 15 words). Extract only recognized direct helper calls with numeric third argument, whose destination is aligned within exactly one table's declared property array. Validate server indirect DT names through PE pointer contents. These are explicit property offset arguments, not complete class layouts; custom proxies, inherited tables and indirect/array properties need separate review. Helper type labels are behavioral classifications, not recovered source names.

## Original combat weapon network fields

| Table | Member | Server offset | Client offset |
|---|---|---:|---:|
| DT_LocalWeaponData | m_iClip1 | 0x4ec | 0x7e0 |
| DT_LocalWeaponData | m_iClip2 | 0x4f0 | 0x7e4 |
| DT_LocalWeaponData | m_iPrimaryAmmoType | 0x4e4 | 0x7d8 |
| DT_LocalWeaponData | m_iSecondaryAmmoType | 0x4e8 | 0x7dc |
| DT_LocalActiveWeaponData | m_flNextPrimaryAttack | 0x49c | 0x790 |
| DT_LocalActiveWeaponData | m_flNextSecondaryAttack | 0x4a0 | 0x794 |
| DT_BaseCombatWeapon | m_hOwner | 0x494 | 0x788 |
| DT_BasePlayer | m_iHealth | 0x9c | 0xfc0 |

These are original PE32 offsets, not ARM64 structure declarations. Network offsets can refer to embedded subobjects or be interpreted by a custom proxy. Do not copy entire retail memory layouts to a new engine.

Private semantic archive includes the reproducible Python extractor, CSVs for factory bindings, class name/descriptor accessors, network string relocations, table initializers and property offsets, and the new factory pseudocode delta/ledger. Updated Ghidra database delivered separately. Original DLLs and raw pseudocode not committed. Main untouched. No engine execution or SDK method signature equivalence established.
