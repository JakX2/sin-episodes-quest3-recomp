# Phase1844: server class-list substitution in the live Source engine

## Baseline

Phase1843 owner PID 2188 returned an independently allocated 191-node client registry in a real running game. Owner reported normal gameplay and voluntary exit on 2026-11-30. Its original SendTables, RecvTables, factory callbacks, underlying property arrays, original server list, and game logic were still borrowed.

The same trace showed `ORIGINAL_SERVER_REGISTRY_IDS_SEQUENTIAL=False`. Phase1840 had established that the FIRST GetAllServerClasses call may precede the engine's AssignClassIds, so false there is **not proof** of an unexpected class-order mismatch. The only post-assignment proof is a later observation of all 164 IDs, which is not yet available for the proposed Phase1844 real game test.

## Phase1844 mechanism

- The source-authenticated server-only `ServerGameDLL003` slot10 getter has an independent `SIN_PC_PUBLISH_SERVER_CLASSES` opt-in. Unlike Phase1843's client-only switch, it returns an OWNED 164-node linked list with owned 48-byte class-name buffers.
- Every 20-byte `ServerClass` node copies the original `SendTable*`, `classId`, and `initialized` word, then relocates its `next` and name pointers to stable proxy-owned storage.
- The builder re-reads all 164 live original class nodes and corresponding 20-byte SendTable headers via guarded read callbacks. Each class and SendTable name/order and declared prop count must match the source-confirmed catalogs. No private Phase1842 stub SendTable is returned.
- On any invalid name, node, count, source hash, unreadable memory, or invalid address, the native getter returns the authentic **original** head. No original nodes are overwritten.
- The original engine may assign class IDs to the OWNED server list; this does not synchronize original static `ServerClass` objects. For that reason a visible startup/map or networking failure is a meaningful risk to test. No completeness or live-game success is claimed until owner tests this version.
- Existing Phase1843 client publication is unchanged and separately switchable. When BOTH flags are supplied, both class-list getters return independently allocated class nodes. Original game networking, class creators, 858 SendProps and 939 RecvProps remain borrowed.
- Synthetic x86 tests cover real native vtable getter, 164-class source capture, root validation, source ID isolation, an engine-like 0..163 class assignment, repeated getter stability, and invalid-source failback. Linux portable tests simulate 164 class nodes and 858 declared SendProps.

## Owner test (only after CI green)

Retain the existing disposable original game installation and upgrade to the new Win32 built artifact. From the extracted source/owner-kit root, use `Prepare-SiNWin32ProxyTest.ps1 -Action Upgrade` when the game is closed and the original `sin_original_client.dll` / `sin_original_server.dll` siblings are present. Then use:

```powershell
.\Invoke-OwnerSiNStartupTrace.ps1 `
  -GameBin "D:\SiN-DisposableTest\SE1\bin" `
  -GameExecutable "D:\SiN-DisposableTest\SinEpisodes.exe" `
  -GameArguments '-game "D:\SiN-DisposableTest\SE1"' `
  -InitWitness -RecompileClientSlot29 `
  -RecompileClientGetAllClasses -RecompileServerGetAllClasses `
  -RecompileServerTickInterval -CaptureClassRegistry `
  -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots `
  -PublishClientClassList -PublishServerClassList `
  -ObserveEngineModules -DisposableTestCopyConfirmed
```

Look for **both** `ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED` (191 nodes) and `ORIGINAL_SERVER_OWN_CLASS_LIST_ENGINE_RETURNED` (164 nodes). Map load, enemy AI, physics, attack/hit, HUD and save/load still require hands-on owner confirmation. An observation of server `ORIGINAL_SERVER_OWN_CLASS_IDS_SEQUENTIAL_ON_GETTER` means engine-assigned 0..163 was seen on a **subsequent** server getter call, but absence means no later getter was verified, not necessarily incorrect IDs.

For A/B against the previously successful Phase1843 on the identical rebuilt kit, remove ONLY `-PublishServerClassList`, leaving `-PublishClientClassList` present. For isolated server testing, remove client flag and keep server flag. `-PublishServerClassList` is never enabled by default.

## Limitations

This is a live engine-facing **class metadata handoff**, not independent server game code, SendProp replication, networking, data-model runtime, Android compatibility or standalone SiN. Original GameDLL Init, gameplay, entity creators and tables remain called. A launch-process exit code of 0xC0000005 was repeatedly seen even after confirmed voluntary menu exit; no fault module/timing/cause is proven.
