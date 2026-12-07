# Runtime dependency ABI recovery, 2026-12-07

Fetched the original FileSystem_Steam.dll, MaterialSystem.dll and
SoundEmitterSystem.dll from the supplied Game/bin directory. SHA-256:
- FileSystem_Steam.dll: 1a1675fa4b459df19f95a85ea9059eecea01f7862d2b153051385171da79d14b
- MaterialSystem.dll: 0ea7728377d086182e1b65f1fd487e9fd8be774f3d609580ddb87a12f0274810
- SoundEmitterSystem.dll: 8c92cdc58f366cde07a1e14b8d95bfc36abdb552242508993189479faa79dba5
Both original gameplay DLL digests reverified.

| Interface | Provider | Registration | Factory | Object | Vtable | Candidate slots |
|---|---|---|---|---|---|---:|
| VFileSystem012 | FileSystem_Steam.dll | 10019900 | 1000d6e0 | 1001f4f0 | 1001b630 | 89 |
| VMaterialSystem076 | MaterialSystem.dll | 10056590 | 10007d40 | 10064768 | 10059d70 | 158 |
| VMaterialSystemStub001 | MaterialSystem.dll | 10056e10 | 10026920 | 10062674 | 1005b418 | 155 |
| VSoundEmitter001 | SoundEmitterSystem.dll | 2c0183d0 | 2c004bf0 | 2c01da58 | 2c019c88 | 36 |

All addresses are original preferred-image virtual addresses, module-qualified.
Validated registration instructions, name pointers, factory return values,
linked-list constructor and relocations. Exported CreateInterface entries
1000e160 / 100236b0 / 2c001230 load the exact registry heads written by the
respective constructors. Filesystem initializer store at 100198b6, material
constructor store at 10013b2d, sound emitter constructor store at 2c0096d4,
and material stub relocated static vptr corroborate tables. 438 consecutive
relocated executable slot records, 438 distinct module-qualified targets.
No validated RTTI locators for these four tables; exact boundaries and
concrete C++ names not established.

All 39 previously inventoried direct init requests now have matching registered
providers (33 engine, six dependent-library request records). This does not
prove factory-chain routing or exhaustive init dependency discovery.

| Interface | Observed callsites | Distinct referenced slots |
|---|---:|---:|
| VFileSystem012 | 252 | 22 |
| VMaterialSystem076 | 353 | 47 |
| VMaterialSystemStub001 | 1 | 1 |
| VSoundEmitter001 | 39 | 18 |

645 additional straight-line virtual call patterns, 257 server and 388
client; zero outside candidate tables. Combined with previous engine scan:
3742 patterns. Uses the same conservative local scanner and limitations
as f74fc38; no CFG or runtime proof, no inferred signatures. Client sound
emitter request has no recovered destination global, so this scan excludes
its potential callsites.

Private archive sin_dependency_abi_recovery_20261207.zip (29366 bytes),
SHA-256 671379d9d4986744ae185847c158d42d74ec33f58b005ed45d479ec53492f1a0.
Reproducible extractor executed twice successfully, final run also checks
PE exports; ZIP integrity passed. No original binaries included or
published. Cumulative pseudocode exports unchanged at 63565.
No engine execution, replacement module, or Android test. Main unchanged.

Next: trace factory routing and indirect interface-global uses; prioritize
signature reconstruction and tested portable adapters for the observed slots.
