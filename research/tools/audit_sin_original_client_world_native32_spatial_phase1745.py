#!/usr/bin/env python3
"""Verify Source 2006 PE32 CWorld/SpatialPartition001 native x86 ABI.

The C++ fixture only calls a FAKE host-owned SpatialPartition001 vtable,
never the original client or engine. PE32 source bytes are SHA pinned
in the nested Phase1738 and Phase1744 auditors, never embedded as a DLL.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read,
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_spatial_handle_phase1738 import (
    verify_original as verify_original_spatial, GETTER_VA,
    SPATIAL_CREATE_VA, SPATIAL_DESTROY_VA, INTERP_VTABLE_VA,
    SPATIAL_GLOBAL_VA, INTERP_HANDLE_OFFSET,
)
from audit_sin_original_client_world_native32_abi_phase1744 import (
    verify_original as verify_original_native_world,
)
WORLD_OWNER_BYTES=1200
INTERP_OFFSET=0x16C
WORLD_HANDLE_OFFSET=INTERP_OFFSET+INTERP_HANDLE_OFFSET
SPATIAL_CREATE_VTABLE_BYTE=4
SPATIAL_DESTROY_VTABLE_BYTE=8

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA drift')
    verify_original_spatial(original)
    verify_original_native_world(original)
    text_base,text=executable_text(original)
    getter=read(text_base,text,GETTER_VA,4)
    create=read(text_base,text,SPATIAL_CREATE_VA,32)
    destroy=read(text_base,text,SPATIAL_DESTROY_VA,33)
    need(getter==bytes.fromhex('8b4104c3'),
         'original interpolator this+4 getter source ABI changed')
    need(b'\xff\x12' in create and b'\xff\x57\x04' in create and
         create[-7:]==bytes.fromhex('5f668946265ec3'),
         'source first subobject+0 getter / spatial vtable+4 / word source field drift')
    need(b'\xff\x52\x08' in destroy and
         b'\x66\x3d\xff\xff' in destroy and
         b'\x66\xc7\x46\x26\xff\xff' in destroy,
         'original spatial+8 16-bit return sentinel lifecycle drift')
    need(create.count(struct.pack('<I',SPATIAL_GLOBAL_VA))==2 and
         destroy.count(struct.pack('<I',SPATIAL_GLOBAL_VA))==1,
         'original Source spatial singleton/global interface pointer drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    off=INTERP_VTABLE_VA-rd_base
    need(0<=off<=len(rd)-4 and
         struct.unpack_from('<I',rd,off)[0]==GETTER_VA,
         'source real native interpolator vptr[0] getter target drift')
    need(WORLD_HANDLE_OFFSET==0x192 and WORLD_OWNER_BYTES==1200,
         'CWorld embedded spatial handle source offset changed')
    print('PASS Phase1745 SHA-pinned unchanged original 2006 PE32: '
          'full 4B interpolator getter this+4, 32B CreateHandle, '
          '33B DestroyHandle, native virtual +4/+8 source dispatch, '
          '16-bit handle at owner+0x192, FFFF sentinel; '
          'MSVC ABI fixture host-only, retail engine BLOCKED')

def self_test()->None:
    need(WORLD_HANDLE_OFFSET==0x192 and
         SPATIAL_CREATE_VTABLE_BYTE==4 and
         SPATIAL_DESTROY_VTABLE_BYTE==8 and
         GETTER_VA!=SPATIAL_CREATE_VA!=SPATIAL_DESTROY_VA,
         'native spatial interface source audit metadata mismatch')
    print('PASS Phase1745 original-free source spatial ABI and owner-offset preflight')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='original unchanged private 2006 PE32 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1745: {exc}',file=sys.stderr)
        sys.exit(1)
