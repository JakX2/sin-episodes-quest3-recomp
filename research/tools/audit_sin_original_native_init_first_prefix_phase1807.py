#!/usr/bin/env python3
"""Phase1807 native client/server Init slot0 original PE32 source audit.

Reads originals only when owner explicitly supplies files locally.
No proprietary executable bytes are committed to GitHub or public CI.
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
        "methodVA":0x240FE0E0,
        "methodBytes":1220,
        "methodSHA":"14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db",
        "vtable":0x24296C6C,
        "firstNameVA":0x24296AEC,
        "firstName":"VEngineClient012",
        "firstCall":0x240FE109,
        "ending":bytes.fromhex("c20c00"),
    },
    "server":{
        "sha":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
        "base":0x22000000,
        "methodVA":0x221E7640,
        "methodBytes":875,
        "methodSHA":"abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680",
        "vtable":0x22442EFC,
        "firstNameVA":0x22442A48,
        "firstName":"VEngineServer021",
        "firstCall":0x221E7649,
        "ending":bytes.fromhex("c21000"),
    },
}
def header_check():
    path=(Path(__file__).resolve().parents[2]/"include"/"sin_compat"/
          "original_native_init_first_prefix_phase1807.hpp")
    header=path.read_text(encoding="utf-8")
    for classname,count in (("ClientStartupSmoke",32),("ServerStartupSmoke",27)):
        start=header.index("class "+classname+" final")
        end=header.find("class ",start+6)
        body=header[start:end if end!=-1 else len(header)]
        if "virtual " not in body or " Init(Factory engineFactory," not in body:
            raise ValueError("native Init must be virtual slot0: "+classname)
        methods=re.findall(r"virtual void Unsupported(\d\d)\(\)",body)
        if methods!=[f"{i:02d}" for i in range(1,count+1)]:
            raise ValueError("native Init remaining virtual slot count wrong: "+classname)
    if "CanPublishRetailModules() noexcept {return false;}" not in header:
        raise ValueError("test-only fail-closed gate disabled")
    return True
def audit(files):
    header_check()
    for name,meta in ORIGINAL.items():
        binary=files[name]
        if hashlib.sha256(binary).hexdigest()!=meta["sha"]:
            raise ValueError(name+" original PE32 SHA-256 mismatch")
        pe=PE(binary)
        if pe.base!=meta["base"]:
            raise ValueError(name+" native x86 base mismatch")
        fn=pe.read(meta["methodVA"],meta["methodBytes"])
        if hashlib.sha256(fn).hexdigest()!=meta["methodSHA"]:
            raise ValueError(name+" full original Init function SHA mismatch")
        if fn[-3:]!=meta["ending"]:
            raise ValueError(name+" original native Init stack cleanup mismatch")
        if pe.dword(meta["vtable"])!=meta["methodVA"]:
            raise ValueError(name+" original Init vtable slot0 mismatch")
        literal=(meta["firstName"]+"\0").encode("ascii")
        if pe.read(meta["firstNameVA"],len(literal))!=literal:
            raise ValueError(name+" first engine interface literal mismatch")
        assert pe.read(meta["firstCall"],2)==b"\x6a\x00"
        assert pe.read(meta["firstCall"]+2,1)==b"\x68"
        assert pe.dword(meta["firstCall"]+3)==meta["firstNameVA"]
    return {"authenticated_original_game_DLLs":2,
            "complete_2006_init_methods":2,
            "client_init_stack_DWORDs":3,
            "server_init_stack_DWORDs":4,
            "client_first_engine_query":"VEngineClient012",
            "server_first_engine_query":"VEngineServer021",
            "original_init_tail_reconstructed":False,
            "retail_modules_enabled":False}
def self_test():
    assert header_check()
    assert ORIGINAL["client"]["ending"]==bytes.fromhex("c20c00")
    assert ORIGINAL["server"]["ending"]==bytes.fromhex("c21000")
    try:
        audit({"client":b"MZ"+bytes(256),"server":b"MZ"+bytes(256)})
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1807 original-free x86 Init slot0, 3/4 DWORD stack ABI and fake-PE rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    a=p.parse_args()
    if not a.self_test and not(a.client and a.server):
        p.error("provide --self-test or both --client and --server")
    if a.self_test:self_test()
    if a.client and a.server:
        print("PASS Phase1807 original private PE32 method audit:",
              audit({"client":a.client.read_bytes(),"server":a.server.read_bytes()}))
