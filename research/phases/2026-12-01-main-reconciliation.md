# Main reconciliation candidate — 2026-12-01

Verified input: `dc9f0780ac71f593adf551953acc248feea6156f`, cumulative run [46541251258](https://github.com/JakX2/sin-episodes-quest3-recomp/actions/runs/46541251258) all three jobs green.
Main input: `3188451557d4d06e591127099f2da7debaa382fa`. Common ancestor: `86325e8e38c7ce2e898cd9d08c36d9c8bac3aec0`.
Comparison: +7189 research-side commits / +32 main-only commits, 58 main-side
changed paths. Complete path inventory: [main-reconciliation-ledger.json](main-reconciliation-ledger.json).

- 44 absent files copied by their exact existing main Git blobs, all docs,
  tests or research records (no new proprietary inputs).
- 4 identical paths left untouched.
- 10 divergent paths explicitly reconciled: newer Ghidra runner and workflow
  retained, main's WebXR check restored in the newer CI, historical research
  and maintainer notes incorporated, comparator handles absent catalog without
  assigning method credit; malformed data and directories still fail.
- New Q0 feasibility decision, current status, and cumulative CI branch trigger.
- Both parent histories retained; no force-push, no main modification.

The branch is a **candidate**. Run the existing cumulative Windows/portable/
source-integrity jobs, root C++/research CI and source-only Ghidra tests.
No current candidate results are claimed at creation. This integration
removes history divergence relative to the pinned main parent only; future
main commits need another comparison. Owner-original W1/W2 remain open,
Q0 remains blocked. The 44 imported records retain their original main
provenance and are not newly binary-verified by this merge.
