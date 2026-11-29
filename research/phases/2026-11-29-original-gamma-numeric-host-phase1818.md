# Phase1818: source-bounded numerical reconstruction of all eight original gamma tables

## What Phase1818 implements

The unchanged owner's 2006 PE32 SiN Episodes server.dll has a
complete 833-byte math gamma/brightness initializer at
original VA **0x2226CDA0**, with entire SHA256:

    0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6

Original whole server.dll SHA256:

    568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650

Phases1815/1817 authenticated the original five loop bounds
256/1024/256/1024/4096, all EIGHT gamma output arrays and the
previously omitted original 16 KiB float LUT. Phase1814 and
Phase1816 independently recovered original sine/exponent helpers.
Phase1817 then proved that the eight gamma arrays plus sine and
exponent occupy exactly **34,048 contiguous bytes** in original
global storage and expose **11,776 distinct element positions**.

This phase makes the next meaningful step toward executable
porting behavior: a **bounded platform-neutral C++17 numerical
model for all five gamma loops**, including arithmetic,
input parameters, byte/f32/int32 values and original output
addresses. It also integrates the earlier sine/exponent
generators into the same host-owned 34,048-byte scratch image.

**THIS IS NOT A BIT-IDENTICAL ORIGINAL x87 RECOMPILATION.**
The source original gamma math calls a large CRT-style
function at 0x223A7A60 using x87 ST0/ST1 arguments.
The portable implementation uses std::pow(double) and
nearbyint(), which can differ in rounding, domain
handling, FPU control word and float32 conversion. Its
output should be treated as a numerically grounded
candidate for a port, to be compared against owner-side
original Windows FPU results before equivalence claims.

No original proprietary executable or DLL bytes are
compiled into this source and no original game DLL is
run by the hosted tests.

## Original x87 pow helper: seven callsites, not six

Source original 833B function calls exact same native
x87 power helper at **0x223A7A60 seven times**:

    0x2226CE3E
    0x2226CEFE
    0x2226CF72
    0x2226CF88
    0x2226CF9E
    0x2226CFDE
    0x2226D06E

Phase1815's first catalog had only SIX. The SEVENTH
callsite at 0x2226D06E is part of the final 4096-element
float/byte gamma loop. Phase1818 corrects the catalog,
auditor, previously written phase reports, and adds a
dedicated seven-call original PE32 source auditor.

The original target's 0x223A7A9B slow path uses FXCH ST(1)
and FSTP to receive its two x87 floating inputs, and
has many additional CRT exceptional-number paths.
Its complete behavior has NOT yet been reconstructed,
but all seven original callers have source operand
provenance and independent rel32 target verification.

The original gamma helper's normal numerical call
domain is positive gamma and texture gamma, nonnegative
brightness, and source input bases that are >=0. The host
explicitly rejects NaN, infinity and invalid gamma
parameters rather than reproducing every original CRT
pow exception branch.

## Formula/control-flow reconstruction, loop by loop

Inputs correspond to the gamma helper's four original
32-bit stack arguments: gamma (float), textureGamma
(float), brightness (float), and overbright (int32).
The caller inside original MathLib-style source helper
passes values for normal game initialization
approximately (2.2, 2.2, 0, 2).

**Loop 1, 256 bytes, original 0x2226CE30:**
- Clamp gamma **only for these early calculations** to
  maximum 3.0, according to original FCOM branch.
- Compute float32-rounded exponent textureGamma/min(gamma,3).
- Evaluate pow(i * original rounded-f32(1/255), exponent)
  and scale by 255.
- Convert with x87 truncation mode, clamp to 0..255,
  store byte to original 0x225884A8 + i.

**Loop 2, 1024 DWORDs, original 0x2226CEA0:**
- Original source brightness cutoff is 0.125 if
  brightness <=0; 0.05 if brightness>1; otherwise
  float32(0.125 - brightness*brightness*0.075).
- Start f = i * original double(1/1023).
  When brightness<=1, multiply f by brightness.
- If f<=cutoff, map f/cutoff*0.125.
  Otherwise map 0.125+(f-cutoff)/(1-cutoff)*0.875.
- Round the corrected fraction to float32 and apply
  pow(f, float32(1/min(gamma,3)))*255.
- Truncate/clamp and store int32 at 0x22582CA8+i*4.

**Loop 3, 256 iterations, three float32 arrays,
original 0x2226CF60:**
- Let original x87 base = i*rounded-f32(1/255).
- Float array A stores pow(base, textureGamma).
- B stores pow(float32(base), original double
  0.45454543828964233).
- C stores pow(float32(base), original double
  2.200000047683716).
- Store one float32 to each original array A/B/C
  per iteration at bases 0x225800A8,
  0x225814A8 and 0x225840A8 respectively.

**Loop 4, 1024 DWORDs with 1-based original
destination, original 0x2226CFD0:**
- pow(i*original DOUBLE(1/1023),1/textureGamma)*255
  converted with original x87 truncated-int path.
- Store at original source 0x22581CA8+i*4
  (original x86 instruction uses base 0x22581CA4
  and increments ESI BEFORE FISTP/result write).
- After this loop the original function calls the
  103-byte Phase1816 exponent table helper
  at source 0x2226D01F. The host does so too when
  constructing the complete 34,048-byte math image.

**Loop 5, 4096 iterations with TWO outputs each,
original 0x2226D060:**
- Let x=i*original DOUBLE(1/1024), not 1/4096.
- Compute raw=pow(x, 1/**ORIGINAL** gamma), using
  the gamma that the function saved before the
  early cap-to-3 branch.
- Multiply raw by 0.5 for overbright==2,
  by 0.25 for overbright==4, or by 1.0 otherwise.
- Original x87 FST at 0x2226D07D stores a float32
  to VA 0x225844A8+i*4; if raw>1.0 original
  overrides that float with exactly 1.0.
- The x87 ST0 still holds the UNCLAMPED raw when
  multiplied by 255 for an independent byte conversion.
  The original uses a float32 intermediate, FISTP
  with its restored FPU control word, then 0..255
  saturation. Output byte is at VA 0x225804A8+i.

The host deliberately produces final stored values
with one write per distinct output position.
The original native fifth loop can perform an
additional overwrite on the SAME float position
when raw>1.0. Therefore 11,776 refers to
**distinct element locations**, not necessarily
the exact total number of executed native MOV/FST
memory instructions for every parameter set.

## Concrete source and test artifacts

- include/sin_compat/original_gamma_numeric_host_phase1818.hpp
  implements the bounded C++17 portable mathematical model,
  original table writes and source stage traces.
- tests/test_original_gamma_numeric_host_phase1818.cpp
  exercises six parameter sets (including original
  approximately 2.2/2.2/0/2), original upper gamma
  cap differences, brightness-only effect, overbright
  control, proper sine/exponent output, seven invalid
  input refusals and seven injected host write failures.
- research/tools/audit_sin_original_gamma_numeric_host_phase1818.py
  checks whole unchanged server.dll SHA256, complete
  833B gamma helper SHA, ALL SEVEN x87 power callsite
  rel32 targets, the native power FPU stack signature
  and original mathematical constants, gamma cap,
  brightness cutoff, source original 1/1023 and
  1/1024 steps, original 0.5/0.25 overbright branches,
  independent 4096-float clamp/byte writes, and
  calls the Phase1817 corrected full-table original
  source auditor.
- Phase1815's original gamma loop catalog and auditor
  are corrected to seven original x87 pow call edges.
- research/tests/phase1818/CMakeLists.txt provides
  standalone strict Linux and native Win32 CTest.
- Dedicated GitHub Actions workflow runs public
  original-free opcode-auditor metadata checks,
  GCC, Clang ASan+UBSan and native MSVC Win32 tests.

The full combined host build populates all EIGHT
gamma arrays plus the Phase1814 sine and Phase1816
exponent arrays, for **11,776 distinct output elements
across 34,048 bytes**. It preserves original call
order: sine first, gamma loops 1..4, exponent table,
then gamma loop 5. Original VA labels remain inert,
so no addresses point to commercial game code.

### Portable test commands

    python3 research/tools/audit_sin_original_gamma_numeric_host_phase1818.py --self-test
    python3 research/tools/audit_sin_original_gamma_numeric_host_phase1818.py --server /private/server.dll
    cmake -S research/tests/phase1818 -B build-phase1818 -G Ninja
    cmake --build build-phase1818
    ctest --test-dir build-phase1818 --output-on-failure

Native MSVC x86:

    cmake -S research/tests/phase1818 -B build-phase1818 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1818 --config Release --parallel
    ctest --test-dir build-phase1818 -C Release --output-on-failure

## Remaining boot equivalence conditions

A playable original Windows replacement server.dll
requires MORE than lookup-table arithmetic. The
original CRT x87 pow helper 0x223A7A60 has complex
special-number and FPU-mode semantics, and rounding
differences can change byte/int lookup results.
The next verification step is an owner-side original
Windows x86 probe that captures all eight original
gamma table OUTPUTS from a legally installed,
SHA256-authenticated source game process and compares
them byte-for-byte to candidate native x86 output.

Server Init still must complete the original game
event resource registrations, required sv_cheats
lookup, three later boolean startup gates and
other internal subsystem setup. Client Init must
complete its original app-system connector and
remaining subsystem initialization. No original
engine replacement DLL, map load, player spawn,
Android or Quest 3 boot is claimed by this phase.
