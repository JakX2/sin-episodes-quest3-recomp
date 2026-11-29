# Phase 1777: source-authenticated RecvTable teardown and reinitialization lifecycle

## Owner-original evidence

The unchanged user-owned original **2006 SiN Episodes `engine.dll`**, SHA-256 `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`, was read locally. Nothing from the commercial PE32 binary is included in this repository or public CI.

Two complete original functions are SHA-locked with their exact x86 instruction boundaries and original calls:

| Original function | Address | Size | Whole SHA-256 |
| --- | --- | ---: | --- |
| Recursive RecvTable teardown | `0x20085750` | 69 bytes | `1d5d4014767999dfd755efdbdd08ecfb5aa8db6df078e38d9fb08857246c7f44` |
| Registry cleanup wrapper | `0x200856A0` | 168 bytes | `9316c83c1f82c48628b17a99db334d0c1442b1e77578b030ff88f23ded29e6d8` |

The audit also independently rechecks source recursive initialization `0x20085630` (102 bytes) and Phase1776's original free-chain reset `0x20086E40` (81 bytes). It authenticates recursive calls, calls from the indexed registry, the original type-5 nested RecvProp pointer at +0x28 and 60-byte stride, and the cleanup/reset control flow.

## Recovered original semantics

The native teardown helper tests RecvTable byte **+0x11**, returning immediately if zero. For an initialized table it **first clears** byte +0x11 and DWORD runtime state at **+0x08**, then visits the source 60-byte RecvProp records. A property whose type at +0x04 equals **5** causes recursion into its nested RecvTable pointer at +0x28. Clearing the parent before recursing prevents cycles from infinitely revisiting the same table. Shared nested tables clear only once.

The original registry cleanup at `0x200856A0` traverses the active engine indexed list rooted at `0x202FDC48`, invoking recursive teardown on each table. If the caller's cleanup flag is set, it invokes Phase1776's reset/free-chain builder and conditionally releases the original heap buffer. **Two additional engine-owned subregistries** are cleaned via calls to `0x20086A50` and `0x20086C60`; those lifetimes are not modeled here.

A partial cleanup can clear RecvTable flags without rebuilding the free chain. This is not a claim that the original engine can then safely reinitialize without other work.

## Host-only roundtrip

`include/sin_compat/original_engine_recvtable_teardown_phase1777.hpp` implements a bounded, test-owned recursive clearer over Phase1773's inert host table graph. The separate runtime metadata vector models the original DWORD at +0x08. It validates all references before applying state changes and adds safe depth/property limits; **these are host safety behavior**, not a faithful representation of unchecked retail failure modes.

The C++17 tests compose:

1. Phase1773 class enumeration and nested RecvTable initialization.
2. Phase1776 indexed registry insertion for every initialized table.
3. Phase1777 recursive table and runtime-state clearing.
4. Phase1776 free-chain reset.
5. A second full initialization using **the same recycled indices** with no high-water growth.
6. Second teardown, plus malformed-pointer, already-uninitialized, invalid-root and recursion-depth refusal controls.

Local GCC, Clang and GCC AddressSanitizer/UndefinedBehaviorSanitizer tests passed. A standalone Linux/Windows MSVC Win32 workflow is provided. Public CI uses fabricated metadata and never authenticates commercial bytes.

## Strict boundary

This phase does **not** implement the engine's original auxiliary registry cleanup helpers, heap ownership, source network bitstreams, complete RecvProp proxies/flags, client class ID assignment or entity/event constructors. The retail `VClient011.slot5` and production `ClientClass.recvTable` remain disabled, and neither playable Windows startup nor Android/Quest 3 execution has been demonstrated.

Further work should concentrate on a source-complete real RecvTable/creator pair plus engine class-ID behavior before a guarded retail Windows startup attempt.

## Reproduction

Public original-free:
- `python3 research/tools/audit_sin_original_engine_recvtable_teardown_phase1777.py --self-test`
- `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_recvtable_teardown_phase1777.cpp -o /tmp/sin-phase1777 && /tmp/sin-phase1777`

Owner-private original:
- `python3 research/tools/audit_sin_original_engine_recvtable_teardown_phase1777.py --engine /private/engine.dll`
