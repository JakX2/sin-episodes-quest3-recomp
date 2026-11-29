#!/usr/bin/env python3
"""Read-only original PE32 engine + server user-message size ABI auditor.

All private executable bytes stay on the owner machine. Hosted CI may
run only --self-test against fake originals, never the retail binaries.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL = {
    "engine": "f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81",
    "server": "568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
}
FUNCTIONS = {
    "engine": [
        ("Engine original MessageEnd byte-size validator",0x2016A8C0,260,
         "da7c20a1e229b5dc36b0bad6329c5163563b9535305ddb25e2198f69d3d3c10b"),
        ("Engine ServerGameDLL003 factory acquisition witness",0x2015E04D,24,
         "75764fed68f6cc8f6a97aad4e556289c3272aabbb6af54a4633634a292d89318"),
    ],
    "server": [
        ("ServerGameDLL003::GetUserMessageInfo",0x221E7C80,81,
         "8c35de3ff69781c708df928862510e1c0ac14bfe879663a98abc61a254f43660"),
        ("Server registry ID-validity thunk",0x220227A0,5,
         "ec6c3f13a9d75f74eccb682487250154c24cc858d6a44c5acf257d0c401f950d"),
        ("Server registry name lookup",0x220224C0,62,
         "6284546a012d4604e32e234f6fddcfb31cbc10f927bd7b2fbea04ebf3c2808cd"),
        ("Server registry signed length lookup",0x22022760,49,
         "dccbdfe7701ddefdd37c76072ac78e670d930e45c5fd017ae4560b313d1f0d65"),
        ("ServerGameDLL003 CreateInterface factory thunk",0x221E7630,6,
         "None"),  # Independently verified opcode+vtable, not a guessed SHA
    ],
}
def rel32(va,b):
    if len(b)!=5 or b[0]!=0xe8:
        raise ValueError("not a direct x86 call")
    return (va+5+struct.unpack("<i",b[1:])[0])&0xffffffff

def audit(blobs):
    pe={}
    for name in ("engine","server"):
        binary=blobs[name]
        if hashlib.sha256(binary).hexdigest()!=ORIGINAL[name]:
            raise ValueError("whole "+name+" PE32 SHA-256 mismatch")
        image=PE(binary)
        if image.base!=({"engine":0x20000000,"server":0x22000000}[name]):
            raise ValueError("unexpected "+name+" PE32 base")
        for label,va,length,digest in FUNCTIONS[name]:
            code=image.read(va,length)
            if digest!="None" and hashlib.sha256(code).hexdigest()!=digest:
                raise ValueError("complete original function/window mismatch: "+label)
        pe[name]=image
    engine,server=pe["engine"],pe["server"]
    # Original engine acquires real ServerGameDLL003 through game DLL
    # CreateInterface and stores it in the same global used by the
    # engine message-end validator.
    assert engine.read(0x202C39A0,17)==b"ServerGameDLL003\0"
    assert engine.read(0x2015E04D,7)==bytes.fromhex("6a0068a0392c20")
    assert engine.read(0x2015E05A,5)==bytes.fromhex("a384443e20")
    assert engine.read(0x2016A8DB,6)==bytes.fromhex("8b0d84443e20")
    assert engine.read(0x2016A8FF,3)==bytes.fromhex("ff5270")
    # Validator calculates ceil(bitLength/8). The special registered
    # length -1 has a 255-byte cap; fixed sizes must match rounded byte
    # count, with neither branch comparing exact payload bits.
    assert engine.read(0x2016A92A,6)==bytes.fromhex("83c007c1f803")
    assert engine.read(0x2016A930,10)==bytes.fromhex("83f9ff752c3dff000000")
    assert engine.read(0x2016A961,2)==bytes.fromhex("3bc8")
    # Original static server game interface singleton + exact vtable.
    assert server.read(0x221E7630,6)==bytes.fromhex("b850065122c3")
    assert server.dword(0x22510650)==0x22442EFC
    assert server.dword(0x22442EFC+0x70)==0x221E7C80
    assert server.read(0x221E7C80,6)==bytes.fromhex("8b0d98b14d22")
    assert rel32(0x221E7C8C,server.read(0x221E7C8C,5))==0x220227A0
    assert rel32(0x221E7CA5,server.read(0x221E7CA5,5))==0x220224C0
    assert rel32(0x221E7CC0,server.read(0x221E7CC0,5))==0x22022760
    assert server.read(0x221E7CC9,2)==bytes.fromhex("8902")
    # 6-byte x86 ReadFromBuffer source is carried forward by Phase1801.
    assert engine.read(0x200FB986,2)==bytes.fromhex("6a08")
    return {
        "original_DLLs":2, "pinned_original_regions":len(FUNCTIONS["engine"])+len(FUNCTIONS["server"]),
        "interface":"ServerGameDLL003","message_info_vtable_byte_offset":0x70,
        "message_id_source":"server registry", "variable_length_sentinel":-1,
        "variable_max_bytes":255, "fixed_length_comparison":"ceil(payloadBits/8)",
    }

def self_test():
    assert rel32(0x1000,b"\xe8\x00\x00\x00\x00")==0x1005
    assert (1+7)//8==1 and (7+7)//8==1 and (8+7)//8==1
    assert (9+7)//8==2 and (2040+7)//8==255 and (2041+7)//8==256
    try:
        audit({"engine":b"MZ"+bytes(256),"server":b"MZ"+bytes(256)})
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1805 original-free source validator self-test and fake-PE rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--engine",type=Path)
    p.add_argument("--server",type=Path)
    args=p.parse_args()
    if not args.self_test and not(args.engine and args.server):
        p.error("specify --self-test or both --engine and --server")
    if args.self_test:self_test()
    if args.engine and args.server:
        print("PASS Phase1805 owner-private original engine/server ABI:",
              audit({"engine":args.engine.read_bytes(),"server":args.server.read_bytes()}))
