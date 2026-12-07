# Whole-module binary discovery, 2026-12-07

Original PE32 x86 inputs from the owner's Drive (do not commit the binaries):
- server.dll: 6049792 bytes, SHA-256 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650, base 0x22000000.
- client.dll: 3592192 bytes, SHA-256 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d, base 0x24000000.

Local GNU objdump linear sweep of executable sections (including zeroes), PE32 HIGHLOW relocation parsing and MSVC RTTI complete-object-locator scan. Require relocated type descriptor and class hierarchy pointers, signature zero, plausible base count, first base descriptor pointing to the same type; enumerate consecutive relocated code pointers after the locator. Candidate entry union: PE entry, exports, RTTI slots, relocated non-code pointers into executable sections, direct calls in linear disassembly, aligned addresses after at least two INT3 padding bytes. Evidence sets overlap and are heuristic, not exhaustive function counts.

| Metric | Server | Client |
|---|---:|---:|
| Executable virtual bytes | 3997978 | 2576314 |
| Linear instruction rows | 1427877 | 949849 |
| HIGHLOW relocations | 268435 | 143620 |
| Internal direct call sites | 61913 | 36845 |
| RTTI candidate virtual tables | 1750 | 1428 |
| Distinct RTTI type names | 1485 | 797 |
| Consecutive candidate vtable slots | 123162 | 61653 |
| Distinct vtable code targets | 8664 | 5919 |
| Unique candidate entry addresses | 37156 | 25587 |
| Candidates at linear decode boundaries | 37141 | 25569 |

CreateInterface: server 0x221fb5f0; client 0x24164180. Server additionally exports four grenade Detonate methods.

Primary vtable comparison:
- Client C_BaseHLCombatWeapon 0x242b13ac, 301 slots. Magnum 0x242c4654, ScatterGun 0x242c2ff4, AssaultRifle 0x242c56c4 each match 297/301; differing aligned indices 0,14,15,16.
- Server CBaseHLCombatWeapon 0x22459194, 316 slots. Magnum 0x2247875c matches 301/316; differing indices 0,10,11,12,13,26,102,216,227,234,235,288,289,296,304.
- Server ScatterGun 0x2247a1e4 matches 298/316; differing indices 0,10,11,12,13,26,209,216,226,227,234,235,236,237,288,289,296,304.
- Server AssaultRifle 0x224776ac: 319 consecutive pointers, 291 matching the first 316 aligned indices. Slot correspondence requires further validation.

No source recovery completeness percentage follows from these numbers. Linear sweep can decode inline data and misalign instructions; candidate entries can include labels, jump targets, or other nonfunctions. RTTI boundaries can overrun into adjacent relocated code pointers. There are also functions without any of the chosen evidence. Identical vtable targets establish shared retail implementations, not SDK source compatibility.

The raw disassembly and CSV inventories were generated locally and delivered privately, not checked into Git. The next pass uses Ghidra auto-analysis, then ExportAllSinFunctions.java on each input. Example (adjust paths for local Ghidra):

    analyzeHeadless /path/to/project SinFull -import /path/to/server.dll -scriptPath /path/to/repo/research/full_dll -postScript ExportAllSinFunctions.java /path/to/output
    analyzeHeadless /path/to/project SinFull -import /path/to/client.dll -scriptPath /path/to/repo/research/full_dll -postScript ExportAllSinFunctions.java /path/to/output

The script records all discovered internal function addresses, names, thunk flags, body sizes, and successful/failed decompilation status. Reconcile its ledger against candidate evidence, recover missing functions with reviewed boundaries, classify inherited vs custom code, and retry failed functions. Ghidra is not installed and network access is unavailable in the analysis container; the script has not been run or compiled against Ghidra yet. No new recovered C code or engine gameplay execution is claimed here.
