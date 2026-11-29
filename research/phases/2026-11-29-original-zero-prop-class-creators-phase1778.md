# Phase 1778: two original zero-property ClientClass creator bodies

## First playable-networking boundary and source provenance

The original 2006 PE32 `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, is the unchanged user-owned original. No commercial executable bytes enter this repository or public CI.

Prior Phase1696 and 1698 source inventories record exactly **two of the 191 class-attached RecvTables with zero declared RecvProps**: `CBaseTempEntity` and `CGameRulesProxy`. They are ordinary *entity creator* entries, not the 42 temporary-event callbacks. Their original full source creator functions are distinct, with verified original SHA and complete INT3 function boundaries:

| Network class | Creator VA | Original bytes | Whole SHA-256 | Original allocation |
| --- | --- | ---: | --- | --- |
| `CBaseTempEntity` | `0x24053DC0` | **82** | `5dbce3a6852f0b166bf734c76a594ff6f08644c2765e201e1431ab58bbe66ed7` | 16 bytes |
| `CGameRulesProxy` | `0x2413CFD0` | **92** | `a39a6bdc570805019e3de092708c06c99a3b8cd5a40cd87d992422f5f7b4648b` | `0x480` bytes |

### Source behavior for `CBaseTempEntity`

- Calls native allocator at `0x2416FCF0`, requesting **16 bytes**. Failure returns null.
- Writes authentic original vtable labels `0x24276394` at object +0 and `0x24276338` at +4.
- Reads the previous global list head at `0x24323108`; writes it into the new object at **+8**.
- Publishes the new pointer to the same global, writes zero to +0x0C, then calls the first vtable's original **+0x30** virtual method.
- Returns the **+4 subobject pointer**, not the allocation base.
- The creator is associated with its source ClientClass descriptor at `0x242F490C` and an authentic **zero-property** RecvTable.

### Source behavior for `CGameRulesProxy`

- Calls native allocator `0x240C4FF0` requesting **0x480 bytes**, then the original `CBaseEntity` constructor at `0x240CCE30`. A null allocation returns zero.
- Writes four original vtable labels at offsets 0, 4, 8 and 12: `0x2429A9F4`, `0x2429A98C`, `0x2429A958`, `0x2429A940`.
- Publishes its allocation pointer to original singleton global **`0x24361FB0`**, invokes source first-vtable **+0x94** virtual callback, and returns **+8** subobject.
- Class descriptor address is `0x2436206C` with a zero-property RecvTable. A class named “Proxy” is still not an excuse to substitute a generic null creator: allocation and initialization are real native behavior.

Both exact native CALL edges and the listed vtable/global/offset instructions were checked against the unchanged original 2006 PE32 client bytes. The independent Python auditor `research/tools/audit_sin_original_client_zero_prop_creators_phase1778.py` combines these whole-source-body fingerprints with Phase1696’s original class/RecvTable verification. Its owner-original check reads only the user-owned binary; public `--self-test` tests invented CALL encodings and SHA refusal.

## Host model and tests

`include/sin_compat/original_client_zero_prop_creators_phase1778.hpp` implements a strictly bounded, inert 32-bit-source-label C++17 model of the two creator shapes. The model captures original allocation sizes, vtable identity labels, prepend vs singleton publication, virtual-call byte offsets, subobject offsets, ordered observable side effects and allocation-failure refusal.

`tests/test_original_client_zero_prop_creators_phase1778.cpp` uses callbacks to assert the owner global was **published before** the source virtual dispatch, checks two successive temporary-entity prepends, two singleton overwrites, exact word layouts, failure state preservation and distinct +4/+8 returns. It uses no original Win32 function bytes or host memory reinterpretation.

The C++ model **does not execute** the original allocator, `CBaseEntity` constructor, virtual methods or two opaque creator argument semantics. It only records the source-authenticated order. The original CGameRulesProxy 0x480-byte object contains additional initialization we have not reconstructed.

## Gate to engine integration

Even a zero-property RecvTable is not a generally safe substitute for a retail ClientClass. The real 2006 engine still expects **191** registered class nodes, correct original 32-bit ABIs, 149 ordinary and 42 event creators, native RecvProps, dynamic nested tables, networking class ID assignment and engine-owned object lifetimes. No partial class-list publication or null fake factories are enabled.

**Retail `VClient011.slot5` and game-facing `ClientClass.recvTable` remain disabled. Not playable; Android/Quest 3 not booting.**

## Reproduction

Public original-free:
- `python3 research/tools/audit_sin_original_client_zero_prop_creators_phase1778.py --self-test`
- `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_zero_prop_creators_phase1778.cpp -o /tmp/sin-phase1778 && /tmp/sin-phase1778`

Owner-original read-only:
- `python3 research/tools/audit_sin_original_client_zero_prop_creators_phase1778.py --client /private/client.dll`

Next: prove **actual native object ownership and callback calling conventions** for this small creator pair before attempting to execute even one in a disposable Windows engine fixture.
