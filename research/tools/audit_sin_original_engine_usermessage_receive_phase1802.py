#!/usr/bin/env python3
"""Read-only authenticated 2006 PE32 engine/client incoming-message audit.

Public CI includes NO original DLL; --self-test rejects fake originals.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SHA = {
    "engine": "f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81",
    "client": "6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
}
FUNCTIONS = {
    "engine": {
        "SVC_UserMessage::ReadFromBuffer": (0x200FB9B0,126,"2f5fec30743488257d7cf70807d19660e5eb16c0736c350562072d1eedddc534"),
        "SVC_UserMessage::Process": (0x20005260,12,"009bff498d41be5e265a3e77a4ae4852a37cbf3f6c610fca459f38d327071cbf"),
        "client state receive": (0x20123FA0,58,"5e9daddd949c8e629e2c597037bdd12fd00188977a470d6425f9b3f41a335818"),
    },
    "client": {
        "DispatchUserMessage wrapper": (0x240FDCD0,11,"752dd88167675a6869a69faa54642e41edc189b731f89cbeee02e660449992ef"),
        "registry dispatcher": (0x241D0000,217,"d4787460e846e3dc15fa05d6ae377a0a31e8635f666fc70ae06d212a0234fbdb"),
        "named callback registration": (0x241CFF70,135,"45f4353a22f774025319241dfd9cdf9b7bf576593c49ea7c4910b304c173a21d"),
        "DDDecisionMade registrations": (0x241FAC90,234,"e8d18d75c634b4e3a479db3d9e63b0af21ad666a95730183fbfd7c304b01b10e"),
        "DDDecisionMade callback thunk": (0x241FAC60,16,"dcf7d0e10866bf9fbdf977cbc85b89a9b1e6ee994969b6c66a1e2a6efe0a5c99"),
    },
}
def call_target(pe, va):
    assert pe.read(va,1)==b"\xe8", "expected original rel32 call"
    offset=struct.unpack("<i",pe.read(va+1,4))[0]
    return (va+5+offset)&0xffffffff

def audit(originals):
    images={}
    for name in ("engine","client"):
        if hashlib.sha256(originals[name]).hexdigest()!=ORIGINAL_SHA[name]:
            raise ValueError("whole "+name+" DLL SHA-256 mismatch")
        pe=PE(originals[name])
        if pe.base!=({"engine":0x20000000,"client":0x24000000}[name]):
            raise ValueError("unexpected PE32 image base")
        for label,(va,n,expected) in FUNCTIONS[name].items():
            if hashlib.sha256(pe.read(va,n)).hexdigest()!=expected:
                raise ValueError("original function mismatch: "+label)
        images[name]=pe
    e=images["engine"];c=images["client"]
    # Independent original vtable witnesses.
    assert e.dword(0x2029BEFC+0x0C)==0x20005260
    assert c.dword(0x24296CF0)==0x240FDCD0
    assert e.read(0x20005268,3)==bytes.fromhex("ff5258")
    assert e.read(0x20123FB5,6)==bytes.fromhex("ff9084000000")
    assert c.read(0x240FDCD0,7)==bytes.fromhex("8b0da8103024e9")
    # Count check, 24-byte entry stride, callback descriptor, callback
    # table and CDECL callback loop with independent 24-byte reader.
    assert c.read(0x241D000F,3)==bytes.fromhex("3b4114")
    assert c.read(0x241D001C,4)==bytes.fromhex("8d144057")
    assert c.read(0x241D0020,4)==bytes.fromhex("8b7cd614")
    assert c.read(0x241D0041,3)==bytes.fromhex("8b5714")
    assert bytes.fromhex("ff14b0") in c.read(0x241D0074,53)
    # Exact original client registered NAME and CDECL callback pointer.
    assert c.read(0x242ADFAC,15)==b"DDDecisionMade\0"
    assert c.read(0x241FACF9,16)==bytes.fromhex("8b0da81030246860ac1f2468acdf2a24")
    assert call_target(c,0x241FAD09)==0x241CFF70
    assert call_target(c,0x241FAC6A)==0x241FAB10
    # Close the loader-to-receive path: the ORIGINAL engine requests
    # VClient011 through the client's original CreateInterface factory.
    # Its client-global at 0x203E4010 is the SAME pointer later used
    # by the source user-message handler at 0x20123FA0.
    assert e.read(0x202A0E68,11)==b"VClient011\0"
    assert c.read(0x24296E28,11)==b"VClient011\0"
    assert e.read(0x20023C8D,19)==bytes.fromhex(
        "6a0068680e2a20ffd083c40885c0a310403e20")
    assert e.read(0x20123FA0,6)==bytes.fromhex("8b0d10403e20")
    # Original client static InterfaceReg initializer for VClient011
    # binds 0x240FD840; its thunk returns singleton 0x242FA4B8,
    # whose original vptr is 0x24296C6C and slot +0x84 is the
    # authenticated 0x240FDCD0 message dispatcher.
    assert c.read(0x24268300,15)==bytes.fromhex(
        "68286e29246840d80f24b9f0f73324")
    assert c.read(0x240FD840,6)==bytes.fromhex("b8b8a42f24c3")
    assert c.dword(0x242FA4B8)==0x24296C6C
    assert c.dword(0x24296C6C+0x84)==0x240FDCD0
    # Actual source retains a 6-DWORD bf_read snapshot, then advances
    # the enclosing reader by the payload BIT count.
    assert e.read(0x200FB9D0,3)==bytes.fromhex("83c718")
    assert e.read(0x200FB9F4,3)==bytes.fromhex("894f14")
    assert e.read(0x200FBA24,8)==bytes.fromhex("5f894e0cb0015ec2")
    return {"original_PE32s":2,"whole_function_SHA256s":8,
            "reader_copy_bytes":24,"entry_stride_bytes":24,
            "DD_callback":"0x241FAC60"}

def self_test():
    try:
        audit({"engine":b"MZ"+bytes(254),"client":b"MZ"+bytes(254)})
    except ValueError as exc:
        assert "whole engine DLL SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    try:
        PE(bytes(256))
    except ValueError:
        pass
    else:
        raise AssertionError("non-PE accepted")
    assert (0x240FDCD0).to_bytes(4,"little")==bytes.fromhex("d0dc0f24")
    print("PASS Phase1802 private-original reject and synthetic source self-test")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--engine",type=Path)
    parser.add_argument("--client",type=Path)
    a=parser.parse_args()
    if not a.self_test and not (a.engine and a.client):
        parser.error("provide --self-test and/or --engine AND --client")
    if a.self_test:self_test()
    if a.engine and a.client:
        print("PASS Phase1802 original PE32 read-only source audit:",
              audit({"engine":a.engine.read_bytes(),"client":a.client.read_bytes()}))
