#!/usr/bin/env python3
"""Read-only original PE32 server x87 FSIN sine-table initializer source audit.

Authenticates the unchanged whole retail server.dll, original 391B
math bootstrap, exact complete 49-byte sine table helper at
0x22268910, original double step data and x87 instruction windows.
No retail game executable bytes are committed or placed in CI.
"""
import argparse
import hashlib
import math
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
BOOTSTRAP_SHA="cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450"
SINE_FUNCTION_SHA="8c48280b176a19ab5eae84babae7ea99c597ab907f354a5afbbfa46caebe910a"
STEP_DOUBLE_SHA="6135714a7b78f551814c5591129dc5343c6f01bd306fc9b225e8a9bfa1d4d2e3"
SINE_START=0x22268910
STEP_VA=0x22454578
TABLE_BASE=0x225818A4

def rel32(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not native original CALL rel32")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff

def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_mathlib_sine_table_phase1814.hpp").read_text(encoding="utf-8")
    keys=[
        "kOriginalSineInitializerVA=0x22268910u",
        "kOriginalSineInitializerBytes=49u",
        "kOriginalSineStepConstantVA=0x22454578u",
        "kOriginalSineGlobalTableBaseVA=0x225818A4u",
        "kOriginalGeneratedSamples=256u",
        "kFirstWrittenElement=1u",
        "kLastWrittenElement=256u",
        "kPortableBitIdenticalToOriginalX87=false",
        "kDownstreamGammaTablesCompleted=false",
        "std::sin(angle)",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("host sine source boundary mismatch: "+key)
    return True

def audit(binary):
    host_check()
    if hashlib.sha256(binary).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original server.dll SHA-256 mismatch")
    p=PE(binary)
    if p.base!=0x22000000:
        raise ValueError("original PE32 server.dll image base mismatch")

    for va,n,sha in [
        (0x2226DCC0,391,BOOTSTRAP_SHA),
        (SINE_START,49,SINE_FUNCTION_SHA),
        (STEP_VA,8,STEP_DOUBLE_SHA),
    ]:
        if hashlib.sha256(p.read(va,n)).hexdigest()!=sha:
            raise ValueError("original complete sine/math method or constant hash mismatch")
    step=struct.unpack("<d",p.read(STEP_VA,8))[0]
    assert step>0.0 and abs(step-(2.0*math.pi)/256.0)<1e-16

    exact=[
        (0x22268910,"5133c0890424"),       # push ECX, xor EAX, zero [esp]
        (0x22268916,"eb08"),               # jump to FILD original loop start
        (0x22268920,"db0424"),             # FILD signed 32-bit original counter
        (0x22268923,"83c001"),             # EAX=EAX+1 (1-based OUTPUT index)
        (0x22268926,"3d00010000"),         # cmp EAX,0x100
        (0x2226892B,"890424"),             # input integer for next iteration
        (0x2226892E,"dc0d78454522"),       # FMUL original DOUBLE step constant
        (0x22268934,"d9fe"),               # x87 FSIN, not std::sin
        (0x22268936,"d91c85a4185822"),    # FSTP float [EAX*4+tableBase]
        (0x2226893D,"7ce1"),               # JL loop until after EAX=256 write
        (0x2226893F,"59c3cc"),             # POP ECX, RET, original INT3 padding
    ]
    for va,code in exact:
        if p.read(va,len(bytes.fromhex(code)))!=bytes.fromhex(code):
            raise ValueError("original x87 FSIN instruction mismatch at "+hex(va))
    assert rel32(p,0x2226DE24)==SINE_START
    assert (0x2226893f+struct.unpack("<b",p.read(0x2226893E,1))[0])==0x22268920

    return {
        "whole_original_PE32":True,
        "full_391B_math_bootstrap_SHA256":True,
        "full_49B_sine_function_SHA256":True,
        "source_double_sine_step":step,
        "source_x87_op":"FSIN",
        "source_input_integers":[0,255],
        "source_written_slots":[1,256],
        "source_global_table_base":hex(TABLE_BASE),
        "portable_sin_bit_identical":False,
        "gamma_helper_0x2226CDA0_implemented":False,
    }

def self_test():
    assert host_check()
    assert abs((2.0*math.pi)/256.0-0.02454369260617026)<1e-16
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1814 original-free source witness, FILD/FSIN/FSTP addresses and fake retail rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1814 original complete x87 sine initializer source:",audit(opt.server.read_bytes()))
