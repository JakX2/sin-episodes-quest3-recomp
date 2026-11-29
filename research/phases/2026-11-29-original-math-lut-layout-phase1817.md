# Phase1817: correct original gamma output count and rebuild contiguous 34,048-byte source math global image

## High-impact correction to Phase1815

**Phase1815 counted seven gamma output arrays. That count was WRONG.**
In the unchanged original 2006 PE32 server.dll, the final
4,096-iteration gamma loop from 0x2226D060 to 0x2226D0D0
writes TWO different arrays on EACH iteration:

- At **0x2226D07D** a source x87 FST writes a float32
  to original global **0x225844A8 + i*4** (4,096 floats).
  A conditional source store at **0x2226D08B** overrides that
  same float with IEEE 0x3F800000 (1.0f) when the computed
  value is above the source unity threshold.
- At **0x2226D0C7** source native MOV writes a byte
  to global **0x225804A8 + i** (4,096 bytes), after
  source float-to-int conversion and 0..255 clamp.

The original 4,096-float array was omitted from the earlier
Phase1815 research catalog. It occupies **16,384 bytes** at
source VA 0x225844A8 through 0x225884A7. The byte array
was already correctly mapped at VA 0x225804A8..0x225814A7.

The correction updates the original Phase1815 manifest,
the original-only read-only Phase1815 source auditor,
and the Phase1815 research document. The corrected original
source now has **five counted loops, eight distinct gamma
arrays and TEN total math lookup tables** when including
independently authenticated Phase1814 sine and Phase1816
exponent tables.

## Original 34,048-byte contiguous global math array

The corrected eight gamma arrays plus the original sine
and exponent arrays form EXACTLY one **34,048-byte
CONTIGUOUS** original .data/.bss span:

    source original VA [0x225800A8, 0x225885A8)

No gaps or array overlap exist within this source span.

| Original first VA | Exclusive end VA | Entries × width | Producer |
| --- | --- | --- | --- |
| 0x225800A8 | 0x225804A8 | 256 × float32 | 833B gamma loop #3 |
| 0x225804A8 | 0x225814A8 | 4096 × byte | 833B gamma loop #5 |
| 0x225814A8 | 0x225818A8 | 256 × float32 | 833B gamma loop #3 |
| 0x225818A8 | 0x22581CA8 | 256 × float32 | **49B sine** function Phase1814; one-based source pointer |
| 0x22581CA8 | 0x22582CA8 | 1024 × int32 | 833B gamma loop #4; one-based source pointer |
| 0x22582CA8 | 0x22583CA8 | 1024 × int32 | 833B gamma loop #2 |
| 0x22583CA8 | 0x225840A8 | 256 × float32 | **103B exponent** function Phase1816 |
| 0x225840A8 | 0x225844A8 | 256 × float32 | 833B gamma loop #3 |
| 0x225844A8 | 0x225884A8 | **4096 × float32 (missing in Phase1815)** | **833B gamma loop #5** |
| 0x225884A8 | 0x225885A8 | 256 × byte | 833B gamma loop #1 |

The source functions make **11,776 individual element writes**,
totalling exactly **34,048 bytes** of storage when combined.
Original x86 sine and gamma 1024-DWORD loops both use
one-based output indexing. This map uses the source
addresses actually WRITTEN, not the pre-index base
in the relevant native instructions.

The first VA 0x225800A8 and final inclusive source
VA 0x225885A7 are all original-source authenticated.
No original 2006 game DLL address is a valid pointer
in our host test process. All VAs are inert integer labels.

## Authentic binary proof

Original retail server.dll:
SHA256 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.

Phase1815 original complete 833B gamma function:
SHA256 0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6.

Phase1814 original complete 49B sine function:
SHA256 8c48280b176a19ab5eae84babae7ea99c597ab907f354a5afbbfa46caebe910a.

Phase1816 original complete 103B exponent function:
SHA256 c90147e0fcdacae0069d92ed869c094eb800134006793603692c52869ad07b12.

The new Phase1817 owner-private source auditor calls all
three existing whole-function original PE32 auditors,
crosschecks the corrected eight gamma intervals with
the sine/exponent intervals, checks their exact byte
coverage, and authenticates the original fifth-loop
FST float, IEEE float 1.0 conditional clamp and byte
store native instruction windows.

The public CI self-test requires no retail files.
No original executable bytes are committed or sent
to a hosted CI runner.

## New concrete runtime integration infrastructure

The source-only header at:

    include/sin_compat/original_math_lut_layout_phase1817.hpp

provides a compile-time authenticated TEN-array segment
layout and a **caller-owned, checked 34,048-byte x86
little-endian memory image**. Writes and reads use inert
original VAs and must match:
- the original segment's 1-byte or 4-byte element width;
- the segment's original write alignment;
- the segment's inclusive/exclusive memory bounds.

This is not a retail binary replacement memory mapping:
it is scratch storage for reconstructed C++ functions.
It never dereferences 0x2258... retail source VAs.

Native regression executes **11,776 writes** through this
host memory, one for each source-authenticated table
element, verifying every byte of the 34,048-byte span
was written EXACTLY ONCE. Gamma entries receive
synthetic numeric markers, NOT claimed original gamma
values. The actual already-reconstructed Phase1814
sine and Phase1816 exponent numerical generators write
to the same scratch image through independent adapters.
The test refuses invalid outside-range, misaligned and
mismatched-width writes, while keeping legitimate
one-byte/4-byte mixed table adjacency.

GCC, Clang AddressSanitizer/UndefinedBehaviorSanitizer
and native MSVC Windows Win32 run the test under
a dedicated GitHub Actions workflow.

## Reproducible checks

    python3 research/tools/audit_sin_original_math_gamma_table_boundaries_phase1815.py --self-test
    python3 research/tools/audit_sin_original_math_lut_layout_phase1817.py --self-test
    python3 research/tools/audit_sin_original_math_lut_layout_phase1817.py --server /private/server.dll
    cmake -S research/tests/phase1817 -B build-phase1817 -G Ninja
    cmake --build build-phase1817
    ctest --test-dir build-phase1817 --output-on-failure

Windows native 32-bit test:

    cmake -S research/tests/phase1817 -B build-phase1817 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1817 --config Release --parallel
    ctest --test-dir build-phase1817 -C Release --output-on-failure

## Remaining nontrivial source work

The corrected table layout removes the missing 16 KiB
memory block from the port plan. It does NOT prove
all gamma table NUMERICAL calculations are implemented.

Original gamma native function 0x2226CDA0 calls
0x223A7A60 SEVEN times (the last callsite was recovered in Phase1818) as an x87 pow-like helper.
Its full special-case and exponent behavior must
be bounded and reconstructed or replaced with a
numerically validated approximation. The original
gamma function also changes FPU rounding settings
before integer conversions, which must be tested
against the actual owner-held 2006 Windows original
runtime before bit identity can be asserted.

A complete ServerGameDLL003 Init still needs the
original mathematics/gamma bootstrap, game events,
sv_cheats, and further mandatory startup helpers.
No original Windows map boot, replacement game DLL,
Android or Quest 3 execution has been demonstrated.
