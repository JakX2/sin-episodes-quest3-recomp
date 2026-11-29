# Phase1819: authenticated owner-only original 2006 Win32 x87 gamma output comparison

## Actual goal: graduate beyond synthetic numerical guesses

Phases1814–1818 recovered the 2006 SiN Episodes original
server.dll math bootstrap's:
- 49-byte x87 sine initializer, 256 output floats;
- 103-byte x87 exponent helper, 256 output floats;
- 833-byte gamma/brightness initializer's five counted
  loops, eight output arrays, seven CRT x87 pow callsites;
- exact 34,048-byte original global-memory span covering
  all ten arrays without holes; and
- a portable source-shaped numerical reconstruction
  producing candidate values for all tables.

However, portable C++ std::pow(double), std::sin(double),
std::ldexp(double) and std::nearbyint are not guaranteed
bit-identical to the original 2006 x87 FSIN, power helper,
FPU control-word rounding or internal float conversions.

**Phase1819 supplies an owner-only REAL ORIGINAL x86 OUTPUT
COMPARISON TOOL**. It is the first dedicated path toward
observing actual original 2006 math output as opposed to
merely source hashes and synthetic numerical samples.

It does NOT claim an original engine module boots or
that matching output has already been measured. The tool
must be run locally by the owner in a trustworthy
Windows x86 environment containing the unchanged original
server.dll and all the original DLL runtime dependencies.

## Tool and exact SHA safety gate

Source:

    research/tools/sin_owner_original_gamma_compare_phase1819.cpp

Standalone native MSVC Win32 build:

    cmake -S research/tests/phase1819 -B build-phase1819 -G "Visual Studio 17 2022" -A Win32
    cmake --build build-phase1819 --config Release --parallel
    ctest --test-dir build-phase1819 -C Release --output-on-failure

The default usage message and the --self-test mode NEVER
load or invoke original game code. The self-test checks
SHA256("abc") against a known answer, rejects a synthetic
fake MZ file and proves public source-only operation.

A private original math execution requires EVERY condition:

1. Native 32-bit Windows; an owned, legally installed
   original 2006 SiN Episodes: Emergence server.dll file.
2. Exact original entire file SHA256
   568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
   The comparator authenticates the ENTIRE OWNER FILE
   before calling any LoadLibrary function.
3. Explicit opt-in argument:

       sin_phase1819_owner_gamma_compare.exe --owner-execute-sha-pinned-original "C:\SiN\bin\server.dll"

   Pass the actual ABSOLUTE Windows path to the exact
   unchanged original DLL. Its original dependencies
   should be installed in the same game environment.
4. Acceptance that Windows LoadLibraryEx executes the
   original game's native DllMain and two further
   original internal functions in a disposable process.
   In particular, this is NOT a normal engine start.
   The tool cannot guarantee the original module
   initializes fully without normal engine context.

Hash failures are REJECTED before DLL loading. The
tool will not load or execute a similarly named but
modified DLL. Wrong argument order or absent opt-in
does not load any original module.

## What the optional original-retail execution does

After confirming SHA, and only after explicit user opt-in:

1. Builds the Phase1818 **portable** numerical
   34,048-byte candidate in a host-owned scratch image.
   This occurs BEFORE invoking any original functions,
   so the original routines cannot alter the host
   comparison code's FPU state prematurely.
2. Calls Windows LoadLibraryExA on the SHA-pinned
   original server.dll using its own directory as the
   runtime dependency search context. Windows may
   relocate the module; all source method and memory
   locations are resolved as RVAs added to the actual
   loaded module handle.
3. Calls ONLY two original server.dll internal native
   functions, with x86 CDECL:
   - Original 49-byte sine helper RVA 0x268910
     (preferred original VA 0x22268910), no args.
   - Original 833-byte gamma helper RVA 0x26CDA0
     (preferred original VA 0x2226CDA0), with
     original observed source inputs:
     float gamma=2.2, float textureGamma=2.2,
     float brightness=0, int overbright=2.
   These functions were each hash-authenticated
   against the unchanged original server.dll.
   The gamma helper itself calls original x87
   pow and the 103-byte exponent helper.
4. Reads exactly 34,048 bytes from original module
   RVA 0x5800A8 through Windows ReadProcessMemory.
   The original native global range is the ten
   arrays authenticated in Phases1815–1817.
5. Immediately unloads original module from the
   disposable comparison process.
6. Compares every byte of the original observation
   to the separate Phase1818 portable host candidate.
   Prints ONLY per-array byte counts, mismatch counts,
   and overall exact-match status. It never prints
   original function bytes, private original values,
   absolute process pointers, original paths or
   raw table contents.

One numerical mismatch is useful evidence of remaining
x87 float or rounding differences, not evidence that
either table model or the original game is broken.
Zero mismatches in a SINGLE run would prove only the
specific parameter/FPU/runtime comparison, not
universal equivalence.

The comparator uses a narrowly scoped Windows SEH
wrapper for the two direct original function calls.
That catches some source access violations but
cannot make executing incomplete original game
initialization wholly safe. Always run this optional
probe in an isolated owner-controlled Windows process.

## Public GitHub Actions behavior

The dedicated Phase1819 workflow:
- Runs inherited Phase1817/1818 original-free source
  and portable numerical model tests on Linux.
- Compiles the opt-in owner tool using REAL
  MSVC x86 on a Windows hosted runner.
- Runs ONLY --self-test without any original
  retail DLL, original game file, private executable
  code, or user data present.
- Uploads ONLY the newly compiled host-side EXE,
  named sin_phase1819_owner_gamma_compare.exe.

The public workflow DOES NOT call the opt-in flag,
does not load any original retail module and does
not collect an owner's original output.

If the exact GitHub Actions build passes, the
binary artifact can be downloaded and executed
by the owner against their unchanged installed
game. No original DLL needs to be uploaded to
GitHub or this chat for that experiment.

## Remaining original-game integration

This genuine-original **optional** math output witness
does not implement ServerGameDLL003 Init's game events,
sv_cheats, remaining native bool startup gates,
AutoGameSystem startup and shutdown, or the client
VClient011 app-system and HUD initialization.

A successful math comparison would remove numerical
uncertainty for this one retail math helper context.
Real original Windows engine game-module initialization,
map load, gameplay, Android and Quest 3 still require
separate verified runtime milestones.
