# Phase 1788: original 353B AnimOverlay length-change ordering

## Private original 2006 PE32 evidence

Unmodified owner-provided `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, was inspected read-only from supplied Drive game assets. The new `research/tools/audit_sin_original_overlay_length_transition_phase1788.py` combines Phase1786 and Phase1787's whole-file/function checks with new 353B handler, 111B detacher, 149B companion removal, exact call-site and vector-field evidence. **No original executable bytes are committed.**

| Original method | Source VA | Full size | SHA-256 |
| --- | --- | ---: | --- |
| Animation-overlay length-change handler | `0x240C3500` | 353 | `df9c1ac392cba85a2108dc7ff8e5130d4aaaed33e94a6c64c0aca54957abe309` |
| Previous layer reference-detachment helper | `0x240C04E0` | 111 | `70a12f14cd7271ef260f44845ef1d45ec8fcfee9da034da92c4a84e76c980d6d` |
| Companion vector removal helper | `0x240C06E0` | 149 | `1bef6acc6412e1b6e44b2e59537e5684534b4c3a978d5a992534e1064678890c` |

The source `0x240C3500` is the callback supplied at original 28-byte helper `+0x08` and invoked by `0x24127100`; it is **not** the 65B `0x240C0780` array-preparation callback from Phase1787.

## Original control-flow recovery

Given old overlay count `old = *(parent+0x7B0)` and requested new count from the network receive wrapper:

1. **Equal count:** source exits without running the detach/rebuild sequence.
2. **Different count:** when `old > 0`, it traverses every previous 32B overlay entry (base `parent+0x7A4`) and calls `0x240C04E0` to detach old animation references. That helper also reads a different registered-animation collection at `parent+0x788` and its count at `parent+0x794`.
3. **Growing (`new > old`):** original `0x240C07D0` inserts `new-old` 32B overlay records at prior overlay count; original `0x240C2890` adds matching **68B companion records**, located at `parent+0x7B8`.
4. **Shrinking (`new < old`):** native overlay logic decrements logical overlay count by `old-new` and calls `0x240C06E0` to remove matching entries from the companion vector.
5. **Nonzero new count:** source reinitializes all **new** overlay entries using `0x24061220`, multiple virtual animation calls, and `0x240C88E0`. These side effects remain opaque.

**Independent companion count:** the original growth path reads the companion insertion position from `parent+0x7C4`, *not* from old overlay count `parent+0x7B0`. The two vectors can therefore have independent count fields. The new model accepts the previous companion count separately; it never silently sets this index to old overlay count.

Original element geometry is **32B overlay**, **68B companion**, and **12B registered-animation records**. Source helper calls and original string/data pointers remain inert labels in the public model.

## Host-only C++ plan

`include/sin_compat/original_client_overlay_length_transition_phase1788.hpp` models this as a strictly ordered list of **non-executable** operation records. It distinguishes `DetachPreviousLayer`, `InsertOverlayItems`, `InsertCompanionItems`, `RemoveOverlayItems`, `RemoveCompanionItems` and `RebuildLayer`. The original game methods and virtual calls are **never executed or represented as a working replacement ABI**.

`tests/test_original_client_overlay_length_transition_phase1788.cpp` validates all **256** old/new combinations in the original 0..15 layer range, equal-count no-ops, growth/shrink ordering, a deliberately different previous companion count (9 vs 2), and transactional rejection of out-of-range counts.

Phase1784's **actual 191-class / 227 host-table / 1,818-RecvProp** graph test now exercises source-derived sample count-transition plans alongside the authenticated Phase1785 28B helper, Phase1786 four raw dispatch frames and Phase1787 bounded array-preparation model.

Dedicated GCC, Clang, sanitizer and Win32 MSVC CI added.

**Verified locally:** optimized GCC, Clang ASan/UBSan, and original-binary auditor passed. GitHub exact-commit Linux/Windows CI remains unverified until complete.

## Still outside reconstructed execution

The 353B length handler's gameplay-specific state mutation, original animation objects, native allocation and destruction, indirect virtual calls, network decoder, entire 2006 RecvTable ownership and `VClient011.slot5` publication are **not implemented**. This phase only establishes the source ordering and defensive host test obligations. No real Windows game boot, Android native startup or Quest 3 VR execution is claimed.

### Reproduce

Public:
```sh
python3 research/tools/audit_sin_original_overlay_length_transition_phase1788.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_overlay_length_transition_phase1788.cpp -o /tmp/sin-phase1788
/tmp/sin-phase1788
```
Private original PE32:
```sh
python3 research/tools/audit_sin_original_overlay_length_transition_phase1788.py --client /private/client.dll
```
