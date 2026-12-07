# Original game and SDK intake, 2026-12-07

The supplied Drive tree now contains Game/SE1, Game/bin, SinEpisodes.exe, platform files, and SDK/SinEpisodesSDK with Hammer, map compilers, FGD definitions and content tools. The inspected SDK root, bin and content roots did not contain a C++ source tree or PDBs. This is a preliminary inventory, not an exhaustive recursive search.

Rehashed the uploaded Game/SE1/bin/bin.zip entries:
- client.dll: 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d
- server.dll: 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650
Both match all prior binary analysis checkpoints.

New reference inputs:
- engine.dll: f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81
- SinEpisodes.exe: e524115c13b4113511bbb3111e78aadfae0088b07c3485787695048cf4b56f07
- SinEpisodes.fgd: 4e803f2e23e09ee2dd275064ee71be133536549d34321ff2c7237320ac8d60f9
- base.fgd: a3b69cd6129d10a64c2277cfab4721b8913ce5081ae9915889f12a930b23f16d

Original engine ASCII strings include ServerGameDLL003, ServerGameClients003, ServerGameEnts001, VClient011, VClientEntityList003, VClientPrediction001, VEngineServer021, VEngineClient011, VEngineClient012, VMaterialSystem076, VFileSystem012 and VPhysicsCollision007. String evidence is not yet a factory or callsite proof. PE import table directly names DINPUT8, WINMM, WSOCK32, WININET, KERNEL32, USER32, GDI32, ADVAPI32, vstdlib, tier0, Steam, WS2_32. Executable imports KERNEL32 and USER32. Embedded PDB path references exist in both engine and executable, not the actual symbols.

FGD declaration scan (comment-stripped header pattern): SinEpisodes.fgd 188 class declarations, 172 non-base; 156 non-base names occur as NUL-terminated strings in server.dll. base.fgd 264 declarations, 215 non-base; 207 non-base names occur in server.dll. These are string matches, not authenticated entity factories. SinEpisodes.fgd includes base.fgd.

The dynamic difficulty trigger defines EndOfGame (default 0), EstimatedTime (seconds, default 0), EstimatedDifficulty (0..4, default 2), and spawnflag 1024 to preserve the trigger after activation. Jessica declares ThrowItemAtPlayer, SetPrimaryAmmoCountToThrow, SetSecondaryAmmoCountToThrow, HolsterWeapon inputs. Use these original names to locate input dispatch and datamap entries.

Game scripts confirm primary/default clips 20/20 for MAG, 45/45 for AR, 6/6 for BUCK; secondary ammo names DUAG, ARNADE, FLAK respectively, all secondary clip sizes -1 and default secondary clips 0. ZoomFOV 50,40,60; kickRampSecs 3,1.5,2. Original scripts should remain runtime inputs rather than hardcoded defaults. GameInfo identifies singleplayer_only, SteamAppId 1300, ToolsAppId 1318, and Game search paths |gameinfo_path|. and SE1.

Next: resolve concrete original engine interface dispatch and map FGD entity/input names to original server factories and datamaps. No new decompiler exports or runtime execution in this intake pass. No proprietary inputs or raw pseudocode uploaded to public Git. Main unchanged.
