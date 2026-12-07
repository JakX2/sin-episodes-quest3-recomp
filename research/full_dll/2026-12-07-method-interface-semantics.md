# Method and interface semantics checkpoint, 2026-12-07

Both original PE32 hashes verified. Reused the indexed function-body ledger, RTTI hierarchy and semantic network-property maps. No new decompiler exports or changes to the Ghidra databases in this pass.

## Remaining interface bindings resolved

The original factory returns an immediate address. A static initializer loads the complete object address into ECX and calls a constructor. Its relocated vptr store identifies the concrete class and exact subobject offset, corroborated by the RTTI complete-object locator.

| Interface | Constructor | Complete class | Returned subobject offset | Vtable |
|---|---|---|---:|---|
| HLTVDirector001 | 0x222625e0 | CHLTVDirector | 0x8 | 0x22453da0 |
| VClientEntityList003 | 0x24108190 | CClientEntityList | 0x10014 | 0x24297390 |
| ClientLeafSystem001 | 0x2410c790 | CClientLeafSystem | 0x0 | 0x2429756c |
| VClientPrediction001 | 0x24195a10 | CPrediction | 0x0 | 0x242a363c |

All 10 server and 55 client static interface factory registrations now have concrete RTTI class bindings. These are retail x86 offsets, not native port layout specifications.

## Small routine semantics

Exact whole-body x86 opcode patterns, checked against original PE bytes and contiguous Ghidra function ranges:

| Operation | Server | Client |
|---|---:|---:|
| Return raw EAX immediate or zero | 1919 | 1057 |
| Load 32-bit field to EAX | 1228 | 947 |
| Bare return (return type unknown) | 754 | 613 |
| Return ECX/this | 382 | 158 |
| Return address of field | 95 | 90 |
| Load AL field | 185 | 88 |
| Adjust ECX then tail jump | 127 | 156 |
| Load x87 float | 235 | 136 |
| Store 32-bit stack argument | 217 | 185 |
| Sign-extended field read | 1 | 1 |
| Zero-extended field read | 34 | 26 |
| Total | 5177 | 3457 |

8634 classified routines, 2977 of which appear in RTTI candidate virtual tables. This identifies machine semantics, not original method names or verified source signatures. Constant words can include relocated addresses. Bare returns do not establish void return types. Function boundaries remain inferred.

## Network and method correspondence

739 uniquely named (table, property) pairs across the modules, 672 at equal table indices and 207 at equal offset arguments. Offset equality does not imply matching types or object layouts. Candidate named-field associations require exact primary-slot membership, a lexical class/table association along nonvirtual zero-offset inheritance paths, and an unambiguous offset/width match; 10 server and 13 client unique routine addresses qualify. Seven distinct cross-module address pairs qualify under normalized class names, field names, operation and width. These are hypotheses, not SDK source matches.

Examples (server/client):
- Primary ammo type field read: 0x22172df0 / 0x24091d30
- Secondary ammo type field read: 0x22172e00 / 0x24091d40
- Weapon idle time field read: 0x222ac8f0 / 0x240918e0
- Grenade damage field read: 0x222b1f40 / 0x240987b0
- Grenade radius field read: 0x222b1f50 / 0x240987c0
- Team number field read: 0x221f95b0 / 0x240f6f90
- Team score field read: 0x221f95d0 / 0x240f6fb0

Private archive contains both reproducible Python scripts, exact-byte operation inventories, candidate member associations, paired network properties and updated interface maps. No raw pseudocode or original DLLs added to public Git. No SDK source comparison, engine load, gameplay test or newly compiled replacement DLL claimed.
