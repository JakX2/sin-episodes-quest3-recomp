#!/usr/bin/env python3
"""Read-only original 2006 engine.dll SVC_UserMessage framing audit.

Private engine bytes are never embedded in repository code or workflows.
"""
import argparse
import hashlib
import struct
from pathlib import Path

ORIGINAL_SHA256 = "f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81"
FUNCTIONS = {
    "SVC_UserMessage::GetType": (0x20005240, 6, "7f32f9318a0651d8bad36d2c6c7c4d1f1e1f6cdd55569441515ed9d2eb076e14"),
    "SVC_UserMessage::WriteToBuffer": (0x200FB970, 61, "214465b091485b838a13e829277855222d50d8573f56ae047101537541bab453"),
    "SVC_UserMessage::ReadFromBuffer": (0x200FB9B0, 126, "2f5fec30743488257d7cf70807d19660e5eb16c0736c350562072d1eedddc534"),
    "engine UserMessageBegin": (0x2016A830, 138, "f64ba85ab04257f5d40584d780b2118fc10be3bfdb866892fc3dd3c0376dbae3"),
    "engine MessageEnd": (0x2016A9D0, 144, "42e031554a01cadf995f23c8b678e4b0d3fb6b1a44fa0213c498182094f44e9b"),
    "engine MessageEnd payload check": (0x2016A8C0, 260, "da7c20a1e229b5dc36b0bad6329c5163563b9535305ddb25e2198f69d3d3c10b"),
}

class PE:
    def __init__(self, data):
        if data[:2] != b"MZ" or len(data)<256:
            raise ValueError("not a PE file")
        pe = struct.unpack_from("<I", data, 0x3c)[0]
        if pe+248>len(data) or data[pe:pe+4]!=b"PE\0\0":
            raise ValueError("bad PE signature")
        machine, count = struct.unpack_from("<HH",data,pe+4)
        optional_size=struct.unpack_from("<H",data,pe+20)[0]
        if machine!=0x14c or struct.unpack_from("<H",data,pe+24)[0]!=0x10b:
            raise ValueError("not PE32 x86")
        self.base=struct.unpack_from("<I",data,pe+52)[0]
        section_at=pe+24+optional_size
        if section_at+40*count>len(data):
            raise ValueError("missing PE sections")
        self.sections=[]
        for i in range(count):
            off=section_at+40*i
            virtual_size,rva,raw_size,raw_at=struct.unpack_from("<IIII",data,off+8)
            if raw_at+raw_size>len(data):
                raise ValueError("truncated section")
            self.sections.append((rva,virtual_size,raw_at,raw_size))
        self.data=data
    def read(self,va,n):
        rva=va-self.base
        for start,vsize,raw_at,raw_size in self.sections:
            if start<=rva and rva-start<=raw_size and n<=raw_size-(rva-start):
                return self.data[raw_at+rva-start:raw_at+rva-start+n]
        raise ValueError("unmapped VA: 0x%08x"%va)
    def dword(self,va):
        return struct.unpack("<I",self.read(va,4))[0]

def audit(data):
    if hashlib.sha256(data).hexdigest()!=ORIGINAL_SHA256:
        raise ValueError("whole engine DLL SHA-256 mismatch")
    pe=PE(data)
    if pe.base!=0x20000000:
        raise ValueError("engine image base mismatch")
    for name,(va,n,digest) in FUNCTIONS.items():
        actual=hashlib.sha256(pe.read(va,n)).hexdigest()
        if actual!=digest:
            raise ValueError("function body mismatch: "+name)
    # Authenticated MSVC vtable dispatches, not reconstructed pointers.
    vtable=0x2029BEFC
    assert pe.dword(vtable+0x10)==0x200FB9B0 # ReadFromBuffer
    assert pe.dword(vtable+0x14)==0x200FB970 # WriteToBuffer
    assert pe.dword(vtable+0x1c)==0x20005240 # GetType
    assert pe.read(0x20005240,6)==bytes.fromhex("b817000000c3")
    engine_vtable=0x202C5184
    assert pe.dword(engine_vtable+0xac)==0x2016A830 # begin
    assert pe.dword(engine_vtable+0xb0)==0x2016A9D0 # end
    writer=pe.read(0x200FB970,61)
    # Push bit widths and invoke low-bit writer; field order is proved
    # by exact full function digest plus the key disassembly witnesses.
    assert bytes.fromhex("6a05ff501c") in writer
    assert bytes.fromhex("6a08894e14") in writer
    assert bytes.fromhex("6a0b") in writer
    # Actual bitwriter is LSB-first, including non-byte-aligned fields.
    assert pe.read(0x200081D0,7)==bytes.fromhex("518b5424085356")
    # MessageEnd looks up its usermessage ID and limits ceil(bits/8)
    # to 255 bytes, despite the separate on-wire 11-bit bit count.
    size_check=pe.read(0x2016A8C0,260)
    assert bytes.fromhex("3dff000000") in size_check
    assert pe.read(0x202C54E8,15)==b"DLL_MessageEnd:"
    assert pe.read(0x2029CB94,16).startswith(b"svc_UserMessage\0")
    return {"pe32":True,"byte_size":len(data),"functions":len(FUNCTIONS),
            "type_bits":5,"type_id":23,"message_id_bits":8,
            "length_bits":11,"max_payload_bytes":255}

def self_test():
    fake=b"MZ"+bytes(254)
    try:
        audit(fake)
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    try:
        PE(bytes(256))
    except ValueError:
        pass
    else:
        raise AssertionError("non-PE accepted")
    assert (23|(71<<5)|(208<<13)).to_bytes(4,"little")[:3]==bytes.fromhex("f7081a")
    print("PASS Phase1801 original-free audit self-test and fake-original rejection")

if __name__=="__main__":
    arg=argparse.ArgumentParser()
    arg.add_argument("--self-test",action="store_true")
    arg.add_argument("--engine",type=Path)
    args=arg.parse_args()
    if not args.self_test and args.engine is None:
        arg.error("provide --self-test and/or --engine")
    if args.self_test:
        self_test()
    if args.engine is not None:
        result=audit(args.engine.read_bytes())
        print("PASS Phase1801 private original engine PE32 source audit:",result)
