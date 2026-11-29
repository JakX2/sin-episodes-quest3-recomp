# Phase1814: original 2006 PE32 49-byte x87 sine table initializer

## Recovered original function, fully authenticated

In Phase1813 the unchanged owner-held 2006 server.dll revealed
the 391-byte server mathlib-like bootstrap function at original
VA 0x2226DCC0, including its dispatch pointer selection. The
first downstream CALL at original VA 0x2226DE24 targets the
49-byte native function at **0x22268910**. Unlike the CPU
dispatch prefix, this complete helper is now small enough to
reconstruct directly from its entire original x86 method.

Original entire server.dll SHA256:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.

| Original source region | VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Math/bootstrap caller function | 0x2226DCC0 | 391 | cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450 |
| Entire x87 sine loop helper | 0x22268910 | 49 | 8c48280b176a19ab5eae84babae7ea99c597ab907f354a5afbbfa46caebe910a |
| Native 8-byte sine-step double constant | 0x22454578 | 8 | 6135714a7b78f551814c5591129dc5343c6f01bd306fc9b225e8a9bfa1d4d2e3 |

The exact original instruction sequence, paraphrased to
source-level behavior rather than copied as executable bytes:

1. Push one scratch register and set the integer loop
   counter to zero in stack-local DWORD memory.
2. FILD the current integer counter as x87 floating point.
3. Increment the integer counter, before the final
   floating-point result store.
4. Multiply the x87 operand by the original double
   constant **0.02454369260617026**, which is 2*pi/256.
5. Apply native x87 FSIN to the result.
6. FSTP to 32-bit floating point at address
   original global **0x225818A4 + counter*4**.
7. Loop while the incremented counter is less than
   0x100 (256). Pop scratch register and RET.

**Important source indexing discovery:** Original input angles
are generated from integers **0 through 255**, while the
original destination float slots are **1 through 256**.
The original function does NOT write destination slot zero.
A reconstruction that fills slots 0 through 255 instead
shifts the lookup table incorrectly and is not source faithful.

Original x87 instructions occur at:
- FILD at 0x22268920
- FMUL original 64-bit double at 0x2226892E
- FSIN at 0x22268934
- FSTP destination float at 0x22268936
- Branch to loop at 0x2226893D

The original site 0x2226DE24 directly calls
0x22268910. All native method bytes, source
caller and original constant are hash-authenticated in
the owner-private read-only Python source auditor.

## Precise numerical fidelity boundary

Original 2006 PE32 code uses x87 FILD/FMUL/FSIN with
an 80-bit internal floating point register and finally
stores a rounded 32-bit float. The host implementation
uses **portable std::sin(double)** and explicitly narrows
to float; this preserves angles and output structure,
but it is **NOT guaranteed bit-identical to x87 FSIN**,
which can have slightly different approximation and
rounding behavior.

Therefore the reconstruction is labelled numerical
approximation, and its tests use tight numerical
tolerances plus exact original destination-address and
write-order checks. It must not be used as evidence
that the game's full math library produces identical
bits on Windows, ARM or Android.

## Implemented host-safe source model

New header:
include/sin_compat/original_mathlib_sine_table_phase1814.hpp

The host model supplies a simple callback for writing a
32-bit float bit-pattern to a HOST OWNED table. Original
x86 VA 0x225818A4 is only an inert metadata label, never
a writable pointer in the host process. It reproduces
exactly 256 consecutive writes, with original slot 0
unchanged. A failure returned by the host callback
stops on the offending source address, preserving
earlier writes without invented rollback.

It does NOT execute any original x86 game function,
call original engine math services or enable
replacement game modules.

## Tests and private-source auditor

Public C++ tests verify:
- Exactly 256 writes to the original source-labelled
  destinations base+4 through base+1024, each once.
- Slot zero remains unchanged and data for source
  angles sin(0), sin(pi/2), sin(pi), sin(3pi/2),
  sin(255*2pi/256) is numerically appropriate.
- Every 256-element result is finite and within
  tight numerical tolerance of host double std::sin.
- 100 complete deterministic replays produce equal
  host bit patterns, without asserting they equal x87.
- Synthetic host write failures at element 0,1,64,
  128,255, including correct partial-write
  persistence and precise original VA reporting.

The owner-private auditor checks unchanged whole server
SHA, whole 391-byte original bootstrap SHA, exact
49-byte sine-helper SHA, exact eight-byte original
step SHA, and eleven source x86 instruction windows
including 1-based destination FSTP, loop counter and
Jcc target. The original-game PE32 bytes never enter
public GitHub source or hosted CI.

Dedicated GitHub workflow includes GCC, Clang
AddressSanitizer/UndefinedBehaviorSanitizer,
Ninja/CMake/CTest, inherited Phase1812/1813
regressions, and native MSVC Windows Win32
compilation and CTest.

### Reproduce

    python3 research/tools/audit_sin_original_mathlib_sine_table_phase1814.py --self-test
    python3 research/tools/audit_sin_original_mathlib_sine_table_phase1814.py --server /private/server.dll
    cmake -S research/tests/phase1814 -B /tmp/sin-phase1814-build -G Ninja
    cmake --build /tmp/sin-phase1814-build
    ctest --test-dir /tmp/sin-phase1814-build --output-on-failure

## Remaining original mathematics initialization

The second downstream original helper at **0x2226CDA0**
still requires source decompilation. It receives original
gamma/texture gamma/brightness/overbright arguments and
likely initializes lookup tables, but its exact behavior,
table layout, numerical rounding and output globals
are not established in this phase.

The original 391-byte bootstrap's CPU dispatch and
sine loop are now reconstructed independently.
The original 875-byte server Init still contains
event-resource registration, sv_cheats resolution,
other native startup gates and subsystem setup.
No playable original Windows replacement DLL,
Android or Quest 3 engine boot is established.
