# W1: Magnum secondary owned-state adapter (staged)

Baseline: `cd45b2252508aa2b7c7ec90a75b4e907a05045a6` (PR #1877).
Master execution plan: issue #1874. Q0 is still blocked in PR #1875,
despite a verified Android ARM64 diagnostic module compile. Keep the
separate player/restore lifecycle staging branch and pending Windows CI intact.

## Ownership boundary

The adapter in `pc/independent_slot0/native_magnum_owned_state.h` calls the
existing, independently authored Magnum secondary attack and shared CombatAmmo
APIs. It supplies clip mode, clip count, ammo type, 32 reserve slots and both
attack deadlines from one authoritative independent state. Reserve reads
and debits use the existing CombatAmmo implementation, not a second version
of the original subtraction rule. The state is intended for one weapon /
character pair and cannot yet replace a general character inventory shared
by all weapons. Local change counters are publication markers, not active
Source network dirty notifications. The normal-state adapter rejects negative
ammo values; the existing underlying recovered path remains unchanged.

The actual attack function keeps its recovered order, including two clock
reads and the live reserve-count recheck. The adapter does not invent an
input/cooldown gate, firing/trace/damage logic or game owner. It requires
the caller to admit the attack from the real game frame, provide remaining
queries and effects, and execute firing through an explicit external callback.
It does not yet own primary attack, player input, reload, clock/animation
services, impact/damage, network serialization/prediction or HUD feedback.
Failure after effects is fail-stop, with already committed state preserved.

## Validation

- Local isolated Linux dynamic-module tests: 14/14 GCC -O2 and 14/14
  Clang ASan/UBSan, using exact source slices for the existing independent
  Magnum and CombatAmmo implementations and exact shared ammo definitions.
  Git blob hashes for slices and definitions were checked against baseline.
  The local build used a reduced declarations-only API header and a
  campaign/map lookup fixture, not the full server DLL or real engine.
- A reproducible portable runner compiles the corresponding checked-out
  source slices and actual header in an isolated temporary directory.
  The complete checked-out-header build still needs confirmation.
- The same test program is registered as
  `independent_native_magnum_owned_state` in the independent Win32 CMake
  build and loads the actual independent server DLL via LoadLibrary.
  That Windows integration test has not yet run.
- Cases: normal clip and empty clip, reserve 3/1/0, fallback without debit,
  malformed state, wrong epoch/generation, failed firing, post-fire failure,
  recursive invocation, unregistered host callbacks, and repeat attack.
  Owned query/effect tags may never leak to the external test host.

Reproduce portable tests on a checkout:

```sh
python research/portable_magnum/run.py --compiler g++
python research/portable_magnum/run.py --compiler clang++ --sanitize
```

Actual Windows independent DLL gate:

```powershell
cmake -S pc/independent_slot0 -B build-magnum -G "Visual Studio 17 2022" -A Win32
cmake --build build-magnum --config Release --target sin_native_magnum_owned_state_test --parallel
ctest --test-dir build-magnum -C Release --output-on-failure -R "^independent_native_magnum_owned_state$"
```

## Next acceptance milestone

After reconciling this staged branch with the verified Windows integration
tip, establish actual loaded DLL results. Connect a single character-owned
inventory across weapons and a live weapon-state owner, route the recovered
attack from an admitted game frame, then implement/verify the actual
fire-to-hit/damage boundary. Only an owner-original game run with the
required independent code/state and dependency ledger can pass W1.
Do not mark W1 or W2 complete on these source tests. No original DLLs,
original disassembly, assets or owner-private files are included.
