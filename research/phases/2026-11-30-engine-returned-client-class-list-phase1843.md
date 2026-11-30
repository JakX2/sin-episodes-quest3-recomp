# Phase1843: actual Source engine handoff of 191 independent client class descriptors

## Owner-proven Phase1842 baseline

On 2026-11-30 the owner reported that PID **1856** ran normal SiN Episodes gameplay smoothly and exited voluntarily through the game menu. In the SAME PID, the original client/server Init TRUE, the four independently compiled slot methods, 191/164 owned class descriptors, and all 191 RecvTable/164 SendTable private header roots (939/858 declared properties) were observed. Launcher exit -1073741819 (=0xC0000005) is a separate unexplained Windows status, not an observed gameplay crash.

## Actual Phase1843 advance

Previous Phase1841-1842 private descriptors cannot be returned to the game: their creators and RecvTable/SendTable pointers are deliberately null. Phase1843 adds a second **engine-returnable** client class list. With explicit `SIN_PC_PUBLISH_CLIENT_CLASSES=1` opt-in:

1. Verify retail original SHA and exact VClient011 source getter slot5. Require Phase1839 class snapshot and Phase1841/1842 private image construction in the real PID.
2. Walk ALL 191 live original client source nodes with read-only VirtualQuery-guarded reads. Verify source manifest ordered names, each class's authentic RecvTable root name and property count against the source-authenticated Phase1791 catalog, while preserving both original creator fields exactly, including legitimate NULL callbacks. Reject and fall back to the original source head on any mismatch.
3. Build 191 independently allocated 24-byte PE32 `ClientClass` records in proxy-owned static storage. Copy all 191 class names and relocate all 190 `next` links into OWN storage. **Borrow** the original source `m_pCreateFn`, `m_pCreateEventFn` and `RecvTable*` words; do not reconstruct underlying networking callbacks/RecvProps.
4. Return the OWN first `ClientClass*` from real engine-called VClient011 `GetAllClasses()`. Engine may now write its class ID values into the independently owned class node list. Original source nodes are not modified; subsequent getter calls return the stable OWN head.
5. The original server `ServerGameDLL003` getter and all server class ID initialization remain unchanged. Actual RecvTables/SendTables and 939/858 property arrays are NOT published from our previous private root records. The engine is using original networking implementation through the borrowed pointers.

The change is an actual integration substitution: the real engine receives new client class descriptor pointers, not merely a private snapshot. It remains original-game-backed at network tables, factory callbacks, entity creators and gameplay methods. Independent Android/Quest 3 modules not yet proven.

## Real Windows owner test

Only after a CI-green Win32 PE32 owner test package is downloaded, unpack the new ZIP over the SOURCE checkout, upgrade the staged proxies using `Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade` on the existing disposable copy, preserving the original `sin_original_*.dll` sibling files. When the game is fully closed:

```powershell
.\Invoke-OwnerSiNStartupTrace.ps1 `
  -GameBin "D:\SiN-DisposableTest\SE1\bin" `
  -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" `
  -GameArguments '-game "D:\SiN-DisposableTest\SE1"' `
  -InitWitness `
  -RecompileClientSlot29 `
  -RecompileClientGetAllClasses `
  -RecompileServerGetAllClasses `
  -RecompileServerTickInterval `
  -CaptureClassRegistry `
  -BuildOwnedClassDescriptors `
  -BuildOwnedNetworkTableRoots `
  -PublishClientClassList `
  -ObserveEngineModules `
  -DisposableTestCopyConfirmed
```

Look for `ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: ... owned_nodes=191 borrowed_original_recvtables=191`. If this appears, actual native engine getter returned the new client class list. Stronger gameplay verification requires **owner seeing game startup, map load, movement, weapon firing, damage, HUD, perhaps save/load or map transition, and voluntary exit**. One original gameplay test can exercise all of these; no need to run more trivial metadata-only trials.

For an A/B comparison, omit ONLY `-PublishClientClassList` with the same staged Phase1843 proxy kit and commands. This preserves the already verified Phase1842 behavior. Record any differences in startup timing or gameplay without uploading any proprietary code or memory. A failed publication gate keeps the original head rather than handing incomplete nodes to the engine. A game fault after successful publication is valuable evidence about the Source engine's lifecycle and original static class-ID users; it does not mean the owned private Phase1842 roots failed.

## Native original-free coverage

New portable C++ test simulates all 191 class nodes and exact table root catalogs, validates engine-side class ID mutation in own storage, and rejects fake property-count/name/creator corruption. Native x86 test exercises the ACTUAL compiled original SHA-gated vtable getter's synthetic-host branch, observes engine-like receipt of the 191-node owned list, verifies old source class nodes were not modified, and tests fallback on malformed fake RecvTable root. Both MSVC /W4 /WX and Linux GCC strict source checks run in CI.

## Known boundaries

- Client network class IDs may also be read by original static class nodes outside the engine-owned list. The real user test determines whether this integration path is stable.
- The process exit code is diagnostic and may not correspond to a visible crash. The next launcher also reports exact hexadecimal exit status and read-only module-enumeration poll counts.
- This phase is **not** replacement of the actual 939/858 property descriptors, server classes, networking replication callbacks or complete gameplay.

## Next substantive dependency

Once the active client class-list handoff survives real gameplay, extend the same discipline to server class publication and synchronized class-ID assignment, then replace borrowed RecvProp/SendProp descriptor arrays with full independently owned property data. This is a staged transition from original-backed runtime services to independent Windows modules.
