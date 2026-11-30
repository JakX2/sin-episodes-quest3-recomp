#!/usr/bin/env python3
"""Owner-only, read-only PE32 ClientActive interface-boundary witness.

Does not load, execute, patch, disassemble, copy or publish game DLL bytes.
Requires caller-provided expected whole-file SHA-256. Defaults contain no
proprietary offsets, addresses, bytes, or game-binary-derived signatures.
"""
from __future__ import annotations

import argparse
import hashlib
import pathlib
import struct


class ProbeError(ValueError):
    pass


def need(condition: bool, message: str) -> None:
    if not condition:
        raise ProbeError(message)


def u16(blob: bytes, pos: int) -> int:
    need(0 <= pos <= len(blob) - 2, 'truncated u16')
    return struct.unpack_from('<H', blob, pos)[0]


def u32(blob: bytes, pos: int) -> int:
    need(0 <= pos <= len(blob) - 4, 'truncated u32')
    return struct.unpack_from('<I', blob, pos)[0]


class PE32:
    def __init__(self, blob: bytes):
        need(len(blob) >= 0x200 and len(blob) <= 64 * 1024 * 1024,
             'unsupported PE file size')
        need(blob[:2] == b'MZ', 'missing MZ signature')
        pe = u32(blob, 0x3c)
        need(pe >= 0x40 and pe + 24 <= len(blob) and blob[pe:pe+4] == b'PE\x00\x00',
             'invalid PE header')
        need(u16(blob, pe+4) == 0x14c, 'not x86 PE32')
        count = u16(blob, pe+6)
        opt_size = u16(blob, pe+20)
        opt = pe+24
        need(opt_size >= 0x60 and opt+opt_size <= len(blob)
             and u16(blob, opt) == 0x10b, 'not PE32 optional header')
        self.base = u32(blob, opt+28)
        need(0 < count <= 96, 'invalid section count')
        self.blob = blob
        self.sections: dict[str, tuple[int,int,int]] = {}
        for i in range(count):
            at = opt+opt_size+i*40
            need(at+40 <= len(blob), 'truncated section table')
            rawname = blob[at:at+8]
            name = rawname.split(b'\x00',1)[0].decode('ascii','replace')
            _virtual_size, rva, raw_size, fileoff = struct.unpack_from('<IIII',blob,at+8)
            if name in ('.text','.rdata','.data'):
                need(name not in self.sections and raw_size > 0 and
                     fileoff + raw_size <= len(blob), 'invalid required section')
                self.sections[name] = (self.base+rva,fileoff,raw_size)
        need(all(name in self.sections for name in ('.text','.rdata','.data')),
             'required PE32 section missing')

    def view(self, va: int, n: int, section: str) -> bytes:
        start, off, size = self.sections[section]
        need(n>=0 and va>=start and va-start <= size and n <= size-(va-start),
             'address outside pinned PE32 '+section)
        at = off+(va-start)
        return self.blob[at:at+n]

    def va_of(self, off: int, section: str) -> int:
        start,fileoff,size=self.sections[section]
        need(fileoff <= off < fileoff+size, 'offset outside '+section)
        return start+(off-fileoff)

    def region(self, section: str) -> tuple[bytes,int]:
        start,off,size=self.sections[section]
        return self.blob[off:off+size],off


def validate(blob: bytes, expected_sha256: str) -> None:
    need(len(expected_sha256)==64 and
         all(c in '0123456789abcdefABCDEF' for c in expected_sha256),
         'whole-file SHA-256 must be 64 hex digits')
    need(hashlib.sha256(blob).hexdigest()==expected_sha256.lower(),
         'whole-file SHA-256 mismatch; owner file not authenticated')
    pe=PE32(blob)
    symbol=b'ServerGameClients003\x00'
    rdata,rdata_off=pe.region('.rdata')
    need(rdata.count(symbol)==1, 'ServerGameClients003 name missing or ambiguous')
    symbol_off=rdata_off+rdata.index(symbol)
    symbol_va=pe.va_of(symbol_off,'.rdata')

    # The public Source-era interface registry construction takes two
    # immediate 32-bit pointers: version name and factory function. No
    # original 2006 code bytes or binary-derived offsets are embedded.
    text,text_off=pe.region('.text')
    signature=b'\x68'+struct.pack('<I',symbol_va)
    need(text.count(signature)==1, 'interface registration reference not unique')
    registration=text.index(signature)
    need(registration+21<=len(text) and
         text[registration+5]==0x68 and text[registration+10]==0xb9 and
         text[registration+15]==0xe8 and text[registration+20]==0xc3,
         'unsupported interface-registration constructor shape')
    factory_va=u32(text,registration+6)
    factory=pe.view(factory_va,6,'.text')
    need(factory[:1]==b'\xb8' and factory[5:]==b'\xc3',
         'factory is not a minimal pointer-returning x86 stub')
    instance_va=u32(factory,1)
    vtable_va=u32(pe.view(instance_va,4,'.data'),0)
    for i in range(4):
        method_va=u32(pe.view(vtable_va+i*4,4,'.rdata'),0)
        pe.view(method_va,1,'.text')
    clientactive_va=u32(pe.view(vtable_va+8,4,'.rdata'),0)
    next_method_va=u32(pe.view(vtable_va+12,4,'.rdata'),0)
    # For this SHA-attested owner image, slot3 begins AFTER slot2. Do not
    # accept RET 8 from a later unrelated function as slot2's epilogue.
    need(clientactive_va < next_method_va and
         next_method_va-clientactive_va <= 128,
         'ClientActive method span not bounded by the next vtable method')
    method=pe.view(clientactive_va,next_method_va-clientactive_va,'.text')
    # Public IServerGameClients003's third virtual has two explicit x86
    # DWORD arguments. Require a unique RET 8 followed by padding.
    need(method.count(b'\xc2\x08\x00\xcc')==1,
         'ClientActive slot2 has no unique two-argument epilogue')


def synthetic_pe32() -> bytes:
    base=0x10000000
    b=bytearray(0x1000)
    b[:2]=b'MZ'
    struct.pack_into('<I',b,0x3c,0x80)
    b[0x80:0x84]=b'PE\x00\x00'
    struct.pack_into('<H',b,0x84,0x14c)
    struct.pack_into('<H',b,0x86,3)
    struct.pack_into('<H',b,0x94,0xe0)
    struct.pack_into('<H',b,0x98,0x10b)
    struct.pack_into('<I',b,0x98+28,base)
    for i,(name,rva,off) in enumerate((('.text',0x1000,0x400),
                                       ('.rdata',0x2000,0x800),
                                       ('.data',0x3000,0xc00))):
        at=0x178+i*40
        b[at:at+8]=name.encode('ascii').ljust(8,b'\x00')
        struct.pack_into('<IIII',b,at+8,0x400,rva,0x400,off)
    nameva=base+0x2040
    b[0x840:0x840+len(b'ServerGameClients003\x00')]=b'ServerGameClients003\x00'
    # Generic test-only static registration, factory and object graph.
    b[0x450:0x465]=(b'\x68'+struct.pack('<I',nameva)+
                     b'\x68'+struct.pack('<I',base+0x1100)+
                     b'\xb9'+struct.pack('<I',base+0x3020)+
                     b'\xe8\x00\x00\x00\x00\xc3')
    b[0x500:0x506]=b'\xb8'+struct.pack('<I',base+0x3020)+b'\xc3'
    struct.pack_into('<I',b,0xc20,base+0x2060)
    for i,va in enumerate((base+0x1140,base+0x1160,base+0x1180,base+0x11c0)):
        struct.pack_into('<I',b,0x860+4*i,va)
    b[0x580:0x5a4]=b'\x90'*32+b'\xc2\x08\x00\xcc'
    return bytes(b)


def self_test() -> None:
    b=synthetic_pe32()
    digest=lambda v:hashlib.sha256(v).hexdigest()
    validate(b,digest(b))
    def must_fail(blob: bytes, sha: str):
        try:validate(blob,sha)
        except ProbeError:return
        raise AssertionError('unsafe synthetic PE accepted')
    must_fail(b,'0'*64)
    for at,byte in ((0x580+32,0x90),(0x860+8,0),(0x840,0),
                    (0x450,0),(0x505,0)):
        corrupted=bytearray(b)
        corrupted[at]=byte
        must_fail(bytes(corrupted),digest(bytes(corrupted)))
    # A RET 8 in a different virtual method must not be accepted as
    # ClientActive's own epilogue even when it lies within 128 bytes.
    wrong_method=bytearray(b)
    wrong_method[0x580+32]=0x90
    wrong_method[0x5c0:0x5c4]=b'\xc2\x08\x00\xcc'
    must_fail(bytes(wrong_method),digest(bytes(wrong_method)))
    aliased_next=bytearray(b)
    struct.pack_into('<I',aliased_next,0x860+12,0x10000000+0x1180)
    must_fail(bytes(aliased_next),digest(bytes(aliased_next)))
    print('PASS owner-original ClientActive PE32 read-only preflight synthetic negatives')


def main() -> None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test',action='store_true')
    parser.add_argument('--server',type=pathlib.Path,
                        help='local original server.dll path, never uploaded')
    parser.add_argument('--sha256',help='expected whole-file owner SHA-256')
    args=parser.parse_args()
    if args.self_test:
        self_test()
        return
    if args.server is None or args.sha256 is None:
        parser.error('both --server and --sha256 are required')
    try:
        validate(args.server.read_bytes(),args.sha256)
    except (OSError,ProbeError) as e:
        parser.exit(2,'FAIL read-only owner ClientActive preflight: '+str(e)+'\n')
    print('PASS SHA-authenticated owner ServerGameClients003 slot2 static PE32 preflight; no game code executed')


if __name__=='__main__':
    main()
