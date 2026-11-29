# Phase 1786: original 28-byte AnimOverlay helper write map and four callbacks

## Owner-original evidence

On 2026-11-29, the owner-provided **unchanged 2006 PE32 client.dll** was extracted read-only from the supplied Google Drive `SE1/bin.zip` archive. The independent whole-file SHA-256 exactly matches the Phase1784 known identity:

`6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`.

All original source routines were inspected locally via x86 disassembly. Original executable bytes stay private, and no archived binaries are tracked by GitHub.

New **whole-function** hashes, verified with two CC terminator bytes:

| Original source function | VA | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Animation array prepare/grow and zero new items | `0x240C0780` | 65 | `f0e59c3637bdfdae7c8a73b72119f9a26992a6c57b81686cfbb8bece9a40fbdd` |
| Animation overlay length-change handler | `0x240C3500` | 353 | `df9c1ac392cba85a2108dc7ff8e5130d4aaaed33e94a6c64c0aca54957abe309` |
| Default template datatable receive proxy | `0x24126CE0` | 11 | `016529308820e753867bd2c2dc5176a2ef2d947df9772b7b58425b0192893ec1` |

Inherited Phase1784 SHA-pinned parents: `0x240C3670` (154B), `0x24126B50` (113B), `0x241271B0` (621B), `0x24127150` (44B), `0x24127180` (46B). The two more dispatch wrappers at `0x24127100` (29B) and `0x24127120` (35B) are checked by whole boundary and exact instruction witnesses.

## Native 28B helper: seven DWORD slots, only six initialized

Original parent `0x240C3670` supplies the **real** arguments: `0x240C0780` (array prepare), `0x240C3500` (length changes), stride `0x20`, array member `0x7A4`, count 15. It constructs a **type-5** nested `RecvProp` template with datatable proxy `0x24126CE0` at source RecvProp `+0x24`. The `0x241271B0` builder allocates 28B and selects the type-5 branch.

| Helper field | Authenticated original source write | Outcome |
| --- | --- | --- |
| `+0x00` | copy template `RecvProp+0x24` | `0x24126CE0` source datatable callback |
| `+0x04` | **no write for type-5 branch** | **indeterminate**, not a proven zero or callable callback |
| `+0x08` | builder input callback | `0x240C3500` |
| `+0x0C` | builder input callback | `0x240C0780` |
| `+0x10` | builder input stride | `0x20` |
| `+0x14` | builder input member offset | `0x7A4` |
| `+0x18` | builder input count | `15` |

At original `0x2412725C`, a type==5 branch selects a write at `0x24127279` to helper `+0`; only the *alternative* branch at `0x24127285` writes helper `+4`. Public tests **must not** claim that helper +4 is zero-initialized, is a valid callback, or will be executed by the original network decoder.

## Four original dispatch frames

| Wrapper VA | Helper target | Original indirect call stack | Important effect |
| --- | --- | --- | --- |
| `0x24127100` | `+0x08` | 3 DWORDs | calls the 353B length-change handler |
| `0x24127120` | `+0x0C` | 3 DWORDs | calls 65B grow/zero handler, then writes pointer output |
| `0x24127150` | `+0x04` | 3 DWORDs | later-entry var proxy (helper slot is not written by native type-5 constructor) |
| `0x24127180` | `+0x00` | 4 DWORDs | first-entry datatable proxy using 11B original callback |

The 65B `0x240C0780` function observes vector count at `(parent+memberOffset)+0x0C`, grows it through an original engine allocation helper when below target, and zeroes newly allocated **0x20-byte** items. Its host replacement is not yet a full implementation.

The 353B `0x240C3500` function reads overlay count at `parent+0x7B0` and array header at `parent+0x7A4`. It also mutates related animation state and invokes other functions, so the existing model must not invoke this function or pretend length changes are implemented.

## Implementation and tests

- `research/tools/audit_sin_original_overlay_helper_abi_phase1786.py` verifies original whole-file hash, exact source method lengths/hashes, native caller arguments, six helper writes, conditional seventh branch, all four indirect calls, and direct caller/callee targets. Public `--self-test` refuses fabricated original DLLs; private `--client` was run and passed.
- `original_client_overlay_original_helper_phase1786.hpp` represents each of the seven words with an **explicit written flag**. It reuses Phase1699's safe offset arithmetic and models the four original CDECL stack shapes as inert tokens, never as native function pointers.
- `test_original_client_overlay_original_helper_phase1786.cpp` tests all 15 layer indices, 3/3/3/4 call-word count differences, the type-5 `+4` uncertainty, all six source-write field mutations, output preservation on refusal, last-layer truncation and 32-bit overflow.
- Phase1784's **actual 191-class / 227-table / 1,818-RecvProp** graph test now compares all fifteen Phase1785 bounded host proxy offsets with the authenticated Phase1786 dispatch frames.
- Native Win32 CMake test and dedicated Linux GCC/Clang, sanitizer and Windows MSVC Win32 CI have been added.

**Local validation:** original PE32 auditor passed against the unchanged owner-provided DLL; C++ standalone passed optimized GCC and Clang ASan/UBSan. Full graph + Windows exact-commit CI are separate and must not be reported green until GitHub finishes them.

## Hard runtime gate

This phase recovers *the fields and call frames*, not the full game callbacks. The original 353B length handler's gameplay side effects, original 65B array resize/grow allocator, aux/context destructors, live RecvTable ownership, actual network decoder and retail `VClient011.slot5` remain unimplemented. No Windows gameplay boot, Android native execution or Quest 3 session is established.

### Reproduce

Public original-free:
```sh
python3 research/tools/audit_sin_original_overlay_helper_abi_phase1786.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_overlay_original_helper_phase1786.cpp -o /tmp/sin-phase1786
/tmp/sin-phase1786
```

Private, read-only:
```sh
python3 research/tools/audit_sin_original_overlay_helper_abi_phase1786.py --client /private/client.dll
```
