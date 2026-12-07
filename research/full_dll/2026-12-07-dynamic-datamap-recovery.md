# Dynamic datamap recovery checkpoint, 2026-12-07

Both gameplay DLL SHA-256 digests reverified. Reopened the original indexed
pseudocode and the preceding datamap metadata archive. All previously unnamed
records are zero-filled on disk (server 1523, client 96). Recovered name
assignments and corroborated them against original x86 instructions decoded
by GNU objdump.

| Metric | Server | Client |
|---|---:|---:|
| Previously named records | 3639 | 325 |
| Dynamically initialized names/suffixes | 1523 | 96 |
| Total identified records in known maps | 5162 | 421 |
| Immediate string-pointer stores | 1290 | 96 |
| Local register-store name matches | 4 | 0 |
| Constructed callback suffixes | 229 | 0 |
| Dynamic records with executable handler stores | 488 | 0 |
| Distinct dynamic handler addresses | 484 | 0 |
| Additional distinct handler addresses | 481 | 0 |
| Combined static/dynamic handler addresses | 949 | 0 |
| Combined successful exact-entry pseudocode | 914 | 0 |
| Unmapped handler addresses | 35 | 0 |

The name-construction helper 0x22044e50 copies a class-derived prefix and
appends a supplied suffix, then records the allocated string. All 229
callback suffixes have corroborating push-immediate string arguments, a call
to that helper and a subsequent EAX store to the record name pointer.
Four literal names use local register stores instead of immediate pointer
stores. These are local instruction matches, not global CFG proofs.
Names/suffixes are identified for every record in the known maps, not proof
all possible datamaps were discovered. Numeric expressions are preserved
rather than translating raw field-type codes into guessed modern SDK types.
88 server type expressions are absent in decompiler output.

All 488 dynamic handler pointer assignments were checked against decoded
absolute immediate stores. 35 distinct server handler targets are absent
from indexed function ranges. All are on a linear instruction boundary;
examples include InputIgnoreDangerSounds 0x220320c0, InputAlpha 0x22143710,
InputClearParent 0x22144fc0, InputInspectTargetPhoto 0x22345df0,
InputClearFollowTarget 0x22345400, InputDisableForcePath 0x22363c40.
They are strong targeted recovery candidates, not yet new pseudocode exports.
The complete address seed list and bounded instruction excerpts are in the
private evidence archive.

Reproducible extractor ran independently with exit status 0 and matching
metrics. Private archive sin_dynamic_datamap_recovery_20261207.zip,
SHA-256 9880ad69d7c20781ab6c565f390e4f617df60f08797d1f09a084c49de451fb8a,
ZIP integrity passed. Local toolchain archive in this session is truncated
and cannot be unpacked normally. No new Ghidra export claimed.
Pseudocode count remains 63,530. No gameplay or engine execution.
No original binaries or raw pseudocode published; main unchanged.

Next: restore the verified Ghidra toolchain using smaller artifact chunks,
seed the 35 targets with boundary guards, and audit the original engine
factory vtables.
