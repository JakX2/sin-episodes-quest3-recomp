# Phase1815, corrected Phase1817: original server 833-byte gamma/brightness table construction source map

## Origin and proof boundary

The original 2006 PE32 server.dll mathlib-like function at
0x2226DCC0 was recovered in Phase1813. Its second downstream
call at 0x2226DE3D targets original 0x2226CDA0.
That call receives the four original math initialization
parameters, broadly consistent with gamma, texture gamma,
brightness and overbright based on contemporary public
Valve SDK usage. The 2006 original PE32 has no recovered
symbol to CONFIRM the function name or every parameter
semantic. Source-level facts below come exclusively from
the user's exact unchanged original server.dll.

Original server.dll entire SHA256:
568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.

| Original native source region | VA | Bytes | Entire SHA-256 |
| --- | --- | ---: | --- |
| Caller, math-bootstrap function | 0x2226DCC0 | 391 | cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450 |
| Gamma/brightness table helper | 0x2226CDA0 | 833 | 0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6 |
| Related gamma table finalizer | 0x2226CD30 | 103 | c90147e0fcdacae0069d92ed869c094eb800134006793603692c52869ad07b12 |

The original 833-byte helper ends in RET at 0x2226D0E0,
followed by an original INT3 padding byte at 0x2226D0E1.

**This phase is deliberately a research source map, NOT a
numerically faithful reconstruction of the gamma tables.**
It authenticates the complete original function body and
source output locations, loop counts and call edges,
without claiming that a portable C++ pow(), floor or rounding
policy recreates the exact x87 behavior.

## Five original loops, eight output tables (Phase1817 correction)

The original 833-byte function contains FIVE counted native x86
loop regions with **eight** distinct source output arrays. The final
4096-iteration loop makes TWO destination writes, a 32-bit float
and a byte, each iteration. Phase1815 initially omitted the float
output; Phase1817 identified and corrected that mistake:

| Source loop start | Count | Original output | Exact destination range |
| --- | ---: | --- | --- |
| 0x2226CE30 | 256 | byte table | 0x225884A8 through 0x225885A7 |
| 0x2226CEA0 | 1024 | DWORD table | 0x22582CA8 through 0x22583CA7 |
| 0x2226CF60 | 256 | three float tables (one write to each per iteration) | A: 0x225800A8 through 0x225804A7; B: 0x225814A8 through 0x225818A7; C: 0x225840A8 through 0x225844A7 |
| 0x2226CFD0 | 1024 | DWORD table, one-based destination indexing | 0x22581CA8 through 0x22582CA7 |
| 0x2226D060 | 4096 | **float table** at 0x2226D07D, then a separate **byte table** at 0x2226D0C7 | Floats: 0x225844A8 through 0x225884A7; bytes: 0x225804A8 through 0x225814A7 |

Count values derive from complete original CMP ESI
immediate operands 0x100,0x400,0x100,0x400,0x1000.
Every table output store opcode embeds its original
VA and output width. The combined eight array
ranges do NOT overlap.

The 1024-DWORD table beginning at original base label
0x22581CA4 uses a particularly important source quirk:
the original code increments ESI *before* storing.
Thus it writes indices **1 through 1024**, preserving
base element 0. This is similar to Phase1814's 256
x87 sine values written to 1-based output indices.

**A further Phase1817 finding:** these eight gamma tables, the
Phase1814 256-float sine table, and the Phase1816 256-float exponent
table form TEN contiguous original arrays covering the exact
**34,048-byte region 0x225800A8 through 0x225885A7** with no gaps.
The 4096-float table (16 KiB) occupies the space between the
third 256-float gamma table and the final 256-byte gamma table.
Its original x87 FST at 0x2226D07D is followed by a conditional
single-precision 1.0 clamp at 0x2226D08B; the same loop
writes the 4096-byte gamma table at 0x2226D0C7.

Several arrays lie directly adjacent in original global memory:
- Three-float-table A ends immediately before the final
  4096-byte table begins.
- The 4096-byte table ends immediately before
  three-float-table B begins.
- Three-float-table B ends immediately before the
  original Phase1814 sine table's written region.
- The sine table ends immediately before the 1-based
  1024-DWORD table's written region.
- The 1-based table ends immediately before the
  initial 1024-DWORD gamma table begins.

These placements are grounded actual source address
arithmetic. Their complete semantics and consumers
still need separate evidence.

## Helper calls and x87 numerical dependence

The original gamma/brightness helper calls the same
native math subfunction at original VA 0x223A7A60
SEVEN times, from original instruction VAs (Phase1818 correction):

- 0x2226CE3E
- 0x2226CEFE
- 0x2226CF72
- 0x2226CF88
- 0x2226CF9E
- 0x2226CFDE
- 0x2226D06E (Phase1818 recovered final loop power call)

Its inputs are loaded on the x87 stack; it appears
power/exponent-like, but its complete behavior
and return precision are NOT reconstructed here.
The function also calls original 0x2226CD30
from VA 0x2226D01F. The complete 103-byte native
helper is SHA256-authenticated as an independent
function region, not claimed behaviorally equivalent.

Original native code temporarily changes the x87
control word before FISTP integer conversions,
and clamps some resulting table entries to
0 through 255. Float gamma values depend on
x87 arithmetic, original double constants,
conversion rounding, and those nested math helpers.
Blindly substituting std::pow() would risk
off-by-one values and wrong game-engine lookup tables.

## Machine-verifiable artifacts

A new research catalog lists each original
loop's start, bound, compare instruction,
store instruction, output element width,
first/last output addresses, one-based
indexing, nested helper calls and unresolved
numeric semantics:

    research/catalog/original_math_gamma_table_boundaries_phase1815.json

The new owner-private read-only original PE32 auditor:
- Validates exact whole original server SHA256,
  entire 833-byte helper function SHA256, and
  parent complete 391-byte bootstrap SHA256;
- Verifies all FIVE CMP ESI immediate bounds;
- Checks all EIGHT original source output table
  store instructions and their embedded VAs;
- Checks the 1-based loop increment and index;
- Validates all seven direct relative calls to
  0x223A7A60 and one to 0x2226CD30;
- Verifies complete 103-byte subordinate
  function SHA256 and original RET boundary;
- Checks eight non-overlapping table ranges,
  lengths and expected original write widths.

Hosted Linux CI runs only the invented-data source
catalog self-test and fake-original file rejector
plus inherited Phase1813/1814 host regressions.
Hosted Windows uses native MSVC x86 only for the
already implemented Phase1814 sine-table test.
No original 833-byte gamma numerical model is
compiled or executed in Phase1815.

### Reproduce private source audit

    python3 research/tools/audit_sin_original_math_gamma_table_boundaries_phase1815.py --self-test
    python3 research/tools/audit_sin_original_math_gamma_table_boundaries_phase1815.py --server /private/server.dll

## Next original implementation boundary

Recover the complete native 0x223A7A60 math helper
and original 0x2226CD30 gamma finalizer with their
precise x87 calling convention and numerical
rounding first. Only then derive a platform-neutral
numerical port of all eight gamma tables, validating
its output against an owner-held original 32-bit
Windows runtime if that runtime can be instrumented.

This is source research, not a fully initialized
Source math library, ServerGameDLL003 Init, playable
SiN Episodes Windows game DLL replacement, Android
engine executable or Quest 3 VR port.
