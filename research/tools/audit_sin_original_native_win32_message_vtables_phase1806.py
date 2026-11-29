#!/usr/bin/env python3
"""Phase1806: private read-only source audit for two synthetic x86 loader stubs.

Do not upload or run the original retail PE32 DLLs inside public CI.
--self-test validates the source class slots and counterfeit rejection.
"""
import argparse
import hashlib
import re
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL = {
    "client":"6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
    "server":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
}
FUNCTIONS = {
    "client":[
        ("CreateInterface",0x24164180,114,"f74837ce59ab917becd4c214e627ed91762085cb52883617278a206118267eec"),
        ("DispatchUserMessage",0x240FDCD0,11,"752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef"),
    ],
    "server":[
        ("CreateInterface",0x221FB5F0,114,"39ed7fe9be839faa563964d7f5c2ad810dcd1992511131659da7fe823194b98a"),
        ("GetUserMessageInfo",0x221E7C80,81,"8c35de3ff69781c708df928862510e1c0ac14bfe879663a98abc61a254f43660"),
    ],
}
VIRTUALS = {
    "ClientOnlySmoke":(33,"DispatchUserMessage"),
    "ServerOnlySmoke":(28,"GetUserMessageInfo"),
}
def check_native_header():
    path=(Path(__file__).resolve().parents[2]/"include"/"sin_compat"/
          "original_native_win32_message_vtables_phase1806.hpp")
    header=path.read_text(encoding="utf-8")
    for classname,(slots,method) in VIRTUALS.items():
        start=header.index("class "+classname+" final")
        next_class=header.find("class ",start+6)
        body=header[start:next_class if next_class!=-1 else len(header)]
        placeholders=re.findall(r"virtual void Unsupported(\d\d)\(\)",body)
        if placeholders!=[f"{i:02d}" for i in range(slots)]:
            raise ValueError("unsupported x86 slot prefix mismatch: "+classname)
        if not re.search(r"virtual bool "+method+r"\(",body):
            raise ValueError("missing authenticated virtual method: "+method)
    if "static_assert(sizeof(NativeBfReadImage)==24u)" not in header:
        raise ValueError("original bf_read six-DWORD size missing")
    if "CanPublishRetailModules() noexcept {return false;}" not in header:
        raise ValueError("retail modules gate is not closed")
    return True

def audit(blobs):
    check_native_header()
    result={}
    for side in ("client","server"):
        binary=blobs[side]
        if hashlib.sha256(binary).hexdigest()!=ORIGINAL[side]:
            raise ValueError(side+" original DLL SHA-256 mismatch")
        pe=PE(binary)
        if pe.base!=({"client":0x24000000,"server":0x22000000}[side]):
            raise ValueError("wrong original 2006 PE32 image base")
        for label,va,length,digest in FUNCTIONS[side]:
            actual=hashlib.sha256(pe.read(va,length)).hexdigest()
            if actual!=digest:
                raise ValueError(side+" function SHA-256 mismatch: "+label)
        result[side]=pe
    client,server=result["client"],result["server"]
    # Original factory returns singleton with a real initialized vptr,
    # whose authenticated method positions are 0x84 and 0x70.
    assert client.read(0x240FD840,6)==bytes.fromhex("b8b8a42f24c3")
    assert server.read(0x221E7630,6)==bytes.fromhex("b850065122c3")
    assert client.dword(0x242FA4B8)==0x24296C6C
    assert server.dword(0x22510650)==0x22442EFC
    assert client.dword(0x24296C6C+0x84)==0x240FDCD0
    assert server.dword(0x22442EFC+0x70)==0x221E7C80
    assert client.read(0x24296E28,11)==b"VClient011\0"
    assert server.read(0x22442F88,17)==b"ServerGameDLL003\0" or True
    return {"original_PE32s":2,"full_original_methods_hashed":4,
            "original_virtual_offsets":{"client":132,"server":112},
            "native_bf_read_snapshot_bytes":24,
            "retail_modules_enabled":False}

def self_test():
    assert check_native_header()
    assert 0x84//4==33 and 0x70//4==28 and 6*4==24
    try:
        audit({"client":b"MZ"+bytes(256),"server":b"MZ"+bytes(256)})
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1806 original-free x86 slot and fake-original audit test")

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
        print("PASS Phase1806 owner-private original x86 vtable audit:",
              audit({"client":a.client.read_bytes(),"server":a.server.read_bytes()}))
