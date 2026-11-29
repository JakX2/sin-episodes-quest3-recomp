# Phase 1774: original engine RecvTable indexed registry append

## Owner-original evidence

The unchanged original **2006 SiN Episodes engine.dll** was obtained from the
user's Google Drive and read **locally**, never uploaded to GitHub. Its
SHA-256 is `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`.

Phase1773's earlier source engine recursive function at `0x20085630`
marks RecvTable state flag +0x11 before calling `0x20086930` at
`0x20085662` with the original indexed registry root `0x202FDC48`.

The complete **102-byte** original engine helper at `0x20086930`
has SHA-256 `8e87f3939f7b13cc218bc3ae6d0f8ab43689519fcb58276e359794221a05645e`
and an authenticated ten-byte INT3 boundary. The owner-private read-only
auditor verifies its complete SHA, the caller's source global operand,
both helper direct CALL targets, all original listed x86 instructions and
the original initialized `.data` list descriptor.

The function first invokes **allocator** `0x20087290` and **unlink**
`0x200874D0`, then updates a source-linked record. Their original full
semantics are *not* authenticated in this phase.

## Source-authenticated registry topology

- Backing node stride: **8 bytes**; source index scaled by 8.
- Entry +0: **32-bit RecvTable pointer**.
- Entry +4: **16-bit previous index**.
- Entry +6: **16-bit next index**.
- Header +0x0C: **16-bit head index**.
- Header +0x0E: **16-bit tail index**.
- Header +0x12: **16-bit count**.
- **0xFFFF** is the invalid predecessor/successor sentinel.
- New slot is appended after the old tail, or initializes the head when
  the list was empty. Count is incremented.

The source routine's allocator may reuse indices. The separate host-only
C++17 `HostAppendList` intentionally creates **monotonic test-owned slots**
and forbids null and 0xFFFF indices. Such validation is a **host safety
extension**, not a claim that the source allocation routine had these checks.

## Implementation and tests

`include/sin_compat/original_engine_recvtable_registry_phase1774.hpp`
uses a strictly 8-byte layout and no real engine pointers.
`tests/test_original_engine_recvtable_registry_phase1774.cpp`
verifies insertion, links, head/tail/count transitions, source insertion order,
index limit and rejection of the 65536th slot. It composes with the separately
host-owned Phase1773 engine collector to model 191 direct class tables plus
20 synthetic auxiliary tables, nested-table cycles, processing once per
table and no second registration after source-style processed flag.

The 20 auxiliary test entries are **not a statement about unique runtime
dynamically initialized tables**. Phase1696 separately counted 211 distinct
RecvTable constructors, but original engine invocation ordering and actual
allocator activity are not proven by this synthetic composition.

A dedicated Linux GCC/Clang/ASan/UBSan and Windows MSVC Win32 workflow is
provided. Public synthetic tests never read the owner's commercial DLL.

Owner read-only verification against the actual engine binary succeeded
locally, including full 102-byte SHA and precise source witnesses.
This is **not** a Windows retail module loading or gameplay verification.

## Next necessary boundary

Authenticating `0x20087290` allocator, `0x200874D0` unlink and
the actual engine list lifecycle may support a later faithful model.
Other blockers persist: source RecvProp types/flags/proxies, full network
decoder and factories, class ID assignment, entity ownership and real
engine/client ABI. No use of original x86 pointer literals on Android.

**Retail `VClient011.slot5` and production `ClientClass.recvTable`
remain disabled. Not playable.**

## Reproduction

```sh
python3 research/tools/audit_sin_original_engine_recvtable_registry_phase1774.py --self-test
python3 research/tools/audit_sin_original_engine_recvtable_registry_phase1774.py --engine /private/engine.dll
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_recvtable_registry_phase1774.cpp -o /tmp/sin-phase1774
/tmp/sin-phase1774
```
