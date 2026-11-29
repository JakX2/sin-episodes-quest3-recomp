#!/usr/bin/env python3
"""Read-only authentic original client.dll after-emitter client Init gate.

Checks original 2006 PE32 image SHA, complete 1220B Init function hash,
CommandLine import by name, exact x86 call instruction operands, and
two original Source engine MaterialSystem interface string constants.
Public CI uses invented-byte self-test only, not retail binaries.
"""
import argparse
import hashlib
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
ORIGINAL_INIT_SHA="14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db"
ORIGINAL_CLIENT_BASE=0x24000000

def header_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_native_client_material_gate_phase1810.hpp").read_text(encoding="utf-8")
    need={
        "textmode literal":'kTextModeParam[]="-textmode"',
        "optional stub":'kOptionalStubVersion[]="VMaterialSystemStub001"',
        "required hardware":'kHardwareVersion[]="MaterialSystemHardwareConfig012"',
        "commandline x86 vtable+0x28":"kCommandLineVirtualSlot=0x28u/4u",
        "material x86 vtable+0x20":"kMaterialGetConfigSlot=0x20u/4u",
        "commandline injection":"SyntheticCommandLineHook()",
        "client source slot zero":"virtual std::int32_t Init(Factory engine,",
        "module must always fail":"return 0;",
        "retail permission disabled":"CanPublishRetailModules() noexcept {return false;}",
    }
    for label,needle in need.items():
        if needle not in h:raise ValueError("Phase1810 source boundary mismatch: "+label)
    return True

def audit(binary):
    header_check()
    if hashlib.sha256(binary).hexdigest()!=ORIGINAL_SHA:
        raise ValueError("original client.dll whole SHA-256 mismatch")
    p=PE(binary)
    if p.base!=ORIGINAL_CLIENT_BASE:
        raise ValueError("original PE32 client base mismatch")
    if hashlib.sha256(p.read(0x240FE0E0,1220)).hexdigest()!=ORIGINAL_INIT_SHA:
        raise ValueError("complete original 1220-byte Init source hash mismatch")

    # Exact original import table IAT entry for decorated/unmangled
    # tier0 CommandLine. On disk, IAT cell holds hint/name RVA.
    assert p.read(0x24276250,4)==bytes.fromhex("f8212f00")
    assert p.read(0x242F21F8,14)==bytes.fromhex("0e00")+b"CommandLine\0"
    assert p.read(0x2429694C,10)==b"-textmode\0"
    assert p.read(0x24296934,23)==b"VMaterialSystemStub001\0"
    assert p.read(0x24296914,32)==b"MaterialSystemHardwareConfig012\0"

    # Original CommandLine() -> vtable+0x28 one-arg -textmode check
    # sets only a one-byte source global at 0x2433F6FC if nonnull.
    assert p.read(0x240FE32A,29)==bytes.fromhex(
        "ff15506227248b10684c6929248bc8ff522885c07407c605fcf6332401")
    # Optional engine-factory material stub (NULL is allowed), then
    # original material-system virtual+0x20 with 2 stack args,
    # store required config to 0x2433F6A4 before JE failure.
    assert p.read(0x240FE347,48)==bytes.fromhex(
        "6a006834692924ffd68b0d9cf6332483c4086a00a3a0f633248b016814692924ff502085c0a3a4f633240f8427020000")
    assert p.read(0x240FE367,3)==bytes.fromhex("ff5020")
    assert p.read(0x240FE36C,5)==bytes.fromhex("a3a4f63324")
    return {"unchanged_original_client_SHA256":True,
            "complete_1220B_Init_SHA256":True,
            "import":"CommandLine",
            "command_line_literal":"-textmode",
            "command_line_vtable_slot":10,
            "material_system_get_hardware_slot":8,
            "optional_stub_null_allowed":True,
            "synthetic_only":True}

def self_test():
    assert header_check()
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "whole SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    assert (0x28//4,0x20//4)==(10,8)
    print("PASS Phase1810 original-free textmode/material vtable self-test and fake-original rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--client",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.client:
        p.error("specify --self-test or --client /private/client.dll")
    if opt.self_test:self_test()
    if opt.client:
        print("PASS Phase1810 owner-private original client Init gate:",audit(opt.client.read_bytes()))
