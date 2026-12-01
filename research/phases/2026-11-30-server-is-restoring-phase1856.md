# Phase1856: independently compiled server IsRestoring virtual method, original x86 ABI

## Verified owner baseline

The latest **original commercial-game owner-tested** SiN Episodes Windows build is Phase1855 PR #1872, SHA `6562969cf4bb916a779d95d5a37b652e8cbbcd3f`. The owner ran it on November 30, 2026 at 20:23:37–20:27:32 local, game PID **7892**, and reported **successful gameplay with no visible crashes**. Same-PID SHA-authenticated native witnesses confirmed both original client/server Init TRUE, independently compiled **191 client and 164 server class-list nodes returned** to the actual Source engine (with borrowed original network tables and entity creators), and 164 original server ClassIDs mirrored. All previously observed private Source Recv/Send property descriptors and names were copied again: 939+858 class roots; 696+681 first-hop auxiliary children; **145+144 second-hop children in 4+4 distinct validated tables**, and **2 extra server second-hop array candidates**. Total 3,463 private property record clones, plus 13 separate copied server array descriptor candidates. **No runtime Source network property graph, serialization callbacks, entity constructors or game logic has been independently substituted by this work.**

The project owner's previously inaccessible original `server.dll` and `client.dll` are now available privately via authenticated Drive SE1/bin, and their **whole-file SHA-256** exactly matches the existing 2006 retail SHA-pinning constants in `pc/windows_x86_proxy/src/init_witness_phase1828.c`. **Do not commit either retail DLL, original executable bytes, disassembly or source code snippets to public GitHub or hosted CI.**

## Actual executable semantic recovery

Independent local inspection of the private, SHA-pinned original **2006 Intel x86 PE32 `server.dll`** confirms the original **31-method ServerGameDLL003 vtable slot24**, interpreted as `IServerGameDLL::IsRestoring()`, executes a single **unconditional byte read from the module's mutable BSS save/restoration state** and returns it in x86 **AL**, with ordinary zero-argument `thiscall` return. There is **no original game method call, object dereference, loop, branching or write** in that method. This is NOT a hardcoded `false`: if Source's restore flag changes after Init, the return value must change immediately. The exact original source entry **RVA `0x1E7B50`** and source state-byte **RVA `0x5721F5`** are verified against the owner's entire SHA-authenticated original binary. They are relocation-independent PE section offsets, not runtime leaked pointers or original executable byte dumps.

Phase1856 independently implements this method in `pc/windows_x86_proxy/src/init_witness_phase1828.c` as a native `unsigned char __fastcall` thunk (ignores ECX self and EDX, no stack args/cleanup). It reads `volatile unsigned char` from the exact relocated live BSS byte **on every invocation** and returns the raw 8-bit value, without canonicalizing nonzero state to `1`. The dynamic live Source state is still **borrowed**; the **executable method body** is independently compiled. The user may observe original state transitions during save/load.

Installation is separate and **default OFF**. When `SIN_PC_RECOMPILE_SERVER_IS_RESTORING=1`, after the existing SHA/complete-vtable/Init witness install, `factory_proxy.c` calls `sin_phase1856_enable_server_is_restoring`. That function:
1. Rejects any non-server role, missing original `HMODULE`, incomplete or absent SHA-pin authentication, or mismatched relocated original Init entry.
2. Verifies the **exact original slot24 pointer** still occupies the original server vtable and the source byte is readable.
3. Requires the currently installed singleton to point to **our own shadow vtable**, not to an unrelated framework's vtable; atomically swaps **only** the shadow table's slot24 pointer. It does **NOT modify original original DLL code, original vtable, original BSS byte, game assets or any other method**.
4. Logs bounded numeric `server-slot24-recompiled-armed` / `server-slot24-recompiled-unavailable` and a single `server-slot24-recompiled-called` per loaded proxy. The owner runner emits `ORIGINAL_SERVER_IS_RESTORING_RECOMPILED_OBSERVED` only if original-game Source actually invoked the independently compiled replacement. Merely installing the slot is NOT proof it was used.
5. The established reversible unload restores the original singleton vptr. Original Source save/load/restore and gameplay logic continues to operate.

## Synthetic native ABI and safety tests

The original-free `test_native_init_witness_phase1828.c` CI fixture creates an independent fake 31-slot server vtable and a mutable fake source byte. It verifies:
- Wrong slot24 or unreadable source-byte address rejects **before** modifying the fake singleton.
- Synthetic host cannot call the production SHA-gated enable operation.
- Exactly slot0 (Init witness) and slot24 (new method) differ from original fake table after install, and all other slots remain unchanged.
- True native x86 `thiscall` caller receives dynamic return values **0 → 1 → 7 → 0** without any call to the fabricated original method. The `7` check proves the independently compiled method does not invent boolean normalization.
- No repeated trace log flooding; last-frame method returns current state.
- Reversible unload restores original singleton vptr, slot24 original synthetic callback, and original table memory unchanged.

The same portable production branch preserves all existing x86 Source fake-init, exact slot5/9/10/29 native implementations, 3,463 private prop records and default-disabled fallback. `research/tools/audit_sin_server_is_restoring_phase1856.py` enforces runtime byte/slot/source gates, no original table writes, native synthetic x86 tests, owner opt-in environment restoration and trace taxonomy in Windows/Linux CI.

## Honest limits and next steps

The original-game test of **Phase1856 is not yet performed**. Once all six CI suites pass, prepare a reversible Windows source-built PE32/i386 owner kit, using the same staged restore guarantees and exact source SHA guard. Owner should run save/load during a normal disposable game session to see whether Source invokes slot24 and check that gameplay is unaffected.

Even a confirmed original-game invocation only verifies **one additional independently compiled server function**. Full recompiled native Windows DLLs without retail binaries will additionally need independent game Init, gameplay/entity creation, AI/weapon/movement behavior, active Send/Recv table graphs, serializers and callback ABI parity; Android/Quest 3 will then require platform adaptation beyond these Windows-source shims.


## Owner wrapper follow-up (2026-12-01)

The actual lower-level owner runner already supports the Phase1856
opt-in. The higher-level reversible hybrid wrapper previously omitted
it, so that entrypoint could not request the existing test. This change
adds the same explicit switch and forwards it only when requested;
requires InitWitness before staging; keeps every other option and
default unchanged. Mock-launch tests check positive forwarding, default
off, no unrelated options and refusal before staging without InitWitness.
The source audit checks the wrapper guards/order. No native production
method or original byte was changed. A focused original-free owner CI
run is required for this staging branch before distributing an owner kit.
The real game invocation and state ownership remain unproven. Do not
test on an unbacked-up retail installation. Keep original-state borrowing
explicit and use the existing reversible disposable-copy procedure.
