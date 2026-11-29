#!/usr/bin/env python3
"""Read-only Phase1803 original 2006 PE32 paired DDDecisionMade source audit.

Only complete SHA-256 fingerprints and short x86 opcode witnesses are
published. Private original server.dll/client.dll are never committed.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_HASH = {
    "server":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
    "client":"6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
}
ORIGINAL = {
    "server":{
        "base":0x22000000,
        "callsite":0x222CFE96,
        "call_sha":"1444b045df1a6700f95178cf49719fab54acfe088654fca0cfb312d9c598c870",
        "nameVA":0x2245CA7C,
        "registryGlobal":0x224DB198,
        "registerVA":0x220229A0,
        "registerSHA":"d99368e6fec6bb5dd5e69d0ce529ffd7714e1ddc43e41b16115f945770958101",
        "allocPushVA":0x220229EF,
        "storeLengthVA":0x22022A1A,
        "storeNameVA":0x22022A1C,
        "slotStoreVA":0x22022A47,
    },
    "client":{
        "base":0x24000000,
        "callsite":0x2420F8E6,
        "call_sha":"851564870ef542771365534941e0ba1cb4973ac64c4e565dad7e5ee2af9d6871",
        "nameVA":0x242ADFAC,
        "registryGlobal":0x243010A8,
        "registerVA":0x241D0280,
        "registerSHA":"83936db6e01de173dcc9496262ad5a2747f016ebd82377dd1dbbdd13151360f0",
        "allocPushVA":0x241D02CF,
        "storeLengthVA":0x241D02FA,
        "storeNameVA":0x241D02FC,
        "slotStoreVA":0x241D0327,
    },
}
def rel32(va, operand):
    assert len(operand)==5 and operand[0]==0xe8
    return (va+5+struct.unpack("<i",operand[1:])[0])&0xffffffff

def audit(blobs):
    count=0
    for side,spec in ORIGINAL.items():
        data=blobs[side]
        if hashlib.sha256(data).hexdigest()!=ORIGINAL_HASH[side]:
            raise ValueError("whole original "+side+" DLL SHA-256 mismatch")
        pe=PE(data)
        if pe.base!=spec["base"]:
            raise ValueError("wrong original "+side+" image base")
        call=pe.read(spec["callsite"],18)
        if hashlib.sha256(call).hexdigest()!=spec["call_sha"]:
            raise ValueError("original "+side+" callsite SHA mismatch")
        original=pe.read(spec["registerVA"],181)
        if hashlib.sha256(original).hexdigest()!=spec["registerSHA"]:
            raise ValueError("original "+side+" register body SHA mismatch")
        assert call[:2]==b"\x8b\x0d" # mov ECX,[registry_global]
        assert struct.unpack_from("<I",call,2)[0]==spec["registryGlobal"]
        assert call[6:8]==b"\x6a\xff" # 32-bit push -1
        assert call[8]==0x68 # push address of DDDecisionMade name
        assert struct.unpack_from("<I",call,9)[0]==spec["nameVA"]
        assert rel32(spec["callsite"]+13,call[13:18])==spec["registerVA"]
        assert pe.read(spec["nameVA"],15)==b"DDDecisionMade\0"
        assert pe.read(spec["allocPushVA"],2)==b"\x6a\x1c"
        assert pe.read(spec["storeLengthVA"],2)==b"\x89\x07"
        assert pe.read(spec["storeNameVA"],3)==b"\x89\x5f\x04"
        assert pe.read(spec["slotStoreVA"],4)==b"\x89\x7c\xca\x14"
        # Both x86 registration functions read the second argument at
        # [esp+0x20] then write it to the descriptor's first DWORD.
        assert b"\x8b\x44\x24\x20" in original
        # All five original 4-byte fields +8..+24 are zero-initialized.
        for offset in (8,12,16,20,24):
            assert b"\x89\x78"+bytes([offset]) in original
        assert original[-3:]==b"\xc2\x08\x00" # callee cleans two args
        count+=2
    return {"whole_original_DLLs":2,"original_regions_SHA256":count,
            "original_registration_length":-1,
            "descriptor_size_bytes":28,"registry_slot_stride_bytes":24,
            "name":"DDDecisionMade"}

def self_test():
    assert rel32(0x1000,b"\xe8\x00\x00\x00\x00")==0x1005
    assert rel32(0x1005,b"\xe8\xfb\xff\xff\xff")==0x1005
    fake={"server":b"MZ"+bytes(254),"client":b"MZ"+bytes(254)}
    try:
        audit(fake)
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    assert b"DDDecisionMade\0".__len__()==15
    print("PASS Phase1803 original-free paired-register callsite self-test, counterfeit rejection")

if __name__=="__main__":
    args=argparse.ArgumentParser()
    args.add_argument("--self-test",action="store_true")
    args.add_argument("--server",type=Path)
    args.add_argument("--client",type=Path)
    opt=args.parse_args()
    if not opt.self_test and not (opt.server and opt.client):
        args.error("specify --self-test or both --server and --client")
    if opt.self_test:self_test()
    if opt.server and opt.client:
        print("PASS Phase1803 private original PE32 paired DDDecisionMade registration:",
              audit({"server":opt.server.read_bytes(),
                     "client":opt.client.read_bytes()}))
