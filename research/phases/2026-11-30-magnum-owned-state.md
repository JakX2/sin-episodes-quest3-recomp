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


## Follow-up: split character-wide inventory from weapon state

The new `magnum_owned::Inventory` is separate from `State`. One explicitly
supplied inventory is shared by distinct weapon states belonging to the
same full character identity (epoch, index, generation). The weapon
retains clip and both deadlines. Reserve changes and notification counters
are now character-owned. The caller must enforce one inventory object per
live character; this change does not install a global player registry.
The inventory busy latch blocks another weapon from entering during the
same operation. Any uncertain partial completion conservatively latches
both owners, so changing weapons cannot bypass failure.

Eight new adapter contract cases passed locally using GCC -O2 and Clang
ASan/UBSan, with warnings as errors. The exact adapter and test blobs were
hash-verified. These tests use a reduced declarations-only API header and
explicit attack/ammo test doubles; they do not execute the recovered attack
or shared ammo functions. The existing actual DLL-loading test was updated
to use the new interface and contains six additional cases (20 total),
including two distinct map-owned Magnums sharing reserve ammo, depletion,
cross-weapon recursion, cross-weapon failure and identity rejection. That
updated integration test and the complete checkout header build are pending.
The portable runner from the previous section targets the updated loader
test and likewise still needs a fresh full-header execution.

Standalone contract test on Linux, using the full project declarations:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Ipc/independent_slot0 \
    pc/independent_slot0/test_magnum_inventory_contract.cpp -o /tmp/sin-inventory-test
/tmp/sin-inventory-test
```

The staged CMake build also registers `independent_magnum_inventory_contract`.
No retail code, original assets, actual game firing/damage, or network
publication was exercised. The next gameplay boundary is game-frame
admission with the real live player/weapon owner and actual firing effects.


### Additional local execution evidence

After the shared-inventory commit, the expanded 20-case DLL-loader test was
actually executed against the portable dynamically loaded module under both
GCC -O2 and Clang ASan/UBSan (warnings treated as errors): **20/20 passed
in each build**. Both the changed adapter and expanded test matched their
committed Git blob hashes. The ammo and secondary attack source slices
matched the baseline exactly; the fixture and both original-ammo-definition
source/header files matched the repository blobs as well. This supersedes
the pending local expanded-fixture statement above, but does NOT supersede
the pending full-checkout header/Win32 DLL test. The local API declaration
subset and map/campaign fixture remain substitutions, as previously noted.

The separate eight-case adapter contract test also passed both compilers.
The actual recovered functions confirmed cross-weapon shared reserve
depletion, independent timers, cross-weapon reentrancy refusal, and
character-wide refusal after an uncertain fire callback. These are
experiment-verified portable code results, not proof of actual engine
invocation, input gating, damage or active networking.


## Follow-up: port-side frame admission and attack execution

The staged `native_magnum_frame_admission.h` connects an already
decoded secondary attack request to the owned weapon/inventory adapter.
It validates character identity and selected weapon, simulation and
transition state, owner readiness, reload/holster state, a finite game
clock, and the owned secondary deadline before executing the existing
attack API. A character-wide cursor consumes each admitted event before
dispatch, even when dispatch is refused; another weapon cannot replay
that event. The cursor is initialized for one character lifetime and
requires owner-issued monotonically increasing request identifiers.
Blocked requests are not consumed; an owner may re-evaluate them.
The existing two live attack clock queries are unchanged.

**Evidence classification:** the prior `WeaponSession::selected()` and
`WeaponRuntime::secondary_attack()` models provide precedent for
owner/selection and reload/holster checks, and `native_server_game_frame`
exposes simulation time and transition state. However, the actual 2006
player usercmd/ItemPostFrame dispatch and attack priority have not been
verified here. The inclusive cooldown comparison and event cursor are
explicit *new port integration policies*, not recovered retail behavior.
This does not hook the engine game frame or decode raw buttons. No
primary/secondary priority, reload cancellation, or exact retail
scheduling is claimed.

**Executed local tests:** 20 prior Magnum cases plus 12 new admission cases
passed under GCC -O2 and Clang ASan/UBSan with warnings as errors.
The portable dynamically loaded module uses the same exact recovered
Magnum and CombatAmmo source slices, original ammo definitions, and
map/campaign fixture as the preceding validation. The adapter and
expanded DLL-loader test sources were hash-verified. Cases cover inclusive
deadline boundary, cooldown with zero external attack calls, empty clip
event consumption, stale/wrong identities, paused simulation/transition,
no request, owner blocked/reloading/holstered, invalid input, busy
character, underlying API refusal, partial failure, and replay across
weapon switches. The full header and PE32 DLL tests remain outstanding.
The existing CMake target automatically includes this expanded test
because it builds the same source file; the portable runner is unchanged.

**Next blocker:** establish a verified live owner/frame observation
provider, map original button/attack dispatch semantics and the actual
firing/damage service boundary. The owner-issued event cursor must not
be mistaken for a verified Source command or tick counter. W1/W2 remain
open; Q0 remains blocked. No retail game invocation was attempted.


## Follow-up: connect recovered target dispatch to the Magnum fire callback

The original target-filter/TraceAttack reconstruction (PR #194, Phase 142)
already exists in `src/original_bullet_target_dispatch.cpp`. The new
`native_magnum_resolved_hits.h` calls that implementation for each
synchronously supplied target candidate. The owner/weapon identity must
be live in the same epoch. The host owns tracing, candidate order,
penetration/spread, opaque damage-info construction, and actual
TraceAttack effects. No hit count per shot is assumed; a zero-shot
record may not emit candidates (port-side contract). Rejected filters
and stale targets skip dispatch, whereas malformed candidates, unsupported
classes or callback failure stop the stream. A partially delivered
operation propagates through the existing attack and inventory failure
latches; it is not replayed or rolled back.

**Reproduced defect:** before the change, a host damage-filter callback
that invalidated the target still led to TraceAttack dispatch on that
stale generation. The original source blob (56b7e521...) reproduced this
with an assertion failure, exit 134. The fixed implementation rechecks
target liveness before invoking a live filter and before TraceAttack.
The same repro then passed under Clang ASan/UBSan. This is a new port
lifetime guard, not a claim about retail callback invalidation behavior.

**Executed tests:** the actual reconstructed target-dispatch source
was linked into the existing portable Magnum loader test. Both GCC -O2
and Clang ASan/UBSan passed all **46 cases** (20 Magnum + 12 frame
admission + 14 resolved-hit cases), with warnings as errors. Tests cover
the frame-to-fire-to-filter-to-TraceAttack connection, DUAG combined
damage bits, player/prop dispatch routes, misses, exact-type and game
filter refusal, target removal during lookup or filter, wrong epoch,
recursive delivery, trace/TraceAttack failure, and zero-shot behavior.
The original ammo and attack source slices, ammo definitions, original
dispatch header/source and new/changed source files were checked
against their Git blob hashes. Portable map/campaign fixture and reduced
API declarations still apply. The actual independent Windows DLL test
and full checkout header build are outstanding. The existing CMake target
and portable runner now link the recovered target-dispatch source.

**Important boundary:** TraceAttack is not equivalent to final damage.
Do not connect directly to common alive-health reduction (PR #176)
without recovering the intervening MultiDamage/rules/armor/modifier
semantics. The current host supplies all target candidates and effects,
and the bridge is not installed into the actual game engine. No original
collision, health changes, owner runtime or W1 completion is claimed.
Next evidence target is the actual FireBullets/MultiDamage handoff,
including live owner frame and engine trace observations. W1/W2 remain
open; Q0 remains blocked.


The test now clears NDEBUG before including the fixture header so its
assertions remain active in Release. An additional explicit -DNDEBUG
build of the loader test passed all 46 cases under GCC -O2 and Clang
ASan/UBSan against the same portable modules. No Windows claim follows.


## Follow-up: finalized common-health boundary

The prior Phase 142 evidence explicitly excludes MultiDamage/health
application. Phase 125 (PR #176) establishes the common health reduction,
not intervening armor, game rules, class modifiers or accumulation. New
`native_magnum_finalized_damage.h` therefore exposes a synchronous host
seam for independently authenticated *final* common-health arguments.
The host owns collision, accumulation and its flush order, modifiers,
damage info, engine state and death callbacks. It can supply final
health events during or after hit dispatch, rather than forcing each
TraceAttack to cause a health write. Unique increasing delivery IDs
are a port integration policy, not an original sequence counter.
Duplicate, invalid, nested, or partially failed deliveries are refused;
previously committed health writes remain reported and the existing
weapon/inventory failure latch blocks replay. Multiple distinct
deliveries to the same victim are accepted. Zero shots cannot produce
finalized damage in this scoped port contract.

Two reproducible lifetime defects in the previous common-health source
(blob 5e007f5c...) were identified: a host can invalidate the victim
during the health read or after a confirmed write, yet the old code
attempted the next callback on the stale generation. Both repros
exited 134 on assertions against the old source. The patched code
rechecks liveness after reads/writes, records confirmed writes, and
distinguishes StaleVictimAfterWrite (uncertain partial completion) from
a stale victim before any write. Both repros pass Clang ASan/UBSan.
Unused rule-header includes were removed from the common-health source;
the actual rule implementations are not modified.

Local integration: all **64 cases** passed GCC -O2 and Clang ASan/UBSan,
with -DNDEBUG and warnings-as-errors (test assertions explicitly enabled):
20 owned-state, 12 frame-admission, 14 hit-dispatch, 18 finalized-damage.
The fixture supplies deliberately synthetic final amounts, including
12.9 (truncated to 12) and a lethal amount, so no retail Magnum damage
value is claimed. Tests exercise finalization during TraceAttack and
after trace, multiple and duplicate events, misses and filter rejection,
already-dead/stale victims, invalid data, failed health/death callbacks,
failure after a committed write and recursion. Exact recovered ammo/
attack slices and independently authored target/health code are used;
the new source hashes are checked against the tested local files.
The local loader still uses reduced server API declarations and a
portable map/campaign fixture. CMake and the portable runner link the
actual common-health source for future full-header and PE32 validation.

**Remaining gate:** no actual original-game FireBullets/MultiDamage
invocation, modifier ordering, live victim health store, or network
feedback is demonstrated. Do not equate this hosted final-argument
test with W1. Next retrieve actual owner evidence for the intervening
damage pipeline and live frame dispatch, and verify full-header/Win32
builds before owner testing. Q0 remains blocked; W1/W2 remain open.


### Superseding correction: recovered fractional health stage

Review of the complete fixed-service API and Phase 1214 evidence revealed
that the older Phase125 truncation helper is incomplete for repeated
fractional damage. The newer recovered common-health code carries
fractional damage in character state (original +634), includes a
take_damage==1 events-only branch and does not write health when there
is no integer reduction. The staged bridge now requires and calls
the existing `SiN_GetCombatDamageApi` numeric stage. It reads typed
health/fraction/mode/life state and commits fraction before health,
reporting confirmed writes independently. A later callback failure
or stale generation does not roll back either store. The host receives
the numeric output for the outer damage path; the bridge does NOT
infer death dispatch from the numeric output. Class-specific reactions
and outer life-state handling remain external. The legacy Phase125
lifetime fixes remain valid but that numeric helper is no longer used
by this Magnum bridge.

The updated portable module dynamically exports the **exact** existing
`common_health_stage` slice (blob 24c05636b33870c8ee66afc34ed6c3aa12925860).
The real Windows test loads the existing CombatDamageApi export from
the independent server DLL. The current portable runner extracts that
slice from the checked-out source; no duplicate implementation is
committed. Both GCC -O2 and Clang ASan/UBSan with -DNDEBUG and -Werror
passed **70/70** (20 Magnum + 12 frame admission + 14 hit dispatch +
24 finalized-damage cases). The old legacy-health tests in the
previous section are superseded for the Magnum path. New cases verify
four quarter hits cause exactly one health reduction, two half hits
carry correctly, events-only mode preserves fraction/health, victim
invalidation after fraction write, malformed fraction and negative
amount refusal. Fraction/store failure and interruption remain
fail-stop. Health reaching zero is observed without pretending the
outer death wrapper was executed.

The complete fixed-service header was inspected, but could not be
materialized as a complete local file through the connector; the
local build still uses the relevant declarations subset. The exact
numeric stage, attack/ammo slices, fixture and adapter/test hashes
were verified. No complete checkout/Win32 build or owner game
invocation is claimed. Next W1 evidence remains the original
FireBullets/MultiDamage and outer life-state/engine handoff. No new
original DLL bytes were inspected.
