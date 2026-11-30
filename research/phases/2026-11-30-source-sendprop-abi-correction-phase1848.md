# Phase1848: fix Source-native polymorphic SendProp76 ABI for private server-property copies

## Original owner result: Phase1847 gameplay passed, server private property copy did not

2026-11-30 owner-tested original SiN Episodes Windows game, PID **17180**, 06:43:32–06:48:10 local. Owner: **"test was successful, no crashes"**. Same-PID trace confirmed original client/server Init TRUE, independently returned 191 client and 164 server classes, 164 engine-assigned server IDs 0..163 mirrored back to original statics, and private 939 client RecvProp descriptors/owned names completed.

However the optional private server 858-property shadow rejected:

```text
ORIGINAL_SERVER_PROP_CAPTURE_FAILURE_SITE:
    status=5 root_ordinal=0 slot_ordinal=0 type_enum_bucket=8
```

The previous diagnostic's type bucket **8 means invalid/unknown**, not an actual enum value of 8. The game used original SendTable/SendProp pointers and gameplay worked normally. Per owner instruction, routine shutdown-only exit status is not a blocker.

## Root cause established in open archived Source SDK, not proprietary SiN bytes

Archived Source SDK 2004 32-bit `dt_send.h`:
https://github.com/Source-SDK-Archives/source-sdk-2004/blob/master/src_mod/public/dt_send.h

The Source-era **SendProp is a polymorphic 76-byte C++ class** with virtual destructor and fields:

| x86 byte offset | Field |
|---:|---|
| +0 | compiler-generated C++ vtable pointer |
| +4 | matching RecvProp* (runtime precalc) |
| +8 | m_Type (SendPropType enum) |
| +12 | m_nBits |
| +16/+20 | float range |
| +24/+28 | array prop pointer + array length proxy |
| +32/+36 | array elements + stride |
| +40 | union of exclude-datatable/parent-array name pointers |
| +44 | m_pVarName (name pointer) |
| +48 | float multiplier |
| +52 | flags |
| +56/+60 | proxy function pointers |
| +64 | child SendTable pointer |
| +68 | entity offset |
| +72 | extra-data pointer |

The old Phase1846/1847 private-copy implementation incorrectly interpreted **SendProp +0 as the name and +4 as the type**, which are the positions for **RecvProp60**, *not* SendProp76. Hence the first server property pointer `matchingRecvProp` was read as an enum and failed. In user test, +4 was not in 0..7, so this is a strong explanation of the Phase1847 rejection; a genuine original binary field snapshot was not logged, and this fix still requires a new owner test.

## Phase1848 correction

- New `sendprop_native_abi_phase1848.hpp` models the authentic old 76B SendProp with explicit 32-bit portable records and 16 `static_assert` byte layout/size checks; no executable code, original PE data or original DLL files.
- Keep existing client RecvProp60 name +0 / type +4 code and all 939 Phase1700 source type checks exactly as before.
- For server copies, require plausible C++ vptr at +0, decode type +8 (bounded 0..7), read source variable name pointer +44, copy its bounded ASCII string to an owned name buffer, and replace **only** the copied record's +44 pointer with own address. Preserve all other raw 76B data, original vptr, matched RecvProp, nested children and callbacks *unaltered* as borrowed runtime pointers.
- `ValidateServer` now validates own relocated +44 pointer, type +8 and source vptr +0, while `ValidateClient` still checks +0/+4.
- The Phase1847 failure-only bounded root/slot/type/status owner diagnostics now read the actual server type +8. They do not log original variable names, addresses, pointers or PE bytes.
- Synthetic fake source tests build all 858 authentic-shape SendProp76 records and all 939 RecvProp60 records. They verify full bound-safe read-only copies, name relocation, source memory unchanged, original runtime field preservation, client type source parity and fail-closed invalid type8, null property name, null vptr, owner pointer relocation overflow, invalid source graph.
- Native MSVC Win32 compiled shadow server getter test now uses authentic SendProp76 source records with name+44/type+8 and negative type8 rejection.

**Scope:** Only independently opted-in PRIVATE property copying. No change to owner-proven Phase1845 original 191/164 class-list engine publication or 164 static ID mirror. No actual RecvTable/SendTable or incomplete prop image is ever given to the engine. Full network reconstruction, callbacks, nested tables and Android port remain outstanding.

## Verification and next owner step

Requires strict GCC Linux source tests, native MSVC x86 /W4 /WX + CTest, PowerShell synthetic launcher, original-free source audits, all six CI workflows. The original owner-good Phase1847 branch remains unchanged. Once CI green, owner can optionally run one-click Phase1848 and share `Phase1848-Owner-Trace-*.txt`, seeking positive **`ORIGINAL_CLIENT_OWN_PROP_DESCRIPTORS_CAPTURED descriptors=939`** and **`ORIGINAL_SERVER_OWN_PROP_DESCRIPTORS_CAPTURED descriptors=858`**. Do not claim original game server property capture before that run.
