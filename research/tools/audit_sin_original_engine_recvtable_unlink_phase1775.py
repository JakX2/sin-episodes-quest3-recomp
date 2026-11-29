#!/usr/bin/env python3
"""Phase1775 exact 2006 PE32 engine indexed allocator and unlink audit.

Read-only --engine: complete 157/122-byte original method SHA and bounded
x86 field and call witnesses. Public --self-test uses invented instructions.
No allocator/free-slot reuse is enabled by this source-only proof.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_dll_interface_abi import PEImage

ENGINE_SHA='f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81'
ALLOCATOR_VA=0x20087290
ALLOCATOR_SIZE=157
ALLOCATOR_SHA='b64128c363fc001d8a747e26301009f6a0987fc27db1a2ebf7f25fea849b5bc8'
UNLINK_VA=0x200874D0
UNLINK_SIZE=122
UNLINK_SHA='052b900155581e9284e4a987bdf02557417fd65ea9a62c6de170f60a0152968d'
GROW_HELPER_VA=0x20087560

def need(ok:bool,why:str)->None:
    if not ok:raise ValueError('Phase1775 source engine: '+why)

def same(pe:PEImage,va:int,raw:bytes)->None:
    need(pe.at(va,len(raw))==raw,'original source instruction '+hex(va))

def call(pe:PEImage,site:int,target:int)->None:
    raw=pe.at(site,5)
    need(raw[0]==0xE8 and site+5+struct.unpack('<i',raw[1:])[0]==target,
         'original source call '+hex(site))

def verify(data:bytes)->dict:
    need(hashlib.sha256(data).hexdigest()==ENGINE_SHA,'original engine SHA mismatch')
    pe=PEImage(data)
    need(pe.base==0x20000000,'wrong PE32 base')
    for va,size,digest in ((ALLOCATOR_VA,ALLOCATOR_SIZE,ALLOCATOR_SHA),
                           (UNLINK_VA,UNLINK_SIZE,UNLINK_SHA)):
        need(pe.section_of(va)=='.text' and
             hashlib.sha256(pe.at(va,size)).hexdigest()==digest,
             'complete original method body changed '+hex(va))
        same(pe,va+size,b'\xCC'*3)
    # The append helper issues allocator and unlink back-to-back.
    call(pe,0x20086936,ALLOCATOR_VA)
    call(pe,0x2008693D,UNLINK_VA)
    # Allocation: free head (header+0x10) or next unused slot (+0x14).
    same(pe,0x20087294,b'\x66\x8B\x73\x10')
    same(pe,0x20087298,b'\x66\x81\xFE\xFF\xFF')
    same(pe,0x2008729F,b'\x0F\xB7\x43\x14')
    same(pe,0x200872A3,b'\x3B\x43\x04')
    call(pe,0x200872AD,GROW_HELPER_VA)
    same(pe,0x200872B2,b'\x66\x8B\x73\x14')
    same(pe,0x200872BE,b'\x66\x89\x4B\x14')
    same(pe,0x200872D4,b'\x8B\x03\x0F\xB7\xD6')
    same(pe,0x200872D9,b'\x66\x8B\x4C\xD0\x06')
    same(pe,0x200872DE,b'\x66\x89\x4B\x10')
    same(pe,0x200872ED,b'\x80\x7C\x24\x0C\x00')
    same(pe,0x200872F4,b'\x66\x89\x74\x10\x04')
    same(pe,0x200872FB,b'\x66\x89\x74\x08\x06')
    same(pe,0x2008730D,b'\x8D\x4C\x10\x04')
    same(pe,0x20087311,b'\x66\xC7\x01\xFF\xFF')
    # Unlink source: reject out-of-range index, or an already-self-linked
    # slot. Update head/tail, adjacent 16-bit indices, mark node self,
    # decrement the original short count field (+0x12).
    same(pe,0x200874D0,b'\x66\x3B\x5E\x14')
    same(pe,0x200874E1,b'\x66\x39\x5C\x01\x04')
    same(pe,0x200874F1,b'\x66\x81\xFF\xFF\xFF')
    same(pe,0x20087502,b'\x66\x89\x6C\xF9\x06')
    same(pe,0x2008750C,b'\x66\x89\x7E\x0C')
    same(pe,0x20087520,b'\x66\x89\x6C\xF9\x04')
    same(pe,0x20087526,b'\x66\x89\x18\x66\x89\x1A')
    same(pe,0x2008752C,b'\x66\x81\x46\x12\xFF\xFF')
    same(pe,0x20087537,b'\x66\x89\x4E\x0E')
    same(pe,0x2008753C,b'\x66\x89\x18\x66\x89\x1A')
    same(pe,0x20087542,b'\x66\x81\x46\x12\xFF\xFF')
    return {'status':'OWNER_ORIGINAL_ENGINE_INDEXED_ALLOCATOR_AND_UNLINK_AUTHENTICATED',
            'source_engine_sha256':ENGINE_SHA,
            'allocator_va':hex(ALLOCATOR_VA),
            'allocator_bytes':ALLOCATOR_SIZE,
            'allocator_sha256':ALLOCATOR_SHA,
            'unlink_va':hex(UNLINK_VA),
            'unlink_bytes':UNLINK_SIZE,
            'unlink_sha256':UNLINK_SHA,
            'next_free_index_header_offset':0x10,
            'highwater_index_header_offset':0x14,
            'capacity_header_offset':0x04,
            'source_node_stride':8,
            'source_node_prev_offset':4,
            'source_node_next_offset':6,
            'retail_allocator_enabled':False}

def self_test()->None:
    # Invented CALL and identity refusal, intentionally not pretending to
    # exercise the original PE instruction bodies in public CI.
    origin,target=0x10001000,0x10002100
    raw=b'\xE8'+struct.pack('<i',target-origin-5)
    class Mock:
        def __init__(self,x:bytes):self.x=x
        def at(self,addr:int,n:int)->bytes:return self.x[:n]
    call(Mock(raw),origin,target)
    for i in range(len(raw)):
        changed=bytearray(raw);changed[i]^=1
        try:call(Mock(changed),origin,target)
        except ValueError:pass
        else:raise AssertionError('mutated CALL accepted')
    try:verify(b'fabricated original engine')
    except ValueError:pass
    else:raise AssertionError('wrong source SHA accepted')
    print('PASS Phase1775 invented x86 CALL mutation and owner-original SHA refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--engine',type=Path)
    p.add_argument('--self-test',action='store_true')
    a=p.parse_args()
    need(a.self_test or a.engine is not None,'supply --self-test or owner --engine')
    if a.self_test:self_test()
    if a.engine is not None:
        import json
        print(json.dumps(verify(a.engine.read_bytes()),indent=2,sort_keys=True))
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print('FAIL Phase1775: '+str(error),file=sys.stderr)
        sys.exit(1)
