# Indexed decompilation checkpoint, 2026-12-07

Original SHA-256 values reverified. Resumed both saved Ghidra 11.4.3 projects.
Read-only audit of all 24,280 previously unexamined heuristic candidates:
server 13,919, client 10,361. Automatic padding-aligned seed pass excluded
known entries, data, function interiors and jump-only entries.
Server 13,858 attempted: 13,857 normal C exports, one inside function.
Client 10,336 attempted: 10,335 normal C exports and one decompiler failure.

A full refreshed export included all then-discovered functions. Address range
reconciliation showed 37 unmapped candidate addresses: 23 client and 14 server.
36 were executable routines incorrectly defined as data. Each was bounded using
original disassembly, a terminal ret and following INT3 padding, then repaired
with guards against overlapping existing functions, instructions, or data units
spanning a reviewed range. All 36 exported successfully. The remaining server
address 0x2215c910 is a constructor reached by a tail jump from 0x2215d42f,
and was seeded/exported separately. Targeted re-export of all 37 was successful.

| Metric | Server | Client |
|---|---:|---:|
| Final function entries | 37608 | 25911 |
| Normal C-like exports | 37607 | 25909 |
| Normal C failures, assembly retained | 1 | 2 |
| Original heuristic addresses | 37156 | 25587 |
| Candidate addresses at successful entries | 37083 | 25543 |
| Candidate addresses at failed entries | 1 | 2 |
| Candidates inside existing function bodies | 72 | 42 |
| Unmapped original candidate addresses | 0 | 0 |
| Distinct RTTI targets | 8664 | 5919 |
| RTTI targets at successful entries | 8657 | 5915 |
| RTTI targets at failed entries | 0 | 1 |
| RTTI targets inside a function | 7 | 3 |
| Union of inferred function body bytes | 3606430 | 2316121 |
| Functions not in original candidate set | 524 | 366 |

Combined: 63,519 entries, 63,516 normal C exports, three failures.
Every original candidate address resolves to an entry or a containing function.
Code markers, addresses, completion totals, fallback status, and body range
lengths were validated. Normalization fallback did not recover the three
failures. C output contains warning markers (server 6892, client 4510);
raw exports are not compilable or verified semantically. Final C files use the
refreshed full export before the last 37 repairs plus a targeted delta export.
Existing pseudocode may change after these repairs; re-export if needed.
Candidate coverage is not proof every actual function has been discovered.
Interior addresses are not independent exports.

Private deliverables (ZIP integrity checks passed):
- sin_dll_decompilation_indexed_20261207.zip, SHA-256 ef5c601b0aedad2899211f492b1edc5effef13d5b955a341b742d18f460a3d85. Includes C, failure assembly, indexed function body ranges and code byte offsets, class-slot index, audit ledgers, scripts and analysis notes.
- sin_ghidra_projects_enriched_20261207.zip, SHA-256 e003d477517946573207078efdca25b4c706cafd154f2038c32fb5c5d17c6c97. Closed databases containing original binary data, keep private.

No original DLLs or raw pseudocode committed. Main remains untouched.
No replacement module, SDK, gameplay or Android execution tested.
