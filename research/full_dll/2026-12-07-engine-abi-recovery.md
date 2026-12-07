# Original engine ABI recovery, 2026-12-07

Original engine, server and client SHA-256 values matched the intake checkpoint.
Ran existing PE inventory extractor on engine.dll and independently decoded
both gameplay DLLs with GNU objdump. New engine inventory: 567 candidate
RTTI vtables, 535 RTTI type names, 24331 candidate virtual slots, 4006
distinct slot targets, 23775 candidate entry addresses. These are heuristic
entry and table counts, not Ghidra C exports.

## Factory binding evidence

All 37 previously identified engine registrations resolved:
30 relocated static vptrs, 3 constructor vptr assignments, 2 absolute vptr
initialization stores and 2 import forwarders. 35 local registration records
represent 34 distinct returned objects, 33 distinct candidate vtables,
736 registration-level slot records and 591 distinct target addresses.
Both VEngineClient011 and VEngineClient012 return 0x202fafd4 (CEngineClient,
vtable 0x202a08f4, 100 consecutive relocated executable pointers).
VEngineServer021 returns 0x203049cc (CVEngineServer, vtable 0x202c5184,
95 candidate slots). These runs of relocated executable pointers can
overestimate the exact vtable boundary.

Five zero-initialized objects resolved using reviewed original constructor
and store instructions, validated against original PE bytes and relocations:
- GAMEEVENTSMANAGER002: object 0x2043a888, init 0x20273b41,
  constructor 0x20090470, CGameEventManager vtable 0x202b0a60.
- VEngineShadowMgr002: object 0x2076a738, init 0x20277ad0,
  constructor 0x20124af0, CShadowMgr vtable 0x202bdd9c.
- SpatialPartition001: object 0x2076a890, init 0x20278391,
  constructor 0x2013aa20, CSpatialPartitionHash vtable 0x202be914.
- StaticPropMgrClient004 / StaticPropMgrServer002: absolute vptr stores
  0x202824a0 / 0x202824aa set 0x2076a98c / 0x2076a990 to
  0x202bebfc / 0x202bebe4; CStaticPropMgr subobject offsets +4 / +8,
  same complete-object address 0x2076a988.
Steam003 and Steam004 forward name strings through IAT 0x20286310,
identified by PE imports as Steam.dll:_f. No local class claimed.

## Gameplay dependencies and callsites

33 of the 39 previously inventoried direct init requests match the engine
registry (server 15/17, client 18/22). Six unmatched records represent four
distinct identifiers: VFileSystem012, VSoundEmitter001, VMaterialSystem076,
VMaterialSystemStub001. Further module and factory-chain investigation needed.

| Metric | Server | Client | Combined distinct |
|---|---:|---:|---:|
| Local virtual-call patterns | 1690 | 1407 | 3097 |
| Distinct interface/slot pairs | 124 | 175 | 285 |
| Distinct engine target addresses | 124 | 175 | 268 |
| Interfaces observed | 14 | 18 | 26 |
| Patterns outside candidate tables | 0 | 0 | 0 |

Limited straight-line scanner requires direct ECX load from a known
interface global, vptr load and indirect call within 16 following
instructions. It excludes intervening branches, calls and untracked
writes; allows pushes and restricted register assignments. This is
not CFG proof of reaching definitions, runtime object identity or
complete signature recovery. Push counts are not argument counts.

Examples: VEngineServer021 747 observed callsites/65 distinct slots;
VEngineClient012 336/67; VEngineRandom001 412 server and 672 client
callsites, two slots in each. Prioritize observed engine dependencies
over indiscriminate porting of every engine routine.

Private archive sin_engine_abi_recovery_20261207.zip (321090 bytes)
SHA-256 6a0ac56f8138f29ad21beafd29a72b02ea5d2a1245550a81f54b84030f9141de.
Includes reproducible Python scripts, factory/slot and callsite inventories,
and input request evidence. Scripts ran successfully and ZIP integrity
passed. No new gameplay C exports: cumulative count 63565. No original
binaries or raw pseudocode published; no runtime validation; main unchanged.

Next: resolve the four remaining interface identifiers in dependent modules,
map heavily used slots against original engine behavior, then implement
an explicit ABI compatibility layer with targeted tests.
