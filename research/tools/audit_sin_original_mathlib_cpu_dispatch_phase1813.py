#!/usr/bin/env python3
"""Read-only original 2006 PE32 server 391B mathlib-style init prefix audit.

The 8-argument MathLib_Init name is corroborated by public Valve
SDK patterns, not an exported private symbol. The *original source*
proves GetCPUInformation IAT, four raw CPU masks, eight global method
slots and two later helper calls, not completion of those helpers.
No proprietary executable bytes enter hosted CI.
"""
import argparse
import hashlib
import re
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
ORIGINAL_INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
BOOTSTRAP_SHA="cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450"
CALLER_ARGS_SHA="7eddd52eeba92c32d402e122763226d6e89a96f4eb9f15024043f3f0edb34ccd"
def call_target(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not original rel32 call")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_mathlib_cpu_dispatch_phase1813.hpp").read_text(encoding="utf-8")
    required=[
        "kFeatureArg5Mask=0x20u","kFeatureArg6Mask=0x08u",
        "kFeatureArg7Mask=0x10u","kFeatureArg8Mask=0x40u",
        "kOriginalFunctionTableBaseVA=0x2251B1C4u",
        "kOriginalFunctionBytes=391u",
        "TrySelect(CpuInfoInput cpu,AllowOptions allowed,",
        "downstreamMathTableFinalizationUnimplemented=true",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for token in required:
        if token not in h:raise ValueError("source MathLib init prefix drift: "+token)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=ORIGINAL_SERVER_SHA:
        raise ValueError("original PE32 server.dll whole SHA-256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("unexpected original server.dll image base")
    for addr,n,sha in [
        (0x221E7640,875,ORIGINAL_INIT_SHA),
        (0x2226DCC0,391,BOOTSTRAP_SHA),
        (0x221E77F4,28,CALLER_ARGS_SHA),
    ]:
        if hashlib.sha256(p.read(addr,n)).hexdigest()!=sha:
            raise ValueError("original x86 full source window mismatch "+hex(addr))

    # Original tier0 imported GetCPUInformation exact IAT and hint/name,
    # not an inferred contemporary SDK function address.
    assert p.read(0x2226DCC1,6)==bytes.fromhex("ff1554213d22")
    assert p.read(0x223D2154,4)==bytes.fromhex("d4504d00")
    assert p.read(0x224D50D4,20)==bytes.fromhex("6a00")+b"GetCPUInformation\0"

    # Original CPU feature bit tests in the 391-byte function:
    # allow arg8+mask40, arg5+mask20, arg6+mask08, arg7+mask10.
    assert p.read(0x2226DD1E,4)==bytes.fromhex("f6400440")
    assert p.read(0x2226DD38,4)==bytes.fromhex("f6400420")
    assert p.read(0x2226DD8D,4)==bytes.fromhex("f6400408")
    assert p.read(0x2226DDF5,4)==bytes.fromhex("f6400410")
    assert p.read(0x2226DCC7,5)==bytes.fromhex("807c242400")
    assert p.read(0x2226DD31,5)==bytes.fromhex("807c241800")
    assert p.read(0x2226DD86,5)==bytes.fromhex("807c241c00")
    assert p.read(0x2226DDEE,5)==bytes.fromhex("807c242000")

    # Original fixed dispatch table globals and initialized flag.
    assert p.read(0x2226DCD6,10)==bytes.fromhex("c705c4b15122e0802622")
    assert p.read(0x2226DCE0,6)==bytes.fromhex("890dc8b15122")
    assert p.read(0x2226DCEC,6)==bytes.fromhex("8915d0b15122")
    assert p.read(0x2226DE1E,6)==bytes.fromhex("881da8855822")
    # Two remaining native helpers are not part of this bounded model.
    assert call_target(p,0x2226DE24)==0x22268910
    assert call_target(p,0x2226DE3D)==0x2226CDA0
    assert p.read(0x2226DE45,3)==bytes.fromhex("5bc3cc")
    assert call_target(p,0x221E7810)==0x2226DCC0

    # Eight original Init args: four 1/0 flags or integer/float values
    # are pushed before this original call site. Full 28B SHA protects
    # the nearby original globalvars-store operand as well.
    assert p.read(0x221E77F4,22)==bytes.fromhex(
        "6a016a016a016a016a026a0068cdcc0c4068cdcc0c40")
    return {"unchanged_original_PE32":True,
            "original_complete_Init_sha256":True,
            "original_complete_mathlib_style_bootstrap_sha256":True,
            "original_function_size":391,
            "cpu_info_import":"GetCPUInformation",
            "source_feature_masks":[0x20,0x08,0x10,0x40],
            "source_dispatch_pointer_slots":8,
            "math_gamma_native_helpers_still_unimplemented":2,
            "retail_modules_enabled":False}

def self_test():
    assert host_check()
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    assert len({0x20,0x08,0x10,0x40})==4
    print("PASS Phase1813 original-free CPU dispatch source self-test, counterfeit rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1813 owner-original CPU dispatch prefix:",
              audit(opt.server.read_bytes()))
