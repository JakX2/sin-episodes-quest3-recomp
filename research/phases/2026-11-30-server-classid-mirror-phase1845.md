# Phase1845: synchronize engine-assigned server class IDs with original statics

## Evidence: first Phase1844 original owner startup crashed

Owner-supplied Phase1844 Windows run (2026-11-30 05:22 local, PID 1864) **crashed visibly about four seconds after starting**, launcher exit **0xC000041D**. Same-PID native trace confirmed original client/server Init TRUE, actual engine return of 191 client-owned and 164 server-owned linked-list nodes, both original network root catalogs, and `ORIGINAL_SERVER_OWN_CLASS_IDS_SEQUENTIAL_ON_GETTER: class_ids=0..163`. This was a real crash, unlike earlier owner-confirmed normal Phase1843 client-only gameplay.

**Hypothesis:** Source's `IMPLEMENT_SERVERCLASS` macros construct statically allocated `ServerClass g_X_ClassReg`, and `X::GetServerClass()` returns this original address; the engine's `AssignClassIds` writes ID 0..163 to the list returned by `GetAllServerClasses()`. Phase1844 returned cloned nodes, so engine IDs reached the clones but not the original statics. Gameplay using original class pointers may then observe incorrect IDs. The 0xC000041D fault module/stack are not known, so causation is still unproven.

Source reference for the behavior: public Source SDK `server_class.h` from ValveSDKCode, where `ServerClass::m_ClassID` is managed by the engine and `GetServerClass()` returns `&g_DLLClassName_ClassReg`.

**ABI correction:** the fifth 32-bit ServerClass field at offset +16 is `m_InstanceBaselineIndex`, not a boolean initialized flag (Phase1841's model name was imprecise). This phase mirrors ONLY `m_ClassID` at +12. The instance-baseline indices, actual SendTables, props, original list link, source names and all callbacks are preserved unmodified.

## Opt-in Phase1845 ID compatibility path

- Enabling `SIN_PC_MIRROR_SERVER_CLASSIDS=1` requires independently opted-in Phase1844 server publication, SHA-pinned original ServerGameDLL003, slot10 and all Phase1839–1842 source metadata prerequisites. **Default is off.**
- After the real Source engine assigns all 164 ordered IDs to the owned server list, a subsequent native GetAllServerClasses invocation first checks the owned class IDs are exactly `0..163`. Earlier nonsequential/partial IDs are not touched.
- `PrepareIdMirror` uses guarded reads to walk all 164 live original statics, matching original names, linked list, exact source snapshot ID baseline and borrowed SendTable pointers. It builds 164 target +12 class-ID addresses and expected values, without writing.
- Production preflights **all** changed class-ID fields for committed writable pages. Only after all checks pass, atomic compare/exchange updates the original class-ID words. A changed/unexpected original value rejects; no network tables, callbacks, creator pointers or other original memory fields are intentionally changed. A second full read-only 164-node validation confirms the IDs now match the engine-owned list.
- Positive native trace: `server-published-source-ids-mirrored detail=164`; owner script prints `ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRRORED`. Rejections log only an enum status, no source address or bytes.
- This is a deliberate write to original **in-memory** ServerClass class-ID fields inside the user's disposable game process, unlike read-only Phase1844. It does not patch game files or copy proprietary DLLs to repository, but it does not solve potential server class pointer identity conflicts, timing before the later getter, or baseline-index synchronization. A game crash could still occur.

## Test modes

The experimental next owner package will default to both client and server publication **with ID mirroring enabled**, but only after native Windows and Linux CI pass. A/B options must remain available:

- Default: Phase1843 client + Phase1844 server + Phase1845 server-ID mirror.
- `-ClientOnly`: proven Phase1843 client only; server getter unchanged, no original server writes.
- `-ServerOnly`: server handoff plus Phase1845 mirror; client publication off.
- `-ServerUnmirrored`: deliberately reproduce Phase1844 crash behavior if explicitly requested for diagnostics, *not* recommended as default.
- `-NoPublication`: original client/server class-list heads.
- Owner log file `Phase1845-Owner-Trace-*.txt`, with server marker and class ID mirror marker; owner should report whether game reaches menu/map and survives normal play.

## Original-free gates

Linux portable synthetic fake original read/write callbacks validate 164-node preflight, borrowed 858 declared SendProps, 0..163 engine-assignment prerequisite, atomic ID copyback to statics, no mutation to instance-baseline indices or source pointers, and fail-closed corrupted SendTable/class IDs/write permission. Native MSVC Win32 test calls actual compiled shadow vtable getter, simulates the engine writing IDs to OWN nodes, calls getter again to mirror, and verifies all 164 original source statics and source callback witnesses. PowerShell fake owner staging and AST, source integration audit, Windows PE32 DLL builds.

## Next outcome

A **successful Phase1845 real gameplay run** would support the stale-static-ID hypothesis. A further crash after `ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRRORED` means the next debugging target is pointer identity, instance-baseline index or an unrelated exception; fault module/stack and a crash dump become essential. Phase1843 client-only gameplay is the verified fallback.


## Final owner validation (30 November 2026)

**Owner-confirmed successful gameplay, with voluntary exit and no visible crash.** Windows transcript PID 11980 (05:34:41–05:37:44 local) captured all of the following in the same original game process:

- Native client GetAllClasses returned **191 own** linked-list nodes, authentic original 191 RecvTables/creators borrowed.
- Native server GetAllServerClasses returned **164 own** linked-list nodes, authentic original 164 SendTables borrowed.
- Engine assigned all 164 owned server class IDs `0..163`.
- **`ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRRORED: pid=11980 ids=164`** confirmed that the separate Phase1845 class-ID compatibility bridge succeeded.
- Both original client and server Init returned TRUE; native client slot29 and server slot9 witnesses executed.
- Private network root metadata (939 declared RecvProps and 858 declared SendProps) still **not** engine-published, because the actual arrays and callbacks have not been independently implemented.

**A/B comparison:** unmirrored Phase1844 engine publication crashed visibly in ~4 seconds (PID 1864, exit 0xC000041D). With Phase1845 mirror present, the owner reported normal gameplay and voluntary exit. This supports an original static class-ID lifecycle mismatch as the likely integration problem; a faulting instruction/address was not captured, so the exact prior cause remains unproven.

**Unresolved process-exit diagnostic:** Even with voluntarily normal gameplay shutdown, Windows launcher reported signed `-1073741819` / `0xC0000005` (PID 11980), as it had on earlier gameplay-successful client-only Phase1843. Do not equate this exit status with a witnessed gameplay crash; do not claim clean OS termination or a known fault location.

**Verified checkpoint:** Git head `131957bfdd3e1d22d21a45dc5e02141702b77c32`, PR #1862, 6/6 synthetic-source/Windows x86/Android reference CI workflows green at owner validation. The owner-good hybrid branch should remain a fallback while network-table and other original gameplay dependencies are incrementally reconstructed in later opt-in phases.
