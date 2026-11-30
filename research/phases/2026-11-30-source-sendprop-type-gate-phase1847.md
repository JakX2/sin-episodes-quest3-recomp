# Phase1847: correct Source SendProp type limit after real-game Phase1846 test

## Owner evidence

2026-11-30 original SiN Episodes Windows gameplay PID 6056, owner transcript started 06:27:45, ended 06:30:05 local. Owner: **"test was successful, no crashes"**. The verified native markers show both independent class lists returned (191 client, 164 server), the engine assigned server IDs 0..163, and our Phase1845 original static class-ID mirror synchronized all 164. The new private shallow client RecvProp image was built completely:

```text
ORIGINAL_CLIENT_OWN_PROP_DESCRIPTORS_CAPTURED: ... descriptors=939 own_property_names=939
```

But the server private SendProp image was rejected:

```text
WARNING: ORIGINAL_SERVER_OWN_PROP_DESCRIPTORS_REJECTED: ... game networking unchanged
```

This rejection was not a gameplay failure; original SendTables, callbacks and networking remained the same in game, and the owner saw no crash. Shutdown-time Windows exit status is not a blocker per owner instruction.

## Narrow debugging hypothesis

Phase1846 `CaptureProp` and `ValidateImage` use the **same type upper bound of 5 for client RecvProp and server SendProp**. The source-authenticated Phase1700 *client* metadata contains native type values only 0..5 across all 1,110 static RecvProps. That does NOT establish the valid *server* enum. In Source, **SendPropType** includes `DPT_DataTable=6` and `DPT_Int64=7`; see public Source SDK headers. Hence Phase1846 could reject the first real server DataTable property even when its memory is valid.

This is a concrete and plausible **candidate reason**, not a proven fault diagnosis because the Phase1846 owner transcript only carried a generic rejection marker, without the original failure status or source ordinal. Other possible causes include a malformed name, unreadable descriptor, or incorrect type/stride assumption.

## Code changes

- Production private `CaptureProp` now allows **types 0..5 for 60B client RecvProp, types 0..7 for 76B server SendProp**, while still requiring all client types to match the complete Phase1700 source prefix of 939 root props.
- `ValidateServer` uses type 0..7 as well. A server type 8+ remains invalid and fails closed. C++ static assertions prevent use of any descriptor stride other than 60B or 76B.
- Failure-only bounded diagnostic fields on the PRIVATE server image: root ordinal 0..163 (164 sentinel unknown), slot 0..127 (128 unknown), and type bucket 0..7 (8 invalid/unknown). No original names, object addresses, pointer bytes, raw DLL memory or property contents are logged.
- Production log emits 3 bounded markers only on server private-copy rejection, alongside existing `server-own-root-prop-image-rejected detail=<status>`. Windows owner transcript prints `ORIGINAL_SERVER_PROP_CAPTURE_FAILURE_SITE` with status, root/slot/type bucket.
- Strict synthetic test cases include valid type6 and type7 acceptance, type8 fail-closed with exact first root/slot, client type6 forbidden, original source memory untouched, all 858 server root props complete. Native MSVC x86 fake Source getter includes server type6/7 and malformed server type8 with diagnostic witnesses.
- Original Phase1845 independently returned 191/164 class lists, class ID synchronization and actual engine networking remain **unchanged**. Private images are never engine-published.

## Verification and next owner step

Before asking for a second owner run, require complete Linux GCC strict, Windows Win32 MSVC synthetic ABI and launcher tests green. The owner-good Phase1846 branch remains untouched. Next owner run of the optional private copy should either report both `ORIGINAL_CLIENT_OWN_PROP_DESCRIPTORS_CAPTURED` **939** and `ORIGINAL_SERVER_OWN_PROP_DESCRIPTORS_CAPTURED` **858**, or report a bounded failure site that makes the next correction specific. **No independent original SendProp implementation or Android gameplay has yet been proven.**
