# Phase1824: original server Init cross-phase composition, strict source-order fail-closed

## Why this integration phase exists

Previous source-authenticated phases reconstructed meaningful pieces
of the unchanged 2006 PE32 SiN Episodes original server.dll:

- Phase658: ServerGameDLL003 Init's sixteen required engine
  interface versions, two distinct original factory provenance
  paths, VSoundEmitter001 initialization and fourth-argument
  globals pointer.
- Phase1813: original 391-byte CPU-feature-selected eight-entry
  math function-pointer table dispatch prefix.
- Phases1814/1815/1816/1817/1818: exact original math global
  34,048-byte ten-array layout; 11,776 element destinations;
  a portable numerical approximation of eight gamma arrays,
  plus the previously recovered 256-float sine and exponent tables.
- Phase1812: complete original 30-byte three-DWORD context
  writer, preserving engineFactory/second Init arg/filesystemFactory.
- Phases1820–1821: complete 54-byte required sv_cheats
  lookup, complete 36-byte ConVar registration dispatcher,
  complete 35-byte developer wrapper and exact native
  GAMEEVENTSMANAGER002 virtual slot+0x04 resource loads.
- Phase660: original 277-byte AutoGameSystem registration
  and virtual-initializer behavior.

These tests previously passed in isolation, but did not prove
that their expected source state can be passed between
subsystems or that missing dependencies abort correctly.

**Phase1824 integrates the REAL preexisting C++ reconstruction
implementations into ONE native Win32 x86 synthetic startup fixture.**
It does not reimplement or duplicate their individual math,
factory, ConVar or AutoGameSystem algorithms.

## Entire original Init and validated source call order

Unchanged whole original server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Original complete ServerGameDLL003 Init:
VA 0x221E7640, 875 bytes, entire SHA256:

    abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680

The source original 2006 PE32 x86 code is authenticated in
a new read-only original-binary auditor. The significant
call/branch locations, IN THE ACTUAL ORIGINAL ORDER:

| Original source instruction VA | Action | Integrated status |
| --- | --- | --- |
| 0x221E7649..0x221E77D7 | 16 required factory queries | existing Phase658 model invoked |
| 0x221E77E6 | SoundEmitter slot zero, requires AL=true | existing Phase658 model invoked |
| 0x221E7810 | 391-byte math initialization 0x2226DCC0 | CPU dispatch Phase1813 + PORTABLE numeric math Phase1818 |
| 0x221E782A | context triple store 0x22263C30 | existing Phase1812 model invoked |
| 0x221E783F | first event resource/gameevents.res virtual slot1 | actual native x86 synthetic +0x04 call |
| 0x221E7842 | ConVar register/developer wrapper 0x221E6450 | actual native x86 synthetic +0x20/+0x0C calls |
| 0x221E784C | required sv_cheats 54-byte registry lookup | actual native x86 synthetic +0x10/name traversal |
| 0x221E7861..0x221E7914 | **17 direct original registration/helper calls** plus five virtual+0x24 registry calls | UNIMPLEMENTED gap; default model STOPS HERE |
| 0x221E7924 | second event resource/ModEvents.res virtual slot1 | only test-only explicit gap bypass |
| 0x221E7927 | AutoGameSystem 0x221F5700 required bool | existing Phase660 model invoked ONLY after test-only bypass |
| 0x221E7930 | original native BOOL gate 0x221AD8A0 | UNIMPLEMENTED; tested hard stop |
| 0x221E7939 | original native BOOL gate 0x22149B60 | UNIMPLEMENTED; no true-success path |
| 0x221E7942..0x221E79A0 | later engine factory, allocation, stats and player-manager bootstrap | UNIMPLEMENTED final section |
| 0x221E79A1 | original common fail-return | original ABI 4-DWORD stack cleanup |

The complete original Init's remaining source registration gap
includes **17 original direct relative CALL instructions**
that are independently authenticated, including repeated
calls to original function 0x221F56E0, and a set of virtual
registration methods (+0x24). We do not represent these
as successful simply because the corresponding earlier
synthetic tests happen to pass.

Three original mandatory BOOL checks follow the second event:
original AutoGameSystem first, then 0x221AD8A0 and 0x22149B60.
All three branch to original common failure exit on false.
The final two helpers are NOT reconstructed in this phase.

## Source-shaped integration class

New C++ header:

    include/sin_compat/original_server_init_composition_phase1824.hpp

One Composition::Run input supplies:
- Existing Phase658 engine host;
- Existing Phase1818 caller-owned math table writer;
- Existing Phase1812 fixed source-global context host;
- Existing Phase660 AutoGameSystem synthetic memory host;
- Three native C++ x86 synthetic interfaces: game-event
  manager, ConVar linked-list head and engine ConVar provider;
- Explicit engine factory, opaque second Init argument,
  distinct filesystem factory and fourth globals pointer;
- Explicit synthetic CPU features/permissions;
- Input gamma/brightness parameters.

It executes source-ordered selected steps, preserving the
state and the exact code that existing phases already
implement. No original 2006 executable bytes are linked.
All retail global VAs are inert address tokens managed by
synthetic host memory. No game DLL is LoadLibrary-loaded.

The result records stage, source original blocked VA,
all real phase result objects, source event-call count
and required ConVar match.

**Critical safety/accuracy property:** the normal integration
mode ALWAYS returns Code::UnimplementedRegistrationGap at
original VA 0x221E7861 after required sv_cheats success.
It DOES NOT call the second event or AutoGameSystem because
the original registration sequence between them has not
been rebuilt.

For additional independent testing ONLY, an EXPLICIT
exerciseLaterSyntheticStageDespiteMissingRegistrations flag
allows a synthetic bypass of that missing original block.
It then invokes original Phase660 AutoGameSystems::initialize_all
on a host-only synthetic array, but even after success, the
result ALWAYS returns Code::UnimplementedBooleanGates at
original 0x221E7930. Both originalInitReturnedSuccess and
originalModuleRunnable flags stay FALSE unconditionally.

This is not a production bypass or a means to claim
ServerGameDLL003::Init returns true against the retail engine.

## Dedicated regression

Native MSVC x86 tests link these actual implementation files:

    src/original_module_init_phase658.cpp
    src/original_server_autogamesystem_phase660.cpp

And reuse Phase1813/1818/1812/1820/1821 actual header
functions. They execute one integrated synthetic successful
prefix with:

- All 16 source interface versions in the exact original order,
  including the distinct third-argument filesystem factory;
- A real Phase658 VSoundEmitter slot-zero callback and fourth
  globals pointer commit in original order;
- CPU dispatch source capability-table selection;
- All 11,776 source math table writes in a single 34,048-byte
  host-owned region;
- The original 3-word (engine, opaque second, filesystem)
  pointer context store;
- An actual synthetic native x86 GAMEEVENTSMANAGER002
  virtual slot1 with first resource/gameevents.res;
- Three ConVar slot8 Register callbacks, engine CVar
  virtual slot3 developer lookup and a required named
  sv_cheats traversal through native slot4 GetName;
- Correct source stop BEFORE second event and AutoGameSystem.

Then it tests a second explicit synthetic-only scenario,
which reaches the second event, calls the ACTUAL Phase660
AutoGameSystems implementation with an existing synthetic
system vtable callback, and STOPS at the two remaining
unimplemented BOOL gates.

Further failure tests cover:
- Missing a middle required interface version;
- Sound emitter virtual initialization false;
- Missing CPU feature provider;
- Failure of math host table write at entry 800;
- Failure of 3-DWORD context store at second original global;
- Missing game-event manager provider;
- Missing engine ConVar developer provider;
- Missing required sv_cheats despite optional developer success;
- Optional developer NULL continuing to required sv_cheats;
- An AutoGameSystem virtual-init return false; and
- Invalid original factory input refusing all callbacks.

Every result is checked to keep originalInitReturnedSuccess=false
and originalModuleRunnable=false.

## Reproducible verification

Linux public source-only metadata and SHA fake-original test:

    python3 research/tools/audit_sin_original_server_init_composition_phase1824.py --self-test

Owner-held original PE32 file private source audit:

    python3 research/tools/audit_sin_original_server_init_composition_phase1824.py --server /private/server.dll

Native MSVC Win32 x86 cross-phase regression:

    cmake -S research/tests/phase1824 -B build-phase1824 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1824 --config Release --parallel
    ctest --test-dir build-phase1824 -C Release --output-on-failure

Dedicated CI performs Linux original-free source audits,
GCC/Clang sanitizer inherited math regressions, and native
MSVC x86 integrated CTest. No proprietary executable, user
original DLL or original game runtime enters hosted CI.

## Exact remaining original boot blockers

This integration is NOT a native retail game replacement
and has NOT started the original Windows engine.

Source-verified blockers:
1. Original MathLib-like CPU dispatch, 49-byte sine,
   103-byte exponent and gamma numeric model need
   bitwise owner original x87/FPU comparison and the
   actual external CPU and math engine initialization.
2. The 17 original direct registration/helper edges,
   plus five original +0x24 virtual registration calls
   between required sv_cheats and second event,
   need real source reconstruction and live provider wiring.
3. Original BOOL gates 0x221AD8A0 and 0x22149B60
   remain unimplemented; both are required to be true.
4. The later original factory request, object allocation,
   engine stats call and other post-Init procedures
   are not wired into a working replacement server.dll.
5. The client.dll still needs complete original Source
   app-system/HUD/entity/prediction initialization and
   actual factory callbacks against a retail Windows engine.

A working original Windows game map / player spawn is
the NEXT meaningful runtime milestone after closing
those blockers. Android, Quest 3, or VR remain downstream.


## Phase1825 follow-on: six of the original gap calls now share a decompiled 23B helper

The initial Phase1824 report cataloged all seventeen original direct
registration/helper callsites in 0x221E7861..0x221E7914 as unimplemented
as an integrated behavior. Phase1825 subsequently recovered the COMPLETE
23-byte common array append function 0x221F56E0, shared by SIX of those
source callsites at 0x221E78D8, E3, EE, F9, 7904 and 790F.

This is not equivalent to recovering the six original object-producing
factory functions that supply its arguments. The Phase1824 production-default
boundary still stops at original 0x221E7861 before the unmodeled dictionary
registrations. One separately explicit synthetic-only option can now
invoke the six authentic-shaped wrapper callbacks with six **invented
fixture object tokens** between the gap and second event; this uses the
REAL previously reconstructed Phase660 array insert callback and proves
that all seven fixture game systems can be initialized in source order.

The original object-producer constructors, earlier five dictionary virtual
registrations and two later mandatory BOOL gates remain unresolved; the
result still never reports original GameDLLInit success or runnable DLLs.
