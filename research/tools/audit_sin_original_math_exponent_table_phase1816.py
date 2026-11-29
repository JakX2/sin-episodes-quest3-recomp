#!/usr/bin/env python3
"""Read-only original 2006 PE32 103B x87 exponent-table helper audit.

Authenticates entire unchanged owner server.dll, entire 833B
gamma parent, exact 103B helper and original 1.0 and 1/255
float32 source literals, plus loop opcodes / caller rel32 target.
No retail game executable bytes are committed or run in hosted CI.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
GAMMA_SHA="0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6"
EXPONENT_SHA="c90147e0fcdacae0069d92ed869c094eb800134006793603692c52869ad07b12"
SCALE_BITS=0x3B808081
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_math_exponent_table_phase1816.hpp").read_text(encoding="utf-8")
    keys=[
        "kOriginalFunctionVA=0x2226CD30u",
        "kOriginalFunctionBytes=103u",
        "kOriginalTableBaseVA=0x22583CA8u",
        "kOriginalScaleFloatBits=0x3B808081u",
        "kOriginalCount=256u",
        "kFirstExponent=-128",
        "kLastExponent=127",
        "kPortableBitIdenticalToRetailX87=false",
        "kFullOriginalGammaFunctionImplemented=false",
        "std::ldexp(sourceRoundedScale,exponent)",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("Phase1816 original helper host boundary mismatch: "+key)
    return True
def call_target(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("original caller not rel32 CALL")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original server.dll SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("original server PE32 base mismatch")
    for addr,length,digest in [
        (0x2226CDA0,833,GAMMA_SHA),
        (0x2226CD30,103,EXPONENT_SHA),
    ]:
        if hashlib.sha256(p.read(addr,length)).hexdigest()!=digest:
            raise ValueError("complete original function hash mismatch: "+hex(addr))

    assert struct.unpack("<I",p.read(0x223D3A20,4))[0]==SCALE_BITS
    assert struct.unpack("<I",p.read(0x223D22F8,4))[0]==0x3f800000
    exact=[
        (0x2226CD30,"5156"),             # preserve ECX and ESI
        (0x2226CD32,"b980ffffff"),       # initial exponent -128
        (0x2226CD37,"baa83c5822"),      # table pointer
        (0x2226CD3C,"be00010000"),      # loop count 256
        (0x2226CD43,"c744240400000040"), # float 2.0 stack local
        (0x2226CD4F,"f7d8"),            # EAX=abs(exponent)
        (0x2226CD51,"d905f8223d22"),    # x87 FLD 1.0
        (0x2226CD57,"d9442404"),        # x87 FLD source float2
        (0x2226CD60,"a801"),            # select exponent bit
        (0x2226CD64,"d9c9d8c9d9c9"),    # x87 multiply accumulator
        (0x2226CD6A,"d1e8"),            # exponent >>= 1
        (0x2226CD6E,"d9c0dec9"),        # x87 square power
        (0x2226CD7A,"d83df8223d22"),    # negative exponent reciprocal
        (0x2226CD80,"d80d203a3d22"),    # multiply 0x3B808081
        (0x2226CD86,"83c101"),          # exponent increments
        (0x2226CD89,"83c204"),          # table pointer increments
        (0x2226CD8C,"83ee01"),          # count decrements
        (0x2226CD8F,"d95afc"),          # original FSTP float [EDX-4]
        (0x2226CD92,"75ad"),            # loop branch until 256 done
        (0x2226CD94,"5e59c3cc"),        # restore and RET+INT3
    ]
    for addr,hexstring in exact:
        instruction=bytes.fromhex(hexstring)
        if p.read(addr,len(instruction))!=instruction:
            raise ValueError("original exponent table instruction mismatch: "+hex(addr))
    assert call_target(p,0x2226D01F)==0x2226CD30
    assert (0x2226CD94+struct.unpack("<b",p.read(0x2226CD93,1))[0])==0x2226CD41
    return {
        "whole_original_PE32":True,
        "full_833B_gamma_helper_sha256":True,
        "full_103B_exponent_helper_sha256":True,
        "original_exponent_range":[-128,127],
        "original_float_tables_written":256,
        "original_output_interval":"0x22583CA8..0x225840A7",
        "next_original_table":"0x225840A8",
        "original_scale_float_bits":"0x3B808081",
        "original_x87_ops":"FLD/FXCH/FMUL/FDIVR/FSTP",
        "portable_bits_equivalent_proven":False,
        "retail_modules_enabled":False,
    }
def self_test():
    assert host_check()
    assert struct.unpack("<f",struct.pack("<I",SCALE_BITS))[0]>0
    assert 127-(-128)+1==256
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1816 original-free x87 103-byte exponent helper source shape and fake-retail rejector")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1816 complete retail 103B exponent table helper source:",
              audit(opt.server.read_bytes()))
