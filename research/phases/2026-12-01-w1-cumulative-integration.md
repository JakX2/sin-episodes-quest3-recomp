# W1 cumulative integration candidate — 2026-12-01

## Parent evidence and scope

Common ancestor: `cd45b2252508aa2b7c7ec90a75b4e907a05045a6`. This is a true two-parent
integration of lifecycle/pin branch `6285d5773b8bbc7dbc7e89d7ead4f1f922050420` and
Magnum branch `06d1a2b58b4513710f7d6f0d2f977202fe87e630`, preserving both histories.
The two inputs were compared relative to the common ancestor:
12 lifecycle/pin paths and 16 Magnum paths, no overlap. The tree
uses the exact Magnum blobs on the lifecycle/pin tree. An additional
test-only Phase1784 assertion and focused cumulative CI workflow are
included here. No merge into main, force-push, or branch deletion.
This is a candidate, not a fully verified cumulative development tip.

## Already demonstrated on the separate branches

- Lifecycle exact `4c6e13a`: Win32 focused run
  https://github.com/JakX2/sin-episodes-quest3-recomp/actions/runs/46539927197
  compiled native client/server, verified exports and passed both
  actual independent DLL Level/GameFrame CTests (2/2). The preceding
  run crashed in the large test executable; moving startup table
  storage to heap corrected the observed regression. Stack exhaustion
  is plausible, but its original exception code is unconfirmed.
- Magnum exact `06d1a2b`: focused run
  https://github.com/JakX2/sin-episodes-quest3-recomp/actions/runs/46540091506
  passed full-header portable GCC/Clang-ASan/UBSan 70 cases, separate
  8-case inventory contract and actual PE32 independent server DLL
  loader/contract CTests (2/2). The earlier reduced-declaration
  limitation is superseded by this full-header run.
- Phase1793/1794 failed the old CSV digest. Phase1705 documents exact
  corrected SHA256 ee990e1ee8a57ffc095ac2fbd49b29619ac28259df4b683a275215446d34f045;
  raw bytes were hashed and matched. Only the single overlay +44 row
  differs from creation revision 737c131; all names unchanged.
  Commit 6285d57 changes just the two stale pin strings, not the CSV
  or fail-closed checks.
- Phase1784 Clang failed -Werror on unused kSourceOverlayParentSlot.
  This candidate uses the constant to verify the exact source table
  slot token, preserving all warnings and the earlier graph checks.

## Cumulative validation

The new workflow builds both independent PE32 DLLs and seven focused
CTest targets; runs portable connected lifecycle and Magnum suites
and original-free GCC/Clang metadata audits. These are **pending** for
the combined tree at creation. Independent branch successes do not
prove the merge's behavior. Root repository CI may run as well.
After cumulative CI, compare main-only commits before any convergence
into main; do not assume main already includes this research chain.

## Dependency and acceptance ledger

Still external: actual engine interface initialization and live
player methods/identity provider; raw player input decoding, exact
retail scheduling, firing/trace/collision, MultiDamage ordering,
damage modifiers and outer life-state/death wrappers; network
serialization/prediction and HUD. The new port-side bridges execute
with test-owned callbacks; no new original DLL bytes or owner-game
execution is claimed. W1 and W2 remain open, Q0 engine feasibility
remains blocked. Do not equate independent PE32 loader validation
with an original engine boot. Canonical issue #1874.
