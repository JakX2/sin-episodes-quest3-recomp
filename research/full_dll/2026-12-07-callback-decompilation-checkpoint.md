# Callback decompilation checkpoint, 2026-12-07

Restored Ghidra 11.4.3 by fetching all 19 existing public toolchain artifact
chunks from run 47728176899. Reassembled distribution (456551841 bytes)
SHA-256 b22a8baebb14339f19903c54363ba7e01781930cc43ab430539aabce0d58547a
matches the pinned checksum. Both original gameplay DLL digests reverified.

Opened the saved semantic server project under Java 21 and ran
SeedSinVirtualFunctions.java against the 35 unmapped datamap callback
addresses from cc72a41. All 35 were created and normally exported,
zero failed, process exit 0 and save succeeded. C address markers exactly
match the seed ledger. Accumulated normal exports: 63565 (server 37642,
client 25923). Existing three failures unchanged. This is a delta export,
not a new consolidated export of both modules.

Joined static and dynamic metadata to the previous successful export ledger
and the 35 new entries. All 949 distinct callback addresses resolve to
successful exact-entry exports. 969 deduplicated evidence rows; 944 addresses
have one class/member association, five have multiple associations. Ran
AnnotateSinCallbacks.java, commit 20f9688, on the saved server project:
949 annotated, zero missing, exit 0, project save succeeded. Preserved
function names and existing comments, added evidence comments with every
alias and marked dynamically constructed callback suffixes. No verified
C++ signatures inferred; shared addresses must not be assigned a single
source identity indiscriminately.

Private ZIP integrity verified:
- sin_callback_recovery_20261207.zip (47993 bytes), SHA-256
  f07bab642fef0a77c0cf7bb9939fe2f7314ddaad54f235cab6778e9f7db3393e
- sin_ghidra_projects_callbacks_20261207.zip (60934399 bytes), SHA-256
  9201d27d8619b66a08a47c852362ee6f6bf4f41f7b5e03b7808945f5ebaa7cba

Next: original engine factory vtable audit, recover datamap field types and
save/restore relationships, and reconstruct selected callbacks in portable
C++ with differential fixtures. No live engine or gameplay tests, no
replacement DLL, no raw retail data published. Main unchanged.
