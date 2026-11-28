#!/usr/bin/env python3
"""Private SHA audit of original CWorld PE32 +0/+4/+8/+12 vtable ABIs.

The native MSVC x86 ABI fixture must not be used by retail CreateInterface.
The original world 1200-byte owner/21-byte leaf/4-byte adjusted getter are
source authenticated; all other source virtuals remain fatal in the fixture.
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
from audit_sin_original_client_world_timing_guard_phase1743 import (
    verify_original as verify_source_clock,
)
PRIMARY=0x2429632C
SECONDARY=0x242962C4
TERTIARY=0x2429628C
QUATERNARY=0x24296274
LEAF_VA=0x24054E80
LEAF_LEN=21
LEAF_SHA='98fd8f9411cc90991c68d6bda0ea0b2a74645836415f07b552e9b94c1bcf0406'
GETTER_VA=0x24054EC0
GETTER_LEN=4
GETTER_SHA='b8bcfc02fb79817e275fdfb8a7c0c73dc6dff41e2b950288a2668b7d0ff6e92d'
WORLD_WRAPPER_VA=0x240FCB10

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,'original 2006 PE32 client.dll drift')
    verify_source_clock(original)
    code_base,code=executable_text(original)
    leaf=read(code_base,code,LEAF_VA,LEAF_LEN)
    getter=read(code_base,code,GETTER_VA,GETTER_LEN)
    need(sha_ok(leaf,LEAF_LEN,LEAF_SHA) and
         leaf==bytes.fromhex('807924008d4110750bc6412401c7412800000000c3') and
         read(code_base,code,LEAF_VA+LEAF_LEN,11)==b'\xcc'*11,
         'original 21B CWorld virtual+0x44 source write order/RET drift')
    need(sha_ok(getter,GETTER_LEN,GETTER_SHA) and
         getter==bytes.fromhex('8d41fcc3') and
         read(code_base,code,GETTER_VA+GETTER_LEN,12)==b'\xcc'*12,
         'original 4B CWorld secondary this-minus-4 source getter drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    for native_vtable in (PRIMARY,SECONDARY,TERTIARY,QUATERNARY):
        off=native_vtable-rd_base
        need(0<=off<=len(rd)-4 and
             0x24000000<=struct.unpack_from('<I',rd,off)[0]<0x24300000,
             f'original CWorld subobject vtable not in source .rdata {native_vtable:#x}')
    def word(va):
        return struct.unpack_from('<I',rd,va-rd_base)[0]
    need(word(PRIMARY+0x44)==LEAF_VA and
         word(PRIMARY+0x94)==WORLD_WRAPPER_VA and
         word(SECONDARY)==GETTER_VA,
         'original source native CWorld method/vtable slot routes changed')
    print('PASS Phase1744 original PE32: 1200B CWorld +0/+4/+8/+12 '
          'postbootstrap vtables, complete 21B source +0x44 one-shot leaf, '
          '4B secondary getter this-minus-4, +0x94 network wrapper; '
          'native MSVC x86 fixture must NOT publish any retail gameplay')

def self_test()->None:
    need(PRIMARY!=SECONDARY!=TERTIARY and LEAF_LEN==21 and GETTER_LEN==4 and
         not sha_ok(b'\x90'*21,21,LEAF_SHA) and
         not sha_ok(b'\x90'*4,4,GETTER_SHA),
         'source vtable / mutation refusal failed')
    print('PASS Phase1744 original-free source vtable/ABI mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='original private unchanged 2006 PE32 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1744: {exc}',file=sys.stderr)
        sys.exit(1)
