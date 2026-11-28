#!/usr/bin/env python3
"""Private SHA authentication of 2006 PE32 CBaseEntityList core.

The 2004 Source SDK is an explanatory reference for the 4096-slot layout,
serial encoding and active/free lists. All original DLL addresses, vtables,
function sizes and hashes are independently authenticated against SiN 2006.
Neither original binaries nor Valve Source SDK code is committed here.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok,
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_network_property_loop_phase1739 import (
    verify_original as verify_world_property_loop,
)
CALLS=(
    (0x24127E20,91,'a7a4fce2f5f71f02f28ed914f974c0eb6bc10f525b511336c7bfe170c506fcc3',5),
    (0x24127E80,200,'3bd028ccda4ac019dbf491fbc834c2fc7713baeae2e4253e84702131e8882d3e',8),
    (0x24127F50,106,'9fc4b5d7f510991579d995c6de2ff6f3e4a5685909e99fb59f295ff05874d3e8',6),
    (0x24127FC0,176,'3dda702afe19b7f523be5d57e8abc1cd947dc94a0feb315e01f7e1df8b284af5',0),
)
MANAGER_GLOBAL_VA=0x242FA738
MANAGER_PE_PTR_VA=0x2433FDC8
MANAGER_VTABLE_VA=0x24298EB4

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA changed')
    verify_world_property_loop(original)
    base,code=executable_text(original)
    native={}
    for va,n,sha,pad in CALLS:
        blob=read(base,code,va,n)
        need(sha_ok(blob,n,sha),f'whole original CBaseEntityList source method SHA drift {va:#x}')
        if pad:need(read(base,code,va+n,pad)==b'\xcc'*pad,
                    f'original CBaseEntityList INT3 source boundary drift {va:#x}')
        native[va]=blob
    ctor=native[0x24127E80]
    need(bytes.fromhex('bb00100000') in ctor and
         bytes.fromhex('83c610') in ctor and
         bytes.fromhex('beff070000') in ctor and
         bytes.fromhex('25ff7f0000') in ctor and
         bytes.fromhex('8d7704') in ctor,
         'original 4096x16B / 2047 non-networkable free-slot seed loop drift')
    add=native[0x24127F50]
    need(bytes.fromhex('c1e004') in add and
         bytes.fromhex('c1e10c') in add and
         bytes.fromhex('8d7c3004') in add and
         bytes.fromhex('ff5204') in add and
         bytes.fromhex('ff12') in add and
         add[-3:]==b'\xc2\x10\x00',
         'source entity-list 16B indexing / handle serial<<12 / callbacks drift')
    rem=native[0x24127FC0]
    need(bytes.fromhex('c1e004') in rem and
         bytes.fromhex('81e1ff7f0000') in rem and
         bytes.fromhex('81fb00080000') in rem and
         bytes.fromhex('ff5204') in rem and
         rem[-3:]==b'\xc2\x04\x00',
         'source entity-list removal serial+1 mask0x7fff / 2048 split drift')
    data_base,data,_,_=pe_section(original,'.data')
    off=MANAGER_GLOBAL_VA-data_base
    need(0<=off<=len(data)-4 and
         struct.unpack_from('<I',data,off)[0]==MANAGER_PE_PTR_VA,
         'original static client entity-list pointer identity changed')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    index=MANAGER_VTABLE_VA-rd_base
    need(0<=index<=len(rd)-4,
         'original entity-list virtual table outside .rdata')
    need(b'\xc7\x07'+struct.pack('<I',MANAGER_VTABLE_VA) in ctor,
         'source entity-list constructor no longer installs expected vtable')
    print('PASS Phase1740 owner 2006 original SHA and complete 91B linked-list '
          'inserter, 200B CBaseEntityList constructor, 106B slot insert, '
          '176B slot remove; authenticated 4096x16-byte entries, 2047 '
          'free slots, serial mask 0x7fff, handle serial<<12, +0x800 '
          'networkability boundary, source virtual callbacks and global')

def self_test()->None:
    need(len(CALLS)==4 and CALLS[1][1]==200 and CALLS[2][1]==106,
         'CBaseEntityList method inventory drift')
    for _,n,sha,_ in CALLS:
        need(not sha_ok(b'\x90'*n,n,sha),
             'fabricated source registry method accepted')
    print('PASS Phase1740 original-free PE32 entity-list method mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private SHA-pinned unchanged original 2006 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1740: {exc}',file=sys.stderr)
        sys.exit(1)
