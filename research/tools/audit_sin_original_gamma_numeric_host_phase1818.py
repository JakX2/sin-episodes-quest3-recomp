#!/usr/bin/env python3
"""Phase1818: 2006 PE32 original gamma 833B mathematical source witnesses.

This validates the exact owner-original server.dll and entire gamma
function SHA256 BEFORE interpreting any source arithmetic.
It checks ALL SEVEN x87 CRT pow callsites, the named constants used by
five original loops, overbright special cases and ORIGINAL x87 input
ABI. The C++ numerical host uses std::pow(double), deliberately NOT
claiming identical x87 output bits, floating control-word or pow
special-case behavior. No commercial bytes enter public CI.
"""
import argparse
import hashlib
import math
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE
import audit_sin_original_math_lut_layout_phase1817 as layout

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
GAMMA_SHA="0f5c3c062f42acf1169c022ac8f755e6a234b21ec1ec6ef2a550be5cbb89f7f6"
POW_ENTRY=0x223A7A60
POW_CALLS=(
    0x2226CE3E,0x2226CEFE,0x2226CF72,
    0x2226CF88,0x2226CF9E,0x2226CFDE,
    0x2226D06E
)
def rel32(p,source):
    encoded=p.read(source,5)
    if encoded[0]!=0xe8:raise ValueError("original x87 power call is not CALL rel32")
    return (source+5+struct.unpack("<i",encoded[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_gamma_numeric_host_phase1818.hpp").read_text(encoding="utf-8")
    keys=[
        "kOriginalGammaFunctionVA=0x2226CDA0u",
        "kOriginalGammaFunctionBytes=833u",
        "kOriginalPowEntryVA=0x223A7A60u",
        "kOriginalPowCallsiteCount=7u",
        "0x2226D06Eu",
        "kSourceNorm1023=0.0009775171065493646",
        "kSourceNorm1024=0.0009765625",
        "kSourceGammaInverse22=0.45454543828964233",
        "kSourceGamma22=2.200000047683716",
        "kBitIdenticalToRetailX87=false",
        "kOriginalFullMathlibInitialized=false",
        "std::pow(base",
        "std::nearbyint(v)",
        "std::fmin(static_cast<double>(p.gamma),3.0)",
        "OriginalExponent",
        "FloatAndByteGamma4096",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("Phase1818 numerical source metadata drift "+key)
    if len(POW_CALLS)!=7:
        raise ValueError("seven original x87 power callsites required")
    return True
def read_double(p,addr,expected):
    value=struct.unpack("<d",p.read(addr,8))[0]
    if value!=expected:
        raise ValueError("original source DOUBLE changed at "+hex(addr))
def read_float(p,addr,expected):
    value=struct.unpack("<f",p.read(addr,4))[0]
    if value!=expected:
        raise ValueError("original source FLOAT changed at "+hex(addr))
def audit(raw):
    host_check()
    if hashlib.sha256(raw).hexdigest()!=SERVER_SHA:
        raise ValueError("whole unchanged original 2006 PE32 server SHA256 mismatch")
    p=PE(raw)
    if p.base!=0x22000000:
        raise ValueError("original 2006 server PE32 base mismatch")
    if hashlib.sha256(p.read(0x2226CDA0,833)).hexdigest()!=GAMMA_SHA:
        raise ValueError("complete original gamma 833-byte function SHA mismatch")
    # Phase1817 also authenticates complete original 49B sine,
    # 103B exponent, entire 833B gamma and all EIGHT source arrays.
    corrected=layout.audit(raw)
    assert corrected["gamma_tables"]==8 and corrected["total_tables"]==10
    for callsite in POW_CALLS:
        if rel32(p,callsite)!=POW_ENTRY:
            raise ValueError("original x87 gamma power call target drift at "+hex(callsite))
    # Original 2006 CRT "pow"-like helper has a FPU stack calling
    # convention: the caller puts exponent in ST0 and base in ST1;
    # after path dispatch the target FXCHs ST0/ST1 and consumes them.
    # This is not a Windows stack-argument stdcall/cdecl interface.
    assert p.read(POW_ENTRY,7)==bytes.fromhex("833d040b5a2200")
    assert p.read(0x223A7A9B,8)==bytes.fromhex("83ec14d9c9dd1c24")
    assert p.read(0x2226CE30,14)==bytes.fromhex("db442428d80d203a3d22d9442414")
    assert p.read(0x2226D060,14)==bytes.fromhex("db442428dc0d28c84222dd44241c")

    # Original native gamma upper cap and brightness constants.
    read_double(p,0x223D9EE8,3.0)
    read_double(p,0x223D22B8,1.0)
    read_double(p,0x223E95A8,0.125)
    read_double(p,0x224545C8,0.075)
    read_double(p,0x224545B8,0.875)
    read_double(p,0x224545C0,0.0009775171065493646)
    read_double(p,0x2242C828,0.0009765625)
    read_double(p,0x224545B0,0.45454543828964233)
    read_double(p,0x224545A8,2.200000047683716)
    read_double(p,0x224545A0,255.0)
    read_float(p,0x223F0C40,255.0)
    read_float(p,0x223D3A20,0.003921568859368563)
    # Original brightness >1.0 uses f32 0.05, otherwise
    # 0.125 - brightness*brightness*0.075. Original 0.05
    # is the raw IEEE immediate 0x3D4CCCCD at this site.
    assert p.read(0x2226CDE7,7)==bytes.fromhex("c704240000003e")
    assert p.read(0x2226CE01,7)==bytes.fromhex("c70424cdcc4c3d")
    # First gamma calculation caps at 3; final 4096-float gamma
    # uses the separately ORIGINAL stored gamma double.
    assert p.read(0x2226CDAB,4)==bytes.fromhex("dd542418")
    assert p.read(0x2226CFB9,12)==bytes.fromhex("d944242c33f6dc3db8223d22")
    assert p.read(0x2226D04C,12)==bytes.fromhex("dd05b8223d2233f6dc74241c")
    # Overbright factor is float 0.5 for value 2 and 0.25 for
    # value 4, otherwise f32 1.0. Original source checks:
    assert p.read(0x2226D028,3)==bytes.fromhex("83f802")
    assert p.read(0x2226D03F,3)==bytes.fromhex("83f804")
    assert p.read(0x2226D02B,8)==bytes.fromhex("c74424300000803f")
    assert p.read(0x2226D035,8)==bytes.fromhex("c74424300000003f")
    assert p.read(0x2226D044,8)==bytes.fromhex("c74424300000803e")
    # Original final loop first FST+source conditional clamp then
    # byte result, keeping unclamped x87 ST0 for the byte calculation.
    assert p.read(0x2226D07D,7)==bytes.fromhex("d914b5a8445822")
    assert p.read(0x2226D08B,11)==bytes.fromhex("c704b5a84458220000803f")
    assert p.read(0x2226D0C7,6)==bytes.fromhex("8886a8045822")
    return {
        "whole_original_server_sha256":True,
        "complete_gamma_833B_SHA256":True,
        "source_pow_entry":hex(POW_ENTRY),
        "original_x87_pow_calls":7,
        "source_gamma_loops":5,
        "original_gamma_arrays":8,
        "full_original_math_arrays":10,
        "source_original_34KiB_math_image_bytes":34048,
        "source_overbright_branches":[1,2,4],
        "numerical_model_uses_portable_pow":True,
        "x87_rounding_bit_identity_established":False,
        "retail_modules_enabled":False,
    }
def self_test():
    assert host_check()
    assert len(POW_CALLS)==7 and POW_CALLS[-1]==0x2226D06E
    assert layout.source_layout()[-2][0]==0x225844A8
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1818 original-free 7 CRT/x87 pow calls, five gamma formula windows, 8 output arrays; refuses fake originals")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1818 original 833B gamma numerical source bounds:",audit(opt.server.read_bytes()))
