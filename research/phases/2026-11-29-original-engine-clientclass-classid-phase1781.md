# Phase 1781: source-authenticated server-order client class-ID matching

## Newly recovered original 2006 PE32 engine behavior

This phase resolves a live engine/client ABI uncertainty from the original **unchanged** SiN Episodes `engine.dll` (SHA-256 `f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81`), without shipping the owner's DLL or any executable original instructions.

The complete original class-info matching function begins at engine VA **`0x20007C30`**, contains **283 bytes**, and ends before an original INT3 padding boundary. Its complete SHA-256 is `eef60794ea5ad69e8b429830b1b2dbcc5de84e375ef9006c8e28e447226a3292`.

The function reads the engine's received server class-info array at **state +0x41E0** and count at **+0x41E4**. Each received record is **16 bytes**. At the original source-code instruction level:

1. It first verifies that the received server table-name pointer at record **+0x08** is nonnull. A missing table-name pointer produces a failure return.
2. It walks the 16-byte server records in incoming network order.
3. For each server class name at **record +0x04**, it gets the client `ClientClass` list (from the installed interface slot 5 or the fallback head global), walks each node's `next` at **+0x10**, and compares the node network name at **+0x08** using original call `0x20268E83`.
4. It writes the resulting matching `ClientClass*` at **server record +0x00**.
5. For a match, it gets the client's native `RecvTable*` at `ClientClass+0x0C`, then the RecvTable name at **+0x0C**, and compares that to the server's SendTable name at **server record +0x08**, through the same original string comparison call.
6. Only on equal table names does the source store the **zero-based incoming SERVER record ordinal** into the matching client's **`ClientClass+0x14`** field (`mov [edx+14h],eax` at `0x20007CEF`).
7. If a server class name has no matching client class, the source logs a warning and continues; it does not invent an ID. If the class names match but the data table names differ, it returns false from the function.

**Consequently, native source client CRT registration order does NOT imply the final network class-ID mapping.** The server's transmitted class sequence is the assignment authority. The actual retail server class ordering still requires a separate server-side audit or authenticated network capture.

## Original case-insensitive comparison fully resolved

Both original engine name comparisons at **`0x20007CB7`** and **`0x20007CDD`** call the same complete **105-byte** comparison wrapper `0x20268E83` (whole SHA-256 `170e53a11554f7c08b97ad49a727a9577942d0d8d8a30790f291b2696206ae5c`). Its no-locale fast path calls the complete **78-byte** ASCII case-folding helper `0x20269380` (whole SHA-256 `9208efe7b20ebf707490aa3334dabf576a42bfabcb93356dfd2505c20dd6d658`). In the configured-locale path, the wrapper maps characters through the locale machinery instead.

This resolves the real original client/server CWorld table spelling difference:

| Original module | Source string | Source VA |
| --- | --- | --- |
| `client.dll` | `DT_World` | `0x242961DC` |
| `server.dll` | `DT_WORLD` | `0x2243D020` |

The source comparison ignores ASCII letter case, so those two strings compare equal. Their case mismatch alone does **not** make World replication incompatible. Preserve the exact original spellings in both game modules rather than normalizing the source strings.

The read-only auditor `research/tools/audit_sin_original_engine_client_class_ids_phase1781.py` checks whole-engine SHA, full function bodies, exact three CALL edges, engine pointer offsets and the original `ClientClass+0x14` assignment. With `--client` and `--server`, it additionally checks both entire game DLL SHAs and both World source strings. Original-free CI validates only invented names, casefold tests and wrong-image identity refusal.

## Host-only implementation and accurate limits

`include/sin_compat/original_engine_client_class_ids_phase1781.hpp` models source **server-record-order** matching over test-owned `HostClientClass` records. It uses safe ASCII-only case-insensitive matching, flags missing server classes instead of asserting success, and refuses mismatched SendTable/RecvTable names.

The model intentionally differs from the original engine in several **host safety** ways:

- Original code can write earlier client IDs before a later table mismatch; the host model stages all IDs and commits only if the entire matching pass is valid.
- Non-ASCII names, duplicate casefolded names, missing name strings and excessive server record counts are rejected rather than relying on native unchecked behavior.
- An unknown server class yields `ok=true` but `complete=false`, because the original warns and skips it.
- Initial class IDs are `-1` for the diagnostic, not a claim about retail `.data` initialization.

`tests/test_original_engine_client_class_ids_phase1781.cpp` uses the real original **191 class names and corresponding native RecvTable names** from the earlier authenticated source manifest and token image. It then deliberately **permutes an invented server network order** to prove class IDs are assigned from that order, not original CRT position, while replacing only the CWorld server name with its actual original spelling `DT_WORLD`. This test does **not** claim to discover the 191 actual server ClassInfo sequence. It tests failure/no-partial-write, unknown server warning, duplicates, disabled networking and original ASCII casefold.

Linux GCC, Clang and ASan/UBSan plus Windows MSVC Win32 tests are separate, original-free CI gates. No original DLLs are committed.

## Remaining real networking dependencies

The exact server class order and matching, source class creator runtime ownership, client RecvProp proxy signatures and lifetime, dynamic overlay RecvTable, actual network bitstreams, and correct global engine initialization must still be reconstructed. Retail `VClient011.slot5` and active `ClientClass.recvTable` remain disabled, and neither playable Windows startup nor Android/Quest 3 execution has been demonstrated here.

### Reproduce

Public original-free:
```sh
python3 research/tools/audit_sin_original_engine_client_class_ids_phase1781.py --self-test
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -UNDEBUG -Iinclude tests/test_original_engine_client_class_ids_phase1781.cpp -o /tmp/sin-phase1781
/tmp/sin-phase1781 research/manifests/original_client_class_catalog_phase1696.tsv
```

Private owner read-only (no uploads to CI):
```sh
python3 research/tools/audit_sin_original_engine_client_class_ids_phase1781.py --engine /private/engine.dll --client /private/client.dll --server /private/server.dll
```
