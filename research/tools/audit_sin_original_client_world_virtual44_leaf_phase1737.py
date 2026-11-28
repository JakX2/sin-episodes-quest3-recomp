#!/usr/bin/env python3
"""Phase1737: original authenticated 21-byte CWorld virtual+0x44 leaf.

Private --client uses the unchanged 2006 PE32 client.dll. This audits the
STANDALONE LEAF only. The calling shared network initializer is unported.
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
from audit_sin_original_client_world_network_prelude_phase1736 import (
    verify_original as verify_network_prelude,
    COMMON_INIT_VA, COMMON_INIT_LEN, COMMON_INIT_SHA,
    SOURCE_WORLD_VTABLES,
)
LEAF_VA=0x24054E80
LEAF_LEN=21
LEAF_SHA='98fd8f9411cc90991c68d6bda0ea0b2a74645836415f07b552e9b94c1bcf0406'
SOURCE_CTOR_VTABLE=0x242895EC
SOURCE_BOOTSTRAP_VTABLE=SOURCE_WORLD_VTABLES[0]


def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 owner client.dll SHA mismatch')
    verify_network_prelude(original)
    base,code=executable_text(original)
    block=read(base,code,LEAF_VA,LEAF_LEN)
    need(sha_ok(block,LEAF_LEN,LEAF_SHA) and
         block==bytes.fromhex('807924008d4110750bc6412401c7412800000000c3') and
         read(base,code,LEAF_VA+LEAF_LEN,11)==b'\xcc'*11,
         'whole 21B source CWorld virtual+0x44 leaf SHA/padding drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    for native_vtable in (SOURCE_CTOR_VTABLE,SOURCE_BOOTSTRAP_VTABLE):
        at=native_vtable+0x44-rd_base
        need(0<=at<=len(rd)-4 and
             struct.unpack_from('<I',rd,at)[0]==LEAF_VA,
             f'CWorld source vtable {native_vtable:#x} +0x44 source route drift')
    shared=read(base,code,COMMON_INIT_VA,COMMON_INIT_LEN)
    need(sha_ok(shared,COMMON_INIT_LEN,COMMON_INIT_SHA) and
         b'\xff\x52\x44' in shared,
         'original network initializer no longer invokes vtable +0x44')
    print('PASS Phase1737 owner-original 2006 PE32: complete 21B source '
          'virtual +0x44 method, 11 INT3, identical old/new CWorld vtable '
          'routing, source flag +0x24 and DWORD +0x28 one-shot, '
          'opaque owner+0x10 result, network 75B caller still BLOCKED')


def self_test()->None:
    need(LEAF_LEN==21 and SOURCE_CTOR_VTABLE!=SOURCE_BOOTSTRAP_VTABLE and
         not sha_ok(b'\x90'*LEAF_LEN,LEAF_LEN,LEAF_SHA),
         'original-free source method identity or mutation test invalid')
    print('PASS Phase1737 original-free source 21B method SHA refusal')


def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private unchanged original 2006 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())


if __name__=='__main__':
    try:main()
    except (ValueError,OSError) as exc:
        print(f'FAIL Phase1737: {exc}',file=sys.stderr)
        sys.exit(1)
