# Ghidra export results, 2026-12-07

The public Actions toolchain-transfer run completed successfully. The locally verified Ghidra archive was installed, and both authenticated original DLLs were imported and analyzed on Java 21. All six local headless processes exited 0.

| Pass | Server success | Client success |
|---|---:|---:|
| Automatic discovery and export | 14754 | 9675 |
| RTTI target seeding | 5789 | 3934 |
| Direct-call/noncode-relocation target seeding | 3174 | 1934 |
| Total unique successful exports | 23717 | 15543 |

First-pass discovered function counts: server 14755, client 9676; one failure per module. Additional seed candidates: server RTTI 5800, strong 3204; client RTTI 3941, strong 1974. All seed passes completed and their ledgers agree with the function address markers in the C output. No duplicated addresses across passes. Boundary guards skipped existing entries, function interiors and defined data.

The combined address ledger leaves server 13919 and client 10361 heuristic candidate addresses unexamined. None of these have RTTI slot evidence. One client address has direct-call or noncode-relocation evidence but is not on a linear decode boundary. Most remaining addresses are padding-only candidates. They are not confirmed functions, and should not be force-created indiscriminately.

The two initial failures, eight already-entry seed records, and possible earlier pseudocode changes after new function boundaries require follow-up. A final export from enriched projects is recommended before semantic reconstruction. Imported libraries and original PDBs were unavailable; inferred signatures, layouts, and raw pseudocode require validation. These are export success counts, not a percent of original source recovered.

Private deliverables to owner:
- sin_dll_raw_decompilation_20261207.zip (SHA-256 c7743f033a2a768e2e908f52e85b8b5fba87b067d49d04cb0b6bbabd4464b33e): raw C, six pass ledgers, candidate audit, RTTI graph, interface map, scripts.
- sin_ghidra_projects_20261207.zip (SHA-256 3ee93fc4bc5328682a89c29363b016a9cf1e0cf623a1084489d232661ae39c3f): closed enriched Ghidra projects, which contain original binary data and should remain private.

No original binary or raw pseudocode committed. Main unchanged. No gameplay, replacement DLL or Android execution claim.
