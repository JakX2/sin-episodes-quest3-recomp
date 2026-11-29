#!/usr/bin/env python3
"""Phase1812: authenticate two complete original x86 server helper bodies.

Read-only original server.dll SHA256 + original 875B Init function hash
+ exact original caller argument-preparation block + complete method
SHA256s for 0x22263C30 / 0x22263C50 and safe opcode samples.
Public CI uses invented-byte self-test only, not the retail DLL.
"""
import argparse
import hashlib
import re
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
ORIGINAL_INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
WRITER_SHA="6afe433d107efed129d77950d3fb9c8049e684409fc86dc8c45822c09f3349d8"
READER_SHA="5a6c4380b9a88aebebde8b26ca38666570c77d503b182b6db5d0ec0301941384"
CALLER_PREPARE_SHA="d542183fc318791370fc4579dc7d086d0818ac65dca850e59ba6173f2901a0b1"
GLOBALS=(0x2257F18C,0x2257F190,0x2257F194)
def direct_call(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not original rel32 call")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_init_context_triple_phase1812.hpp").read_text(encoding="utf-8")
    fields=("engineFactoryToken","secondInitArgumentToken","filesystemFactoryToken")
    if any(h.count(name)<2 for name in fields):
        raise ValueError("host source triple field names missing")
    if "static_assert(sizeof(InitContext)==12u)" not in h:
        raise ValueError("source x86 12-byte triple layout broken")
    for addr in GLOBALS:
        if f"0x{addr:08X}u" not in h:
            raise ValueError("original x86 global location missing")
    if "CanPublishRetailModules() noexcept {return false;}" not in h:
        raise ValueError("retail gating accidentally enabled")
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=ORIGINAL_SERVER_SHA:
        raise ValueError("whole original 2006 PE32 server SHA-256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("original server PE32 base mismatch")
    windows=[
        (0x221E7640,875,ORIGINAL_INIT_SHA),
        (0x22263C30,30,WRITER_SHA),
        (0x22263C50,31,READER_SHA),
        (0x221E7815,21,CALLER_PREPARE_SHA),
    ]
    for va,n,sha in windows:
        if hashlib.sha256(p.read(va,n)).hexdigest()!=sha:
            raise ValueError("original full x86 function/source window mismatch: "+hex(va))
    assert p.read(0x22263C3C,6)==bytes.fromhex("890d8cf15722")
    assert p.read(0x22263C42,6)==bytes.fromhex("891590f15722")
    assert p.read(0x22263C48,5)==bytes.fromhex("a394f15722")
    assert p.read(0x22263C50,6)==bytes.fromhex("8b0d8cf15722")
    assert p.read(0x22263C5A,6)==bytes.fromhex("8b1590f15722")
    assert p.read(0x22263C62,6)==bytes.fromhex("8b0d94f15722")
    assert p.read(0x22263C60,2)==bytes.fromhex("8908")
    assert p.read(0x22263C68,3)==bytes.fromhex("895004")
    assert p.read(0x22263C6B,3)==bytes.fromhex("894808")
    assert p.read(0x22263C4D,3)==bytes.fromhex("c3cccc")
    assert p.read(0x22263C6E,2)==bytes.fromhex("c3cc")
    assert direct_call(p,0x221E782A)==0x22263C30
    # Caller original ESI = first Init engineFactory, EDI = third
    # Init filesystemFactory, EDX comes from original Init arg2
    # at [esp+0x3c] after the eight temporary argument pushes.
    assert p.read(0x221E7815,7)==bytes.fromhex("8b54243c8d4424")
    assert p.read(0x221E781D,7)==bytes.fromhex("508974242c897c")
    assert p.read(0x221E7826,4)==bytes.fromhex("89542430")
    return {"unchanged_original_PE32":True,"full_method_hashes":3,
            "original_caller_window_hash":True,
            "original_context_global_addresses":[hex(x) for x in GLOBALS],
            "x86_pointer_tokens":3,"original_source_ret":"RET",
            "source_context_direction":"store and reverse read",
            "retail_modules_enabled":False}

def self_test():
    assert host_check()
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    assert GLOBALS[2]-GLOBALS[0]==8
    print("PASS Phase1812 two original server x86 context functions and fake source rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1812 original PE32 server context triple source audit:",
              audit(opt.server.read_bytes()))
