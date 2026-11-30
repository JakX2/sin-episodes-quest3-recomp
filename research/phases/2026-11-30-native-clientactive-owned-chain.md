# Windows-native ClientActive continuation: owned-chain boundary

This document covers independently authored source on draft PR #1877,
based on Phase1857 restore-completion PR #1876. No original SiN DLL,
disassembly, private binary bytes, retail player objects, or game assets are
included in this branch.

## Why this sequence

The public Source SDK 2004 interface defines
'IServerGameClients::ClientActive(edict_t*, bool bLoadGame)', and public
'gameinterface.cpp' follows the broad order:

1. game/player ClientActive work;
2. EndRestoreEntities (reverse saved-entity callbacks, game-system OnRestore,
   clear restore flag, cleanup, game server activation);
3. SimThink_SortThinkList;
4. resolve player from the client edict (nullable);
5. looping-sound controller notification;
6. scene manager notification.

An authenticated owner-private SiN 2006 PE32 read-only inspection was
consistent with that control-flow order. This note intentionally does not
publish its binary addresses, bytes, original disassembly, or internals.

Public reference (not an invitation to vendor restricted game code):
- https://github.com/Source-SDK-Archives/source-sdk-2004/blob/master/src_mod/public/eiface.h
- https://github.com/Source-SDK-Archives/source-sdk-2004/blob/master/src_mod/dlls/gameinterface.cpp

## Independently owned vs still foreign

| Stage | Current independent ownership | Remaining contract |
|---|---|---|
| Saved level begin | native_server_level.cpp plus owned state | Engine savegame/entity deserialization and real memory ownership |
| Restore completion | native_server_restore_completion.cpp | Real engine enter/leave scopes, entity virtual callbacks, system OnRestore, lifetime management |
| ServerActivate | existing independent native_server_level.cpp | Original network/engine entity callbacks and consistency |
| Base client activation | Required host callback in native_server_client_active.cpp | Original player connection/spawn/load-game behavior |
| Simulation-think sorting | native_server_simthink_sort.cpp can sort a *pinned owner-owned* uint16 index vector, rebuild bounded inverse slots | Host resolves timestamps. Original CRT comparator reads live entity state *per comparison*; tie order, re-entrancy, lifetime and time-changing behavior are **not equivalent** |
| Player resolution | native_server_client_player_resolve.cpp can resolve an owner-owned edict / server-unknown / base-entity identity graph | Host supplies null-edict fallback; real Source edict and server-unknown vtables not owned. Pointers are identities, not dereferenced engine memory |
| Looping sounds | Required host callback | Owner-created sound controller and live player effects |
| Scene ClientActive | Required host callback | Scene manager, voice and player-scene callbacks |

**The native explicit-argument exports are NOT the retail**
'IServerGameClients003' vtable or 'thiscall' ABI. No slot2 hook, original
engine replacement, or retail savegame validation has been performed.

## Test-only entrypoints

- SiN_InvokeServerRestoreCompletion
- SiN_InvokeIndependentServerClientActive
- SiN_InvokeIndependentSimThinkSort
- SiN_InvokeIndependentClientPlayerResolve

Only the independently compiled **server.dll** under
'pc/independent_slot0' provides them. The original-game DLL is not loaded by
these tests. The client DLL must not provide these exports.

## Acceptance and regression gates

1. **Underlying completed Phase1857 milestone:** Windows/MSVC focused
   restore+GameFrame CI succeeded and the full independent PE32 suite reached
   405/405. This does **not** make PR #1877 verified.
2. **PR #1877 source gate:** compile both new leaf modules, verify exports,
   load independent Win32 server/client DLLs, then run
   'independent_server_level_native' and 'independent_server_game_frame_native'
   with assertions enabled in the host test binary.
3. **Negative gates:** reject missing/mixed owner callbacks, reentrant or
   failed ClientActive calls, malformed handles and vector state, invalid
   SimThink indices/times, changed sort descriptor/active-index/inverse
   storage, ambiguous/missing player identities, null fallback failures and
   fallback-mutated registry count/backing array.
4. **Still separate:** owner-original game test must first establish full
   surrounding interface and private SHA-authenticated engine binding
   contract. A reversible owner-only launch should compare event sequence,
   callback state and rollback behavior, not merely observe a loaded PE32
   module.

## Lifetime/TOCTOU constraints

- The sorting owner must **pin both arrays** until callback completion.
  Mutation of descriptor metadata and corresponding live index/inverse
  entries is detected; callbacks that free storage cannot be made safe by
  checking the pointer value afterward. A real engine integration requires
  explicit lifetime ownership and a stable-time condition or exact live
  comparator semantics.
- Player registry backing storage must remain **pinned** through null-edict
  callback and lookup. Count/backing pointer substitution is rejected, but
  this does not prove a raw retail pointer valid or prevent arbitrary hostile
  mutation of entry memory.
- A ClientActive stage that fails after any side effect is permanently failed
  until its owning lifecycle is torn down. It never silently claims an
  inactive restore completed successfully.

## Next cut

Wait for the **newest draft head** of PR #1877 to pass Windows focused CI,
then move from this synthetic boundary to an independently owned
base ClientActive player-activation leaf or a strictly read-only owner-original
callback witness. Do not equate any synthetic test with playable Windows,
Android or Quest execution.

## Retail-static owner-only preflight (no game execution)

The original-free Python tool at
'pc/independent_slot0/Owner-ClientActiveReadonlyPreflight.py' accepts an
owner-local original 'server.dll' path and an independently known expected
SHA-256. It parses PE32 headers, requires unique 'ServerGameClients003'
registration, follows the factory's constant singleton pointer and the
object's vtable through mapped sections, and validates that virtual slot2
targets an executable method with the expected two-argument x86 epilogue.

It **does not** load, call, disassemble, patch, upload, or copy any game DLL,
and does not emit original addresses or bytes. The script embeds **no
binary-derived RVA**. It finds the interface using publicly known interface
name and generic x86 PE32 registration conventions. The built-in
'--self-test' uses a wholly synthetic 3-section PE fixture, with deliberate
bad digests, missing names/registration, corrupt factory, invalid slot2 and
bad epilogue rejected.

Locally, both the synthetic preflight self-test and a private owner-only
read-only check against the SHA-authenticated retail 2006 PE32 'server.dll'
passed. No original DLL was added to the repository or CI. The focused
Win32 workflow runs **only** the synthetic self-test, never the owner's DLL.

To reproduce privately after obtaining the authorized original DLL and
expected whole-file digest independently:

    python pc/independent_slot0/Owner-ClientActiveReadonlyPreflight.py --server PRIVATE_SERVER_DLL_PATH --sha256 EXPECTED_64_HEX

A passing static ABI preflight does **not** establish that the engine
actually invoked slot2, that the player/edict lifetimes match, or that
the independent replacement can be safely installed. Those are separate
retail executable validation gates.
