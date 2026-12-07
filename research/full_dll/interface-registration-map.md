# Original interface registration cross-reference map

Both PE32 modules implement the same linked-list lookup. The server constructor at 0x221fb5d0 and client constructor at 0x24164160 use x86 thiscall: stores factory at +0, name at +4, previous head at +8, publishes this as head, ret 8. List heads server 0x22573c5c, client 0x24369378. The CreateInterface exports at 0x221fb5f0 and 0x24164180 take name and optional status pointer, compare names exactly, set status to 0 on success before calling the factory, or 1 and return null on failure.

All 10 server and 55 client direct calls to these constructor addresses matched the static initializer pattern push name; push factory; mov ecx,node; call constructor. Names were read at the corresponding PE-backed string addresses. These are static registration sites, not evidence that all are reachable in every runtime configuration. Dynamic or indirect registration is not excluded.

| Module | Interface | Factory VA |
|---|---|---|
| server | `IEffects001` | `0x22129680` |
| server | `ServerGameDLL003` | `0x221e7630` |
| server | `ServerGameEnts001` | `0x221e82c0` |
| server | `ServerGameClients003` | `0x221e8320` |
| server | `PluginHelpersCheck001` | `0x221fc4f0` |
| server | `PlayerInfoManager001` | `0x22257780` |
| server | `PlayerInfoManager002` | `0x222577a0` |
| server | `BotManager001` | `0x222577b0` |
| server | `HLTVDirector001` | `0x2225f8c0` |
| server | `GameMovement001` | `0x222cffe0` |
| client | `Alpha_IMaterialProxy003` | `0x240895f0` |
| client | `AnimatedEntityTexture_IMaterialProxy003` | `0x24089d30` |
| client | `AnimatedOffsetTexture_IMaterialProxy003` | `0x24089e20` |
| client | `AnimatedTexture_IMaterialProxy003` | `0x24089ee0` |
| client | `BreakableSurface_IMaterialProxy003` | `0x240de8d0` |
| client | `ConveyorScroll_IMaterialProxy003` | `0x240e0d00` |
| client | `MaterialModify_IMaterialProxy003` | `0x240e6930` |
| client | `Camo_IMaterialProxy003` | `0x240fd660` |
| client | `GameClientExports001` | `0x240fd810` |
| client | `VClient011` | `0x240fd840` |
| client | `VClientEntityList003` | `0x241056b0` |
| client | `ClientLeafSystem001` | `0x24108b20` |
| client | `Shadow_IMaterialProxy003` | `0x241103c0` |
| client | `ShadowModel_IMaterialProxy003` | `0x2410f200` |
| client | `Dummy_IMaterialProxy003` | `0x24127500` |
| client | `IEffects001` | `0x24127780` |
| client | `lampbeam_IMaterialProxy003` | `0x24167100` |
| client | `lamphalo_IMaterialProxy003` | `0x24167270` |
| client | `Add_IMaterialProxy003` | `0x2416e6d0` |
| client | `Subtract_IMaterialProxy003` | `0x2416e820` |
| client | `Multiply_IMaterialProxy003` | `0x2416e970` |
| client | `Divide_IMaterialProxy003` | `0x2416eb20` |
| client | `Clamp_IMaterialProxy003` | `0x2416ed40` |
| client | `Sine_IMaterialProxy003` | `0x2416ed90` |
| client | `Equals_IMaterialProxy003` | `0x2416ee70` |
| client | `Frac_IMaterialProxy003` | `0x2416f020` |
| client | `LinearRamp_IMaterialProxy003` | `0x2416f070` |
| client | `UniformNoise_IMaterialProxy003` | `0x2416f0c0` |
| client | `GaussianNoise_IMaterialProxy003` | `0x2416f110` |
| client | `Exponential_IMaterialProxy003` | `0x2416f160` |
| client | `Abs_IMaterialProxy003` | `0x2416f1b0` |
| client | `Empty_IMaterialProxy003` | `0x2416f260` |
| client | `LessOrEqual_IMaterialProxy003` | `0x2416f370` |
| client | `TextureTransform_IMaterialProxy003` | `0x2416f6b0` |
| client | `MatrixRotate_IMaterialProxy003` | `0x2416f7a0` |
| client | `ParticleSphereProxy_IMaterialProxy003` | `0x2417a8e0` |
| client | `Health_IMaterialProxy003` | `0x2419bea0` |
| client | `PlayerProximity_IMaterialProxy003` | `0x2419c320` |
| client | `PlayerView_IMaterialProxy003` | `0x2419c420` |
| client | `PlayerSpeed_IMaterialProxy003` | `0x2419c4c0` |
| client | `PlayerPosition_IMaterialProxy003` | `0x2419c570` |
| client | `EntitySpeed_IMaterialProxy003` | `0x2419c620` |
| client | `EntityRandom_IMaterialProxy003` | `0x2419c6b0` |
| client | `PlayerLogo_IMaterialProxy003` | `0x2419d5b0` |
| client | `Pupil_IMaterialProxy003` | `0x2419db30` |
| client | `TextureScroll_IMaterialProxy003` | `0x241cbb90` |
| client | `CurrentTime_IMaterialProxy003` | `0x241cd650` |
| client | `ToggleTexture_IMaterialProxy003` | `0x241cd830` |
| client | `WaterLOD_IMaterialProxy003` | `0x241e6530` |
| client | `WorldDims_IMaterialProxy003` | `0x241e8de0` |
| client | `VCENTERPRINT002` | `0x241ec540` |
| client | `GameMovement001` | `0x2420fa40` |
| client | `HeliBlade_IMaterialProxy003` | `0x24215e80` |
| client | `VClientPrediction001` | `0x2422ea30` |
| client | `Shield_IMaterialProxy003` | `0x2422eca0` |
