# Phase1811: source-authenticated server Init tail after emitter gate

## Scope and source provenance

This phase deliberately changes emphasis from synthetic ABI smoke
to **original server.dll decompilation evidence**. Phases 1808–1809
proved the first 16 required server engine/filesystem interface
factory queries and native VSoundEmitter001 virtual slot0 gate.
Phase1809's synthetic Win32 DLLs ALWAYS returned failure after this
gate, because the rest of original 2006 PE32 server startup
remained unimplemented.

The original owner-held server.dll entire file is
SHA256 568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650.
Its complete ServerGameDLL003 Init function begins at original
VA 0x221E7640, has exactly 875 native x86 bytes, and hashes
to abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680.

This phase uses direct original disassembly and full-function hash
validation. It does NOT invoke retail code or skip unknown startup
operations while pretending the original game has booted.

## Authenticated post-emitter original source sequence

Original server executes VSoundEmitter001 virtual[0] at 0x221E77E6,
then tests AL and aborts to original failure at 0x221E79A1 if false.
After a true return, the remaining original Init has the following
source-authenticated, SELECTIVE ordered boundaries:

| Original source address | Behavior | Engineering certainty |
| --- | --- | --- |
| 0x221E780A | Store fourth Init argument to global 0x22572190 | Source-exact |
| 0x221E7810 | Direct internal call to 0x2226DCC0 | Target proven, side effects unknown |
| 0x221E782A | Direct internal call to 0x22263C30 | Target proven, side effects unknown |
| 0x221E783F | Call game-event manager virtual slot+0x04 with resource/gameevents.res | Slot, one string arg and literal proven |
| 0x221E7842 | Direct internal call to 0x221E6450 | Target proven; downstream side effects not fully modeled |
| 0x221E784C | Call 0x2225BC00 with literal sv_cheats | Required nonnull lookup result |
| 0x221E7861–0x221E7914 | Multiple subsystem native calls, provider registrations and other virtual calls | Full behavior NOT reconstructed |
| 0x221E7924 | Call same game-event manager virtual+0x04 with resource/ModEvents.res | Slot, one string arg and literal proven |
| 0x221E7927 | Direct call 0x221F5700 | AL false aborts to shared failure |
| 0x221E7930 | Direct call 0x221AD8A0 | AL false aborts |
| 0x221E7939 | Direct call 0x22149B60 | AL false aborts |
| 0x221E7942 | Optional engine factory query VDebugOverlay003 | Store EAX to global 0x225721CC with no immediate null abort |
| 0x221E7955–0x221E7978 | Further opaque allocation/registration and virtual calls | Not reconstructed |
| 0x221E7978 | One original successful exit | AL=1, RET 16 |
| 0x221E7997 | Second original successful exit | AL=1, RET 16 |
| 0x221E79A1 | Shared original startup failure | AL=0, RET 16 |

The two resource paths come directly from original .rdata string
literals at 0x224428F0 and 0x224428CC. Both event-resource
calls use the SAME earlier Phase658 GAMEEVENTSMANAGER002 factory
pointer stored at original source global 0x225721C4, and both
have a single string argument. Their returned values are NOT
immediately tested for Init failure in the original callsite.

The exact sv_cheats literal is at 0x224428E4, and the original
0x2225BC00 lookup wrapper reads an internal registry/list. Its
returned pointer is stored in global 0x22575E68 before the
source code tests it and branches to 0x221E79A1 on null. The
lookup is required at this stage. This does not by itself
prove that the lookup registers or creates the console
variable in an empty engine process.

The THREE additional late original startup gates at
0x221E7927, 0x221E7930 and 0x221E7939 each perform a direct
relative CALL, TEST AL and conditional branch to the shared
original failure exit when AL is zero. Their target function
addresses are authenticated but their complete side effects
are NOT yet reconstructed by this phase.

The VDebugOverlay003 query at 0x221E7942 is late and optional
at this exact callsite: it writes EAX to 0x225721CC and does
not immediately fail if null. This must not be conflated
with the mandatory EARLY client-side VDebugOverlay003
factory query, which happens in a different game DLL.

## Machine-verifiable artifact and regression

The structured source research catalog is at:

    research/catalog/original_server_init_tail_boundaries_phase1811.json

It intentionally includes unknown-code regions as explicit
UNIMPLEMENTED boundaries; it is a SELECTIVE source control-flow
map, not a fully sequenced replacement ServerGameDLL003::Init.

The owner-private read-only Python auditor:
- Verifies original whole server.dll SHA256 and complete 875-byte
  original Init function SHA256 before any source interpretation.
- Resolves original direct x86 CALL rel32 targets for three
  opaque helpers, the sv_cheats wrapper and three later BOOL gates.
- Checks exact original gameevents.res, ModEvents.res, sv_cheats
  and VDebugOverlay003 literal locations, event-manager virtual+4
  call instructions, correct required branch targets, and original
  success/failure RET16 exits.
- Checks deferred server globalvars store after emitter gate,
  required sv_cheats nonnull lookup, both event-resource calls
  and optional late VDebugOverlay003.
- Checks manifest ordering and rejects invented counterfeit PE
  images in hosted public CI.

GitHub Actions runs the fake-original source-audit self-test
and inherited Phase658/1809/1810 original-free source regressions.
A native MSVC Win32 job reruns the previous fully synthetic
Phase1810 client test to check that this new research did not
break existing native code. No new server Init tail code is
compiled and no original game DLL is run in CI.

### Reproduce private source audit

    python3 research/tools/audit_sin_original_server_init_tail_phase1811.py --self-test
    python3 research/tools/audit_sin_original_server_init_tail_phase1811.py --server /private/server.dll

## Priority of genuine remaining boot work

Before a non-forwarding original engine DLL startup attempt:
1. Reconstruct the two original server bootstrap helper calls at
   0x2226DCC0 and 0x22263C30, including arguments and side effects.
2. Model the original GAMEEVENTSMANAGER002 virtual+0x04
   resource registrations and required sv_cheats name lookup,
   with genuine engine-hosted provider objects and failure cases.
3. Reconstruct source registration helpers between those
   resource calls and identify the three later BOOL-returning
   startup gates with actual original function dependencies.
4. Only then complete original server Init/shutdown and
   counterpart client Init after the material hardware gate;
   test their interface implementations under a controlled
   original game runtime, not by inserting synthetic stubs.

Neither Phase1811 nor the earlier native smoke tests demonstrate
original 2006 game engine loading reconstructed game DLLs,
Windows map/player execution, or Android/Quest 3 startup.
