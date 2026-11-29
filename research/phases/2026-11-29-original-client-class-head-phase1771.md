# Phase 1771: Original PE32 client-class head and VClient011 slot 5

The unchanged 2006 PE32 client.dll is authenticated by SHA-256
6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.
All original virtual addresses here are inert source labels.

## Authentic source boundary

- VClient011 vtable is at 0x24296C6C. Slot 5 at offset +0x14
  points to the exact six-byte 0x240FD990 function.
  SHA-256: de7983e64b69321348f64408db25c7f2a4215cf4201e17d4e10eb2f43a64d41e.
- This function reads the DWORD global at 0x2433FD90 and returns it.
  The behavior matches a Source client-class enumeration getter, commonly
  called GetAllClasses, but it is NOT enabled against the retail engine.
- Original global 0x2433FD90 lies in the zero-initialized virtual tail
  of the original .data section, beyond its raw initialized file bytes.
- The complete 46-byte source ClientClass constructor 0x24053C40,
  SHA-256 130516addf1c8a0c3e90dc8950e64168eb2c2872441a86e96b2942d6b360341b,
  sets record fields +0,+4,+8,+0xC for creator, event creator, name and
  RecvTable, then stores the old global head in the record's +0x10 next
  pointer and installs the new head. The existing class ID at +0x14
  is not written by the constructor.

The original ClientClass structure therefore occupies 24 bytes.

## Authenticated subset: 66 simple static registrations

An owner-original text scan finds exactly 66 complete 21-byte static
class registration functions with the same direct linked-list prepend:
load old head, save to descriptor+0x10, update global head, return.

Every one of these 66 has an original static 24-byte descriptor with
zero-initialized next link and class ID, a readable .rdata network name,
and a non-null original RecvTable label. The normalized inventory,
sorted by source function VA, has SHA-256
65760c13f46cc2009ee73816e763956e5458582b6fa731ebe48104c8c5e7ef1d.

| Source function | Descriptor | Original network name |
| --- | --- | --- |
| 0x24262470 | 0x242F490C | CBaseTempEntity |
| 0x24265BC0 | 0x242F73E4 | CAI_BaseNPC |
| 0x24268180 | 0x242FA3BC | CWorld |
| 0x2426EDF0 | 0x2431F810 | CPlayerHand |
| 0x2426F300 | 0x2431FC80 | CNPC_EliteGrunt |
| 0x2426F350 | 0x2431FCF8 | CNPC_GruntBase |
| 0x24270A20 | 0x243207D4 | CQuadShockwave |

CWorld's descriptor and original DT_World table pointer
0x2433F3FC agree with the independent Phase1754 authentication.

The original CRT dispatcher at 0x2424C128 has a complete 106-byte
SHA-256 a2ddf692cce6116e0fd5639517f06b92831f5fd14d5f6512592468ea9519bb2a.
Its 37-byte function-pointer loop at 0x2424C16D has SHA-256
6b6e84e1883a09aadf856b6f13f63a50411bdfe135654bc6d0284b527d2df3d3.
A successful PE32 startup path at 0x2424B640 calls this dispatcher,
which visits original .data DWORDs from 0x242F3000 up to (excluding)
0x242F48BC, calling each non-null initializer in ascending table order.

The 0x18C0-byte array includes two zero sentinel DWORDs and **1,582
nonzero original code pointers**, with SHA-256
aeac0cf790132b56ee0d1cad17f3e2b267f14a35036834e6b53a18bd9ce2204b.
All 66 simple class-registration functions occur **exactly once** in
the array, and their relative execution order is SOURCE-PROVEN for
this successful CRT attachment path.

The 66 registrations remain a SOURCE-PROVEN SUBSET, not the complete
client class inventory. Other interleaved static initializers can also
register classes, so the exact final linked-list order across ALL
classes is still NOT proven. Sorting functions by their text addresses
alone is not a valid general method.

The portable host test simulates explicitly ordered owner-controlled
records and checks the prepend/getter geometry. Its rejection of
duplicate and null test addresses is a HOST safety rule rather than a
claim that the source constructor validates them.

## Safety boundary and next tasks

This phase NEVER enables VClient011.slot5, live ClientClass pointers,
engine registration, or Source's network decoder. The independent
game-facing ClientClass.recvTable remains null. The presence of
source-shaped client-class metadata alone cannot make client.dll
playable.

Next: classify remaining registration mechanisms among the 1,582
CRT initializer functions and validate final class-list evolution;
then the engine-owned receive-table lifecycle
and real network bitstream decoder, retaining fail-closed behavior.

Public synthetic verification:
python3 research/tools/audit_sin_original_client_class_head_phase1771.py --self-test

Private original verification:
python3 research/tools/audit_sin_original_client_class_head_phase1771.py --client /private/original/client.dll

Do not publish proprietary original DLL bytes.
