# Phase1813: original server CPU-feature-selected math bootstrap dispatch

## Why this original server function matters

Phase1811 recovered the post-emitter original 2006 PE32
ServerGameDLL003 Init tail, identifying two previously unknown
helpers at original VAs 0x2226DCC0 and 0x22263C30.
Phase1812 fully reconstructed the second helper, a 30-byte
three-DWORD startup-context writer, plus its 31-byte reader.

Phase1813 authenticates and partially reconstructs the FIRST
helper, original server.dll 0x2226DCC0. It is an entire
391-byte native x86 function that calls the tier0
GetCPUInformation import, examines four CPU capability bit
masks, installs eight function pointers in source global
slots, marks mathematics initialization state, and then
calls TWO more original native helper functions.

The public Valve/Source SDK has an eight-argument function
named MathLib_Init, often called with gamma/texture gamma/
brightness/overbright/allow-CPU flags. The original source
callsite supplies eight matching original arguments. This
is strong context for identifying the function as
MATHLIB-LIKE INITIALIZATION, but retail binaries do not
provide a confirmed function symbol. The source-exact
facts here are the original CPU bit masks, assignments,
function call edges and argument values, not the name.

Example public contemporary SDK pattern (corroborating
context only, not a byte source or original identity):
https://swarm.workshop.perforce.com/files/guest/knut_wikstrom/ValveSDKCodeutils/vbsp/vbsp.cpp?v=1

## Authenticated original 2006 PE32 source

Unchanged owner server.dll whole SHA-256:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
Image base: 0x22000000.

| Original function / source window | VA | Bytes | Complete SHA-256 |
| --- | --- | ---: | --- |
| ServerGameDLL003::Init containing original callsite | 0x221E7640 | 875 | abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680 |
| CPU/math bootstrap native function | 0x2226DCC0 | 391 | cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450 |
| Original eight-argument callsite prefix | 0x221E77F4 | 28 | 7eddd52eeba92c32d402e122763226d6e89a96f4eb9f15024043f3f0edb34ccd |

The exact original direct call from server Init
0x221E7810 resolves to 0x2226DCC0. It passes
eight x86 stack DWORD arguments (two gamma-like floats
2.2, zero brightness, overbright 2, four boolean
allow-optimization values 1,1,1,1).

The original bootstrap has an indirect CALL through
the imported tier0 GetCPUInformation IAT pointer at
0x223D2154. The owner-private exact PE32 auditor
checks the import hint/name record at 0x224D50D4,
not a guessed API pointer address. No original
tier0 CPU detection code is copied or executed.

Source CPU capability flags are tested as raw bits
from byte [returned CPU info + 4]:

| Original Init argument | CPU capability bit | Effect in this function |
| --- | --- | --- |
| Fifth allowance | 0x20 | Choose six alternate SIMD-like function pointers |
| Sixth allowance | 0x08 | Override all eight dispatch entries, including the first six |
| Seventh allowance | 0x10 | Override only the final two dispatch entries |
| Eighth allowance | 0x40 | Record one capability flag without changing the eight pointer slots |

These are names for original CPU BIT VALUES, not
claims about public SDK CPU-family enumeration
symbols. The source applies precedence in that order:
bit 0x20 first, 0x08 next, 0x10 last. In particular,
a true sixth allowance overrides the first six
changes made by the fifth, and a true seventh
allowance overrides only the sixth/earlier
selection of the final two entries.

The eight original method pointer slots are source
globals at 0x2251B1C4 through 0x2251B1E0, spaced by
four bytes. They initially contain original function
address tokens 0x222680E0, 0x222680F0, 0x222680F0,
0x22268100, 0x22268150, 0x222681A0,
0x2202E940 and 0x22009160.
Alternative original-address pointer selections
are defined precisely in the standalone host
header, as INERT integer labels.

At 0x2226DE1E the original function sets its
initialized flag at original global 0x225885A8.
It then calls original native helper 0x22268910
at 0x2226DE24, and subsequently original helper
0x2226CDA0 at 0x2226DE3D, passing its earlier
float/int source parameters. Neither helper
has been reconstructed in Phase1813. Their
internal mathematics and gamma-table effects
remain UNKNOWN in this phase.

## Implemented source-bounded host model

The new C++17 header
include/sin_compat/original_mathlib_cpu_dispatch_phase1813.hpp
reconstructs ONLY the CPU-feature selection and
dispatch-table update semantics:

- Native original function address tokens are inert
  uint32 values and never executed or dereferenced.
- The host supplies explicit external CPU feature bits
  instead of calling original GetCPUInformation or
  observing any actual user's device CPU.
- The original four allowance flags are explicit.
- All eight default original pointer labels are
  installed, followed by the exact three conditional
  override branches in original source order.
- Original capability flags are reported separately
  from the table, and the original source init-flag
  write is represented as a source observation only.
- An absent CPU information provider refuses
  transactionally as an added host safety guard.
- Source helper calls 0x22268910 / 0x2226CDA0
  remain unimplemented; a separate flag records
  this precise proof boundary.
- Retail module and networking execution stays OFF.

This DOES NOT replace the complete 391-byte function,
the actual compiled Source engine math library, or the
original 875-byte server Init method.

## Source auditor and cross-platform tests

The private read-only source auditor verifies:
- Original whole PE32 server SHA256,
  original full server Init SHA256,
  original complete 391B math bootstrap SHA256,
  original 28B caller argument window SHA256;
- Exact imported GetCPUInformation IAT hint/name;
- Four authentic x86 CPU bit TEST instruction sites
  and their respective source stack argument tests;
- Default pointer table global instruction windows
  and original initialized-flag store opcode;
- Two precise source-relative CALL targets for
  missing downstream native helpers;
- The original function RET and caller invocation.

The public original-free --self-test rejects fake
original binaries without any proprietary bytes.
The new C++ regression covers all 16 CPU-feature
subsets times all 16 boolean-allow subsets
(256 exhaustive combinations), 4,096 additional
deterministic trials, bit-mask precedence, flag-only
0x40 behavior, source pointer-slot ordering,
overflow-safe bounded inputs and negative missing-CPU
information with unchanged output.

Dedicated GitHub Actions runs GCC, Clang
AddressSanitizer/UndefinedBehaviorSanitizer,
Ninja/CMake/CTest, inherited Phase1811/1812
regressions, and native MSVC Windows Win32
compilation and CTest.

### Reproduce source-only portable checks

    python3 research/tools/audit_sin_original_mathlib_cpu_dispatch_phase1813.py --self-test
    g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/test_original_mathlib_cpu_dispatch_phase1813.cpp -o /tmp/sin-phase1813
    /tmp/sin-phase1813
    cmake -S research/tests/phase1813 -B /tmp/sin-phase1813-cmake -G Ninja
    cmake --build /tmp/sin-phase1813-cmake
    ctest --test-dir /tmp/sin-phase1813-cmake --output-on-failure

### Owner-original private audit only

    python3 research/tools/audit_sin_original_mathlib_cpu_dispatch_phase1813.py --server /private/server.dll

## Actual remaining boot blockers

This CPU dispatch selection prefix is not a
fully functioning math library initialization.
The original native 0x22268910 dispatch table
finalizer and 0x2226CDA0 gamma/brightness table
helper must be decompiled and validated separately.

Only after those and the Phase1812 startup-context
helpers should the original server Init proceed
to source-authenticated GAMEEVENTSMANAGER002
resource/gameevents.res and resource/ModEvents.res
registration, required sv_cheats lookup and
three later mandatory boolean startup gates.
Client Init still has original app-system and
subsystem startup requirements.

No replacement 2006 client.dll/server.dll has
successfully booted the original Windows engine.
Android, Quest 3, or VR gameplay remain unproven,
and no commercial binary bytes are included in
public source or CI artifacts.
