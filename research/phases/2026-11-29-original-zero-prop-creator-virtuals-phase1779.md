# Phase 1779: original zero-property ClientClass creator virtual targets

## Original 2006 PE32 evidence

Unchanged user-owned `client.dll`, SHA-256 `6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d`, was read locally. Phase1778 already authenticated both original creator functions and their zero-property ClientClass table links. Phase1779 resolves their exact native **vtable destinations** by reading the original PE32 `.rdata` vtable pointers and full original target function bodies.

| Original caller | Vtable address + byte offset | Original target function | Bytes | Complete method SHA-256 |
| --- | --- | --- | ---: | --- |
| `CBaseTempEntity` creator `0x24053DC0` | `0x24276394 + 0x30` | `0x24053B20` | **19** | `69a62dda6701beaa9f76ef59c03da6d6f9791ab66a8d4eccc4bc43b841d23f6b` |
| `CGameRulesProxy` creator `0x2413CFD0` | `0x2429A9F4 + 0x94` | `0x240C8FE0` | **75** | `fc701a745f638b46ebb9bacae97369d2a46545dd9bef4351e500ecc8d20bbe92` |

Both function bodies have original full SHA-256 authentication, exact source vtable pointer matches, complete 5-byte INT3 post-function boundaries, and source instruction-level witnesses. Both return **AL=1** and **RET 8** (callee discards two stack arguments). Native executable bytes are never included in the repository.

## Additional source-confirmed `CBaseTempEntity` behavior

The original 19-byte virtual method is now completely understood as a **second distinct linked-list prepend**:

1. Loads an earlier secondary list head from `0x2432310C`.
2. Stores that prior head at the just-created temporary object **+0x0C**.
3. Publishes the current object to secondary global `0x2432310C`.
4. Returns success, popping two arguments.

This is separate from the original **first prepend** in Phase1778's creator, which writes the previous head from `0x24323108` into object **+0x08**. The creator publishes first head before invoking the virtual callback, which publishes second head afterward. The original object therefore belongs to two distinct source-linked lists; treating its +0x0C slot as always zero would be incorrect.

Phase1779 extends `HostCreatorModel` with `TempSecondaryHead()`, preserves both distinct previous-link chains, and verifies the publication order on successive allocations. The model still owns synthetic in-process records, not the original engine memory.

## Additional source-confirmed `CGameRulesProxy` behavior

The complete **75-byte** virtual method is not a small setter. Its original body:

- Invokes a virtual function on the object's **+4 subobject**.
- Loads a separate original global at `0x242FA738`, then calls `0x241280A0`.
- Calls `0x24119570` using object member base **+0x16C**.
- Calls its first vtable virtual method at byte **+0x44**.
- Calls original helper `0x240C8E90` with the previous virtual return.
- Writes the **first original stack argument to object +0x50**.
- Returns true with `RET 8`.

Three direct and two indirect methods are **not executed or emulated** in the independent host fixture. The Phase1779 model reconstructs the final source-backed +0x50 write only, after an inert simulated `DispatchVirtual` stage. This is diagnostic behavior, **not** evidence that the actual game rules system has initialized.

## Verification and blocking boundary

The read-only original SHA auditor `research/tools/audit_sin_original_client_zero_prop_virtuals_phase1779.py` authenticates the parent creator identities, complete methods, original vtable pointer values, exact branch and direct call targets. Public `--self-test` uses only invented function pointers and wrong-image checks.

The C++17 `tests/test_original_client_zero_prop_virtuals_phase1779.cpp` confirms two separate temp-entity list chains, original publication ordering, both original virtual byte offsets, and GameRules +0x50 argument storage, without invoking source executable code.

The original 2006 engine still requires the other 189 network classes, all true original creator/callback lifetimes, engine-assigned class IDs, the full native RecvTable/proxy ABI and network message decoding. **Retail `VClient011.slot5` and game-facing `ClientClass.recvTable` remain DISABLED; neither Windows playable boot nor Quest 3 execution has been achieved.**

### Reproduction

Public original-free:
- `python3 research/tools/audit_sin_original_client_zero_prop_virtuals_phase1779.py --self-test`
- `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_client_zero_prop_virtuals_phase1779.cpp -o /tmp/sin-phase1779 && /tmp/sin-phase1779`

Owner-original local read-only:
- `python3 research/tools/audit_sin_original_client_zero_prop_virtuals_phase1779.py --client /private/client.dll`
