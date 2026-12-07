# RTTI hierarchy and local Ghidra bootstrap, 2026-12-07

Both inputs rehashed and matched the original PE32 inventory. A full RTTI hierarchy pass dereferences each complete-object locator's class hierarchy descriptor and base-class array, verifies the flattened preorder subtree lengths, and records the MSVC PMD (mdisp/pdisp/vdisp) and attributes of every base. No parse errors in the inventory's accepted descriptors.

| Metric | server | client |
|---|---:|---:|
| Validated hierarchy descriptors | 1485 | 797 |
| Flattened class/base records | 6339 | 3450 |
| Direct derived/base pairs | 1429 | 762 |
| Comparable unambiguous offset-zero primary tables | 1346 | 676 |
| Aligned slots | 114357 | 48246 |
| Identical aligned pointers | 107560 | 44980 |
| Different aligned pointers | 6797 | 3266 |
| Extra derived-tail candidate slots | 1469 | 1486 |

Only compare a type with one unambiguous offset-zero primary table against a single nonvirtual offset-zero direct base with an unambiguous primary table. Consecutive candidate slots may overrun a true boundary; a changed pointer may be a destructor, thunk, or compiler artifact, not necessarily a gameplay override. Inherited slots must not be interpreted as verified SDK compatibility or a percentage of the DLL recovered. The actual immediate base of server CWeaponAssaultRifle is CHLSelectFireMachineGun (296/319 matching aligned slots), and client C_WeaponAssaultRifle derives directly from C_HLSelectFireMachineGun (297/301).

The Ghidra 11.4.3/Java 21 synthetic PE smoke run 47727949834 passed. Full original-DLL jobs were skipped on the public repository. Workflow 47728176899 packages only the pinned open-source Ghidra distribution for download to a private analysis environment. The downloaded distribution SHA-256 matched b22a8baebb14339f19903c54363ba7e01781930cc43ab430539aabce0d58547a. Both original DLLs can be analyzed locally using the same tested ExportAllSinFunctions.java, without publishing original binaries or raw decompiled code.

Raw hierarchy inventories and the extraction script are delivered separately to the owner. This note does not claim whole-function decompilation completion.
