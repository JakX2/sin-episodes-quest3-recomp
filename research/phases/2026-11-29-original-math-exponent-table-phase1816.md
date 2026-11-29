# Phase1816: decompile original 103-byte x87 exponent lookup initializer

## Complete original source provenance

The original 2006 PE32 SiN Episodes server.dll
contains an 833-byte gamma/brightness lookup-table
initializer at 0x2226CDA0, catalogued in Phase1815.
Its native CALL at 0x2226D01F invokes original
0x2226CD30. This smaller **103-byte** native function
has been recovered in full as an integer-exponent
lookup table initializer.

Unchanged original owner server.dll SHA256:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.

| Original function | VA | Bytes | Entire SHA-256 |
| --- | --- | ---: | --- |
| Source gamma/brightness caller | 0x2226CDA0 | 833 | 0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6 |
| Complete x87 exponent helper | 0x2226CD30 | 103 | c90147e0fcdacae0069d92ed869c094eb800134006793603692c52869ad07b12 |

The original source function begins with native:
- ECX = -128, representing the signed integer exponent.
- EDX = 0x22583CA8, original table output pointer.
- ESI = 256, loop iterations.
- One local IEEE float DWORD value of 2.0
  with original bits 0x40000000.
- Original x87 FLD 1.0 from 0x223D22F8
  (float32 bits 0x3F800000).

For each exponent from **-128 through +127** the
source code:
1. Computes abs(exponent) as an integer.
2. Uses repeated x87 multiplication and squaring
   to calculate 2^abs(exponent).
3. For negative original exponents applies x87
   FDIVR with source float 1.0, yielding 2^exponent.
4. Multiplies the result by original source float
   at 0x223D3A20, with exact IEEE bits
   **0x3B808081 = approximately 0.003921568859368563**,
   a rounded single-precision approximation to 1/255.
5. Converts to float32 with original FSTP,
   writing to the original output pointer.
6. Increments ECX and output EDX by one exponent
   and four bytes respectively, decrementing ESI.

The original output table contains exactly 256 float32
entries at 0x22583CA8 through 0x225840A7.
The immediately following original source gamma
float table identified in Phase1815 begins
at 0x225840A8. The 103-byte helper therefore
fills the previously unmapped 1024-byte gap
in the original math lookup-table layout.

This complete native function uses plain RET,
followed by original INT3 padding, and is
called directly by the original gamma helper.
The private auditor verifies its entire 103B SHA256,
the original caller, constants and full opcode
witnesses for exponent bit tests, x87 reciprocal,
multiplication, FSTP and loop termination.

## Host model and deliberate numerical caveat

Source-shaped portable C++17 implementation:

    include/sin_compat/original_math_exponent_table_phase1816.hpp

The host computes the mathematically equivalent
power-of-two scaling using std::ldexp(double, exponent)
and the EXACT original float32 scale bit pattern.
It stores 256 float32 bit-pattern outputs to
HOST-OWNED memory callbacks labelled by exact original
source VAs. No proprietary executable pointer
is called or dereferenced.

This preserves the original control-flow
exponents, table width and write order, but
does **NOT guarantee bit-identical original x87
FPU results under all source control-word modes**.
In particular, negative exponents can produce
subnormal float32 results and exact x87 rounding
cannot be established solely through portable
double math. The C++ regression checks numerical
tolerance rather than implying universal bit equality.

## Cross-platform tests

The new regression verifies:
- All 256 source-original exponent positions
  and corresponding host-owned output VAs.
- Proper table endpoints and immediate adjacency
  to Phase1815's following gamma float table.
- Original source scale float bit pattern at
  exponent zero, which occurs at index 128.
- Extreme negative/subnormal-like and large
  positive exponent values without infinity.
- 100 complete deterministic replays under
  each host's floating-point environment.
- Host failure injection at input indices
  0,1,64,128,255, including correct partial
  writes and precise original VA reporting.

The original read-only auditor checks
whole original server SHA256, whole 833B parent
function hash, whole 103B native helper hash,
source float constant bits, original exponent
counter and source FSTP store instructions,
and exact original rel32 callsite.

Dedicated public CI performs fake original PE32
rejection without commercial bytes, Linux GCC
and Clang AddressSanitizer/UndefinedBehaviorSanitizer,
Ninja/CMake/CTest, and native MSVC Windows Win32
CTest. It also reruns the Phase1814 sine helper
and Phase1815 gamma source catalog checks.

### Run source checks

    python3 research/tools/audit_sin_original_math_exponent_table_phase1816.py --self-test
    python3 research/tools/audit_sin_original_math_exponent_table_phase1816.py --server /private/server.dll
    cmake -S research/tests/phase1816 -B /tmp/sin-phase1816-build -G Ninja
    cmake --build /tmp/sin-phase1816-build
    ctest --test-dir /tmp/sin-phase1816-build --output-on-failure

## Remaining boot and numerical work

The exponent table is only ONE original math
lookup array. The Phase1815 parent has five
more complex loop regions and calls the native
pow/exponent-like helper 0x223A7A60 seven times, including the final-loop callsite confirmed in Phase1818.
A faithful full math/gamma initializer will
require reconstructing those x87 formulas and
control-word rounding, then comparing actual
output against the unchanged original Windows
2006 runtime if an authenticated owner-side
probe becomes available.

The original server Init still must complete
event resources, sv_cheats resolution and three
late BOOL gates. Client Init must complete its
app-system registration and subsequent startup.
No original engine game DLL replacement, Windows
map, Android, Quest 3 or VR boot is claimed.
