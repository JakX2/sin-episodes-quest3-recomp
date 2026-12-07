# Native interface registry reference, 2026-12-07

Previous retail RNG CI run 47772747821 completed successfully on x86-64
GCC, x86-64 Clang and ARM64 GCC.

## Original lookup contract

Rehashed all six original modules. Resolved CreateInterface using the PE32
export directory. Each 114-byte function ends with RET; the registry-head
operand at byte offset 5 has an IMAGE_REL_BASED_HIGHLOW relocation.
Masking exactly those four bytes yields identical SHA-256:
73f7148361c59a22a203920e1cfb5c8d635382548c53a1855c6bbca72dd84fe2.

| Module | CreateInterface VA | Registry head VA |
|---|---|---|
| server.dll | 0x221fb5f0 | 0x22573c5c |
| client.dll | 0x24164180 | 0x24369378 |
| engine.dll | 0x200cc100 | 0x203e4370 |
| FileSystem_Steam.dll | 0x1000e160 | 0x1001f60c |
| MaterialSystem.dll | 0x100236b0 | 0x1006fd90 |
| SoundEmitterSystem.dll | 0x2c001230 | 0x2c01cc40 |

Reviewed original server/client registration constructors and lookup body:
new registration prepends the linked-list node, name comparison is exact
and case-sensitive, no match writes 1 if status supplied and returns null,
match writes 0 before calling the registered factory, returns its result
without a separate null-result check. The independent Python audit
native_interfaces/audit_registry.py ran locally with all six hashes,
exports, relocations and normalized body matches verified (exit 0).

## Native reference implementation

native_interfaces/registry.hpp implements the observed lookup contract
using a read-only native registration vector, reverse traversal, owned
names and host-supplied factories. This is a semantic reconstruction, not
an ABI-compatible replacement DLL. No retail address is called. Null
input rejection, invalid-registration validation and explicit ordered
multi-provider routing are new host policies. Router stops at the first
registered name even if that factory returns null; original cross-module
chain order is NOT established. Router borrows registries, factories
control object ownership and lifetime, and concurrent callback safety
is the host's responsibility. No version substitution is performed.

native_interfaces/test_registry.cpp covers 12 scenario groups, including
duplicate names, status-before-call, registered null, exact version/case,
provider order, explicit aliases, missing entries, malformed registrations
and native value-level VEngineRandom001 integration. 2,000 shared RNG draw
comparisons run through the provider. CI run 47773354606 completed all
three jobs successfully under GCC/Clang x86-64 and GCC ARM64 with UBSan.

No original DLLs or machine-code excerpts committed. New reference files
remain isolated under research/full_dll; no root CMake or active game
module changes. Gameplay pseudocode total unchanged at 63,565. No live
engine initialization, real retail differential execution, or Android
device test. Main unchanged.

Next: recover the original engine's cross-module factory dispatch order
and map game-event manager method signatures; connect typed providers to
the native registry only when their contracts have been validated.
