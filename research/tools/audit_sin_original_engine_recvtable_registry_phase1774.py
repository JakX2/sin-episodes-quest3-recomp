#!/usr/bin/env python3
"""Phase1774: authenticate the original engine's RecvTable linked-list append.

Owner-original --engine requires unchanged 2006 PE32 engine.dll. Only
whole-function SHA, source call targets, exact 8-byte/16-bit list fields and
read-only instruction witnesses are inspected. No commercial bytes emitted.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_dll_interface_abi import PEImage

ENGINE_SHA='f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81'
HELPER_VA=0x20086930
HELPER_SIZE=102
HELPER_SHA='8e87f3939f7b13cc218bc3ae6d0f8ab43689519fcb58276e359794221a05645e'
REGISTRY_VA=0x202FDC48
SOURCE_SENTINEL=0xFFFF

def need(ok:bool,reason:str)->None:
    if not ok:raise ValueError('Phase1774 source engine: '+reason)

def same(pe:PEImage,va:int,raw:bytes)->None:
    need(pe.at(va,len(raw))==raw,'instruction witness mismatch '+hex(va))

def call(pe:PEImage,from_va:int,target:int)->None:
    instruction=pe.at(from_va,5)
    need(instruction[0]==0xE8 and
         from_va+5+struct.unpack('<i',instruction[1:])[0]==target,
         'original x86 CALL target mismatch '+hex(from_va))

def verify(data:bytes)->dict:
    need(hashlib.sha256(data).hexdigest()==ENGINE_SHA,
         'whole original 2006 engine SHA changed')
    pe=PEImage(data)
    need(pe.base==0x20000000,'wrong original engine PE32 image base')
    need(pe.section_of(HELPER_VA)=='.text' and
         hashlib.sha256(pe.at(HELPER_VA,HELPER_SIZE)).hexdigest()==HELPER_SHA,
         '102-byte tail-insert function changed')
    same(pe,HELPER_VA+HELPER_SIZE,b'\xCC'*10)
    # The RecvTable recursive walker marks flag before calling this
    # helper with EAX pointing at the static engine list descriptor and
    # its pushed argument a pointer-to-pointer to the current RecvTable.
    same(pe,0x20085659,b'\xB8'+struct.pack('<I',REGISTRY_VA))
    same(pe,0x2008565E,b'\xC6\x46\x11\x01')
    call(pe,0x20085662,HELPER_VA)
    same(pe,0x20086930,b'\x53\x56\x6A\x00\x8B\xF0')
    call(pe,0x20086936,0x20087290) # not reconstructed allocator
    call(pe,0x2008693D,0x200874D0) # not reconstructed unlink helper
    # 3 doublings transform a zero-extended 16-bit list index into
    # a stride of 8 bytes. Slot +4 and +6 are 16-bit prev/next.
    same(pe,0x20086944,b'\x0F\xB7\xCB\x03\xC9\x03\xC9\x03\xC9')
    same(pe,0x2008694F,b'\x66\xC7\x40\x06\xFF\xFF')
    same(pe,0x20086955,b'\x66\x8B\x56\x0E')
    same(pe,0x20086959,b'\x66\x89\x50\x04')
    same(pe,0x2008695D,b'\x66\x89\x5E\x0E')
    same(pe,0x20086965,b'\x66\x3D\xFF\xFF')
    same(pe,0x2008696B,b'\x66\x89\x5E\x0C')
    same(pe,0x20086971,b'\x8B\x16\x0F\xB7\xC0')
    same(pe,0x20086976,b'\x66\x89\x5C\xC2\x06')
    same(pe,0x2008697B,b'\x66\x83\x46\x12\x01')
    same(pe,0x20086986,b'\x8B\x44\x24\x0C\x8B\x08\x89\x0E')
    same(pe,0x2008698E,b'\x5E\x66\x8B\xC3\x5B\xC2\x04\x00')
    # Original .data descriptor starts with null backing store, 0xFFFF
    # head/tail/free and zero count. Allocator behavior remains unknown.
    same(pe,REGISTRY_VA,bytes.fromhex(
        '000000000000000000000000ffffffffffff00000000000000000000'))
    return {'status':'OWNER_ORIGINAL_ENGINE_RECVTABLE_APPEND_AUTHENTICATED',
            'source_engine_sha256':ENGINE_SHA,
            'source_append_va':hex(HELPER_VA),
            'source_append_size':HELPER_SIZE,
            'source_append_sha256':HELPER_SHA,
            'source_registry_va':hex(REGISTRY_VA),
            'source_slot_stride':8,
            'source_prev_field':4,'source_next_field':6,
            'source_head_field':12,'source_tail_field':14,
            'source_count_field':18,
            'source_index_invalid':SOURCE_SENTINEL,
            'allocator_and_reuse_reconstructed':False,
            'retail_engine_enabled':False}

def self_test()->None:
    # Pure invented rel32 CALLs are accepted and every instruction-byte
    # change is refused. Wrong original image SHA refuses untrusted bytes.
    origin,target=0x10000800,0x10000930
    raw=b'\xE8'+struct.pack('<i',target-origin-5)
    class Mock:
        def __init__(self,data:bytes):self.data=data
        def at(self,va:int,n:int)->bytes:return self.data[:n]
    call(Mock(raw),origin,target)
    for i in range(len(raw)):
        altered=bytearray(raw);altered[i]^=1
        try:call(Mock(altered),origin,target)
        except ValueError:pass
        else:raise AssertionError('mutated synthetic CALL accepted')
    try:verify(b'fabricated owner original engine')
    except ValueError:pass
    else:raise AssertionError('untrusted original accepted')
    print('PASS Phase1774 synthetic original engine CALL mutation and whole-image refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--engine',type=Path)
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.engine is not None,'use --self-test or --engine /private/engine.dll')
    if args.self_test:self_test()
    if args.engine is not None:
        import json
        print(json.dumps(verify(args.engine.read_bytes()),indent=2,sort_keys=True))
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print('FAIL Phase1774: '+str(error),file=sys.stderr)
        sys.exit(1)
