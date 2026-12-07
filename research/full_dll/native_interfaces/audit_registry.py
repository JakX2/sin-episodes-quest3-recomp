#!/usr/bin/env python3
"""Verify the six authenticated retail CreateInterface exports without publishing bytes."""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = (
    ("SE1/bin/server.dll", "568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650", 0x221fb5f0, 0x22573c5c),
    ("SE1/bin/client.dll", "6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d", 0x24164180, 0x24369378),
    ("bin/engine.dll", "f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81", 0x200cc100, 0x203e4370),
    ("bin/FileSystem_Steam.dll", "1a1675fa4b459df19f95a85ea9059eecea01f7862d2b153051385171da79d14b", 0x1000e160, 0x1001f60c),
    ("bin/MaterialSystem.dll", "0ea7728377d086182e1b65f1fd487e9fd8be774f3d609580ddb87a12f0274810", 0x100236b0, 0x1006fd90),
    ("bin/SoundEmitterSystem.dll", "8c92cdc58f366cde07a1e14b8d95bfc36abdb552242508993189479faa79dba5", 0x2c001230, 0x2c01cc40),
)
NORMALIZED = "73f7148361c59a22a203920e1cfb5c8d635382548c53a1855c6bbca72dd84fe2"

def require(condition, message):
    if not condition:
        raise ValueError(message)

class PE:
    def __init__(self, path, digest):
        self.data = path.read_bytes()
        require(hashlib.sha256(self.data).hexdigest() == digest, f"Unexpected DLL hash: {path}")
        pe = self.u32(0x3c)
        require(self.data[:2] == b"MZ" and self.data[pe:pe+4] == b"PE\0\0", "Not PE")
        require(self.u16(pe+4) == 0x14c, "Not x86")
        optional = pe+24
        require(self.u16(optional) == 0x10b, "Not PE32")
        self.base = self.u32(optional+28)
        self.dirs = optional+96
        sec = optional+self.u16(pe+20)
        self.sections = [struct.unpack_from("<IIII",self.data,sec+40*i+8)
                         for i in range(self.u16(pe+6))]

    def u16(self, offset):
        return struct.unpack_from("<H",self.data,offset)[0]

    def u32(self, offset):
        return struct.unpack_from("<I",self.data,offset)[0]

    def read(self, rva, size):
        for _, va, raw_size, raw_offset in self.sections:
            if va <= rva and rva+size <= va+raw_size:
                off = raw_offset+rva-va
                result = self.data[off:off+size]
                require(len(result)==size,"Truncated section")
                return result
        raise ValueError(f"Unmapped RVA {rva:#x}")

    def directory(self, i):
        return struct.unpack_from("<II",self.data,self.dirs+8*i)

    def word(self, rva):
        return struct.unpack("<I",self.read(rva,4))[0]

    def create_interface(self):
        rva,size = self.directory(0)
        _,_,_,_,_,_,nf,nn,ft,nt,ot = struct.unpack("<IIHHIIIIIII",self.read(rva,40))
        target = b"CreateInterface\0"
        for i in range(nn):
            name = self.word(nt+4*i)
            if self.read(name,len(target)) != target:
                continue
            idx = struct.unpack("<H",self.read(ot+2*i,2))[0]
            require(idx<nf,"Invalid export ordinal")
            address = self.word(ft+4*idx)
            require(not rva <= address < rva+size,"Forwarded export")
            return address
        raise ValueError("CreateInterface not exported")

    def has_highlow(self, target):
        rva,size = self.directory(5)
        offset = 0
        while offset+8 <= size:
            page,block = struct.unpack("<II",self.read(rva+offset,8))
            require(block>=8 and block%2==0 and offset+block<=size,"Invalid relocation block")
            entries = self.read(rva+offset+8,block-8)
            for (entry,) in struct.iter_unpack("<H",entries):
                if entry>>12==3 and page+(entry&0xfff)==target:
                    return True
            offset += block
        return False

def main(root):
    for rel,digest,entry,head in EXPECTED:
        path = root/rel
        if not path.is_file():
            path = root/Path(rel).name
        pe = PE(path,digest)
        rva = pe.create_interface()
        require(pe.base+rva==entry,"Wrong export address")
        b = pe.read(rva,114)
        require(pe.has_highlow(rva+5),"Missing registry-head relocation")
        require(struct.unpack_from("<I",b,5)[0]==head,"Wrong registry-head address")
        normalized = b[:5]+bytes(4)+b[9:]
        require(hashlib.sha256(normalized).hexdigest()==NORMALIZED,"Unexpected lookup implementation")
        print(f"{path.name}: {entry:#010x}, registry {head:#010x}, normalized body matches")
    print("Six authenticated CreateInterface exports match")

if __name__ == "__main__":
    if len(sys.argv)!=2:
        raise SystemExit("usage: audit_registry.py GAME_ROOT_OR_FLAT_DLL_DIRECTORY")
    main(Path(sys.argv[1]))
