#!/usr/bin/env python3
"""Phase1809 owner-private original PE32 sound-emitter Init gate audit.

Hosted CI runs ONLY --self-test with invented fake originals.
The original 2006 PE32 client/server executable bytes stay private.
"""
import argparse
import hashlib
import re
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL={
    "client":{
        "sha":"6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
        "base":0x24000000,
        "methodVA":0x240FE0E0,"methodBytes":1220,
        "methodSHA":"14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db",
        "emitterNameVA":0x24296958,
        "callbackVA":0x240FE31B,
        "callbackBytes":"8b10568bc8ff1284c00f8474020000",
    },
    "server":{
        "sha":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
        "base":0x22000000,
        "methodVA":0x221E7640,"methodBytes":875,
        "methodSHA":"abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680",
        "emitterNameVA":0x2244293C,
        "callbackVA":0x221E77DD,
        "callbackBytes":"8b0dd02157228b0156ff1084c00f84b1010000",
    },
}
def header_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_native_emitter_gate_phase1809.hpp").read_text(encoding="utf-8")
    if "using NativeEmitterSlot0=bool (__thiscall*)(void*,Factory);" not in h:
        raise ValueError("native x86 emitter THISCALL signature changed")
    if "method(testProvider,engineFactory)" not in h:
        raise ValueError("synthetic original-first engine factory not passed")
    if "CanPublishRetailModules() noexcept {return false;}" not in h:
        raise ValueError("retail gate changed")
    for classname,count in (("ClientEmitterSmoke",32),("ServerEmitterSmoke",27)):
        start=h.index("class "+classname+" final")
        end=h.find("class ",start+6)
        sub=h[start:end if end!=-1 else len(h)]
        if "virtual " not in sub or " Init(Factory engine," not in sub:
            raise ValueError(classname+" Init slot0 missing")
        unsupported=re.findall(r"virtual void Unsupported(\d\d)\(\)",sub)
        if unsupported!=[f"{i:02d}" for i in range(1,count+1)]:
            raise ValueError(classname+" unsupported vtable slot count mismatch")
    source=(root/"src"/"original_module_init_phase658.cpp").read_text(encoding="utf-8")
    for va in ("0x225721d0u","0x2433f6e4u"):
        if va not in source:
            raise ValueError("original emitter registry global missing from Phase658")
    return True

def audit(files):
    header_check()
    for side,data in ORIGINAL.items():
        binary=files[side]
        if hashlib.sha256(binary).hexdigest()!=data["sha"]:
            raise ValueError("original "+side+" DLL whole SHA-256 mismatch")
        pe=PE(binary)
        if pe.base!=data["base"]:
            raise ValueError("original "+side+" PE32 image base mismatch")
        original=pe.read(data["methodVA"],data["methodBytes"])
        if hashlib.sha256(original).hexdigest()!=data["methodSHA"]:
            raise ValueError("original "+side+" full Init method hash mismatch")
        literal=b"VSoundEmitter001\0"
        if pe.read(data["emitterNameVA"],len(literal))!=literal:
            raise ValueError("original "+side+" emitter name literal mismatch")
        call=bytes.fromhex(data["callbackBytes"])
        if pe.read(data["callbackVA"],len(call))!=call:
            raise ValueError("original "+side+" emitter vtable[0] and TEST AL mismatch")
    server=PE(files["server"])
    assert server.read(0x221E780A,6)==bytes.fromhex("890d90215722")
    assert server.read(0x221E77E6,4)==bytes.fromhex("ff1084c0")
    client=PE(files["client"])
    assert client.read(0x240FE320,4)==bytes.fromhex("ff1284c0")
    return {"original_DLLs":2,"original_complete_Init_SHA256s":2,
            "original_emitter_virtual_slot":0,
            "original_emitter_args":"engine_factory",
            "server_globals_after_emitter":True,
            "synthetic_only":True}

def self_test():
    assert header_check()
    try:
        audit({"client":b"MZ"+bytes(256),"server":b"MZ"+bytes(256)})
    except ValueError as exc:
        assert "whole SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1809 original-free x86 emitter[0] source shape and fake-original rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    a=p.parse_args()
    if not a.self_test and not(a.client and a.server):
        p.error("specify --self-test or both --client and --server")
    if a.self_test:self_test()
    if a.client and a.server:
        print("PASS Phase1809 authenticated original emitter gate source:",
              audit({"client":a.client.read_bytes(),"server":a.server.read_bytes()}))
