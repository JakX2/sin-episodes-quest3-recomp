# Magnum shared core extraction candidate (2026-12-01)

Based on Claude's supplied static portability audit of c176a6d. Scope:
secondary attack, CombatAmmo, fractional common-health stage. The audit
did not execute tests. This commit moves those rules into one compiled
`sin_magnum_core` static library used by the independent Windows server
and the portable shared fixture; no text slicing or duplicate rule bodies.
The production wrappers preserve exported ABI and resolve existing map
lifetime/type state. The core accepts references to the SAME caller-owned
output/weapon/ammo guard state. Scattergun/rifle ammo admission and the
Magnum nested impact window must continue to share that state. The opaque
weapon identity is compared only, never dereferenced. The old 2006 PE32
engine binding code remains in the Windows service; the SDK/ARM64 adapter
will not use its offsets or vtable indices. The fixed-service declaration
header remains an internal dependency, not an SDK ABI.

Rules are mechanically moved with host/state references substituted;
common health function body unchanged. No new original semantics,
raw flag 0x800 interpretation, primary attack, or serialization added.
No original bytes used. Use -ffp-contract=off (GCC/Clang) and /fp:precise
(MSVC); cross-target floating-point equivalence still requires oracle traces.
The existing 70-case fixture, shared inventory contract and actual Windows
fixed-service/paired-ammo checks are the regression gate. An NDK ARM64
cross-build of this exact core and fixture is also submitted. Build success
does not establish Android execution, SDK engine loading or gameplay.

Next: validate the extracted core on all submitted jobs; resolve any
historical source-audit references without weakening semantic tests.
Run the original-free ARM64 fixture on an actual Android/Quest process,
record hardware/API/architecture and exact SHA; no engine invocation
claimed. Extract SDK-facing declarations and implement the real 2013 host
only once its header/permission/ABI is established (S0/S2). Preserve
original 2006 callback ordering, shared inventory and numeric results.
Map the unresolved owner flag with evidence rather than by name, and
replace snapshot transport with real SDK SendProp/RecvProp on W2/S2.
The current Windows proxy/oracle is not yet a consumer of this new core;
the independent slot0 server is. Do not equate the two.

The revised SourceVR inquiry asks about Entropy: Zero's native profile
as a possible supported integration precedent, not proof arbitrary mods
are accepted. Q0 remains blocked; maintainer inquiry not sent.
