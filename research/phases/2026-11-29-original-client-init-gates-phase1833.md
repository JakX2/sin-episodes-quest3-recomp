# Phase1833: original 1,220-byte client VClient011 Init post-material startup gates

Purpose: progress toward native Windows original-free client.dll after Phase1830 mapped the original server's full high-level initialization sequence. Phase1828/1831/1832 independently built game-named Windows proxy DLLs already support owner original-backed game Init observation and synthetic real DLL loading, but do not implement original client gameplay. This Phase1833 maps exactly the other side's required original game Init conditions.

Original untouched 2006 PE32 client.dll whole SHA256: 6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d.
Original VClient011::Init source VA0x240FE0E0, EXACT full 1220B SHA256: 14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db. The Init returns EAX=1 at original 0x240FE595 (RET 0x0C) or EAX=0 at common original failure 0x240FE59E (RET 0x0C).

## Exact mandatory post-hardware-config gates

Phase1810 previously reconstructed the client required MatSystemHardwareConfig012 native virtual slot+0x20, stored at original global 0x2433F6A4. After that successful hardware-config step, the ORIGINAL client Init has additional mandatory native BOOL and interface requirements:

| Original callsite | Exact function called | Return gate |
| --- | --- | --- |
| 0x240FE39B | 0x24164120 | mandatory AL true, source test at 0x240FE3A0 |
| 0x240FE3B9 | 0x2417F680 | mandatory AL true, original this=0x24373E30 and args (0x800, VMaterialSystem076 global 0x2433F69C), test 0x240FE3BE |
| 0x240FE3C7 | 0x241EDFB0 | mandatory AL true, engineFactory arg, test 0x240FE3CF |
| 0x240FE3E6 | native virtual slot+0x08 on object provided by 0x24001040+4 | mandatory EAX nonnull, exact interface MatSystemSurface003, global 0x2433F6D0 |
| 0x240FE4B3 | 0x24156860 | mandatory AL true, test 0x240FE4B8 |
| 0x240FE540 | 0x24182C60 | mandatory AL true, receives original SECOND Init argument, test 0x240FE548 |

All five direct CALL rel32 addresses, entire original 1220B Init function hash and each test/conditional fail-to-common-exit instruction are verified in the unchanged owner binary. The surface virtual slot +0x08 uses exact original string MatSystemSurface003 stored in original .rdata at 0x24296900. Its result pointer is stored to 0x2433F6D0 before aborting if null.

These gates are not the complete client Init: other original Source helper calls occur before, between and after the listed calls. Some have substantial registration and initialization effects and remain unmodeled, so the new model NEVER claims the full original executable client is implemented.

## Exact three original final static object getters

After the fifth direct BOOL gate and more helper work, the original client calls three fully recovered SIX-byte MOV EAX,static-address;RET native functions. Each returned static object is then passed to an original provider at global 0x242FF470 through a native x86 vtable byte offset +0x24.

| Exact 6B getter | Original caller | Returned original static object VA | Original vtable+0x24 call |
| --- | --- | --- | --- |
| 0x241ACF50 | 0x240FE554 | 0x242FF474 | 0x240FE560 |
| 0x2418D1C0 | 0x240FE56B | 0x24374290 | 0x240FE577 |
| 0x241DAB30 | 0x240FE581 | 0x2431CD70 | 0x240FE58D |

Source client registrar global 0x242FF470 initially holds pointer 0x242FF480, source vtable 0x242A6828. The original source finishes with an unchecked helper at 0x240FE590 calling original function0x240FCDD0 before success EAX=1.

## Implementation: honest selected-source test, not fake retail Init

New portable original-source C++ header include/sin_compat/original_client_post_material_gates_phase1833.hpp records exact direct gates, source register objects and required native surface virtual interface. Host callbacks supply BOOL results and synthetic vtable registration behavior, never execute a retail original VA.

The NORMAL mode fails closed at source original 0x240FE377, which performs nontrivial helper work immediately after hardware-config success. Only a separate explicit synthetic-test-only parameter allows the harness to exercise later direct BOOL gates, MatSystemSurface version query, the three static getter token registrations and source final helper. Even if all tests pass, output records sourceSelectedReturnWouldBeTrue=true while fullOriginalClientInitReconstructed=false and independentWindowsClientRunnable=false remain unconditionally false.

The private original PE32 auditor at research/tools/audit_sin_original_client_post_material_gates_phase1833.py verifies whole unchanged original DLL SHA, complete original 1220B Init SHA, all five actual direct rel32 CALL target locations, all five conditional branch targets to 0x240FE59E, native surface virtual+0x08, stored global, three entire getter SHA256s and MOV EAX static VA instructions, three vtable+0x24 instructions, and original true/false return opcodes.

Original game executable bytes never enter the public repository or hosted CI. Linux GCC and Clang ASan/UBSan and native MSVC x86 run 512 synthetic selected source successes, all five direct BOOL failures, required MatSystemSurface null, missing host callbacks, and all three static registration failure points. The Win32 workflow additionally rebuilds the real Phase1828 production proxy named client.dll/server.dll and runs the true/false original-free x86 native Init-witness regression.

## Meaningful next step

The actual owner original Windows Source executable must be tested using Phase1831 with real original DLLs and staged source-built proxies in a backed-up disposable copy, to verify whether original client and server Init both return true in the same game process. This Phase1833 further narrows remaining original-free client.dll work, especially AppSystem/GUI/MatSystemSurface lifecycle and the final registration routines. No independent client.dll game map, HUD, player or VR boot has been established.
