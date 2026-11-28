#!/usr/bin/env python3
"""Phase1736: source original CWorld network wrapper prelude and singleton.

Private --client requires unchanged owner-provided 2006 PE32 client.dll.
Original engine callbacks (including shared 75B initializer) NEVER run.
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
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section

BOOTSTRAP_VA=0x240FCDD0
BOOTSTRAP_LEN=74
BOOTSTRAP_SHA='8a9a82e9e7a8bbd9eb61c80802270817f00c8053bff3b21ba941e9c46311d289'
CREATOR_VA=0x240FC920
CREATOR_LEN=40
CREATOR_SHA='8b06decbe2712135eef0780b69446b5147fbf52c618fa78e7c46aa3fcffde274'
WORLD_WRAPPER_VA=0x240FCB10
WORLD_WRAPPER_LEN=44
WORLD_WRAPPER_SHA='305044e8173fc81a50952318532ec1a5638e4c956dc056285e048ef92448b35d'
COMMON_INIT_VA=0x240C8FE0
COMMON_INIT_LEN=75
COMMON_INIT_SHA='fc701a745f638b46ebb9bacae97369d2a46545dd9bef4351e500ecc8d20bbe92'
SOURCE_RESETS=(
    (0x24085750,0x2432B254,
     'aba87c91c86af852806714c85edd4ef7306ff59fcad6802998b71cfb142fdf23',13),
    (0x24129480,0x2436115C,
     '2ad7aa22b1d77fc40b01104d20e31f8dc14cd9ea2b4b3374f9e4ae9465eeb3b5',18),
)
SOURCE_SINGLETON_GLOBAL_VA=0x2433F3F4
SOURCE_WORLD_VTABLES=(0x2429632C,0x242962C4,0x2429628C,0x24296274)
SOURCE_WORLD_FIELD_CLEAR=0x480
SOURCE_NETSUBOBJECT_RETURN_OFFSET=8


def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole 2006 owner client.dll SHA mismatch')
    base,code=executable_text(original)
    boot=read(base,code,BOOTSTRAP_VA,BOOTSTRAP_LEN)
    creator=read(base,code,CREATOR_VA,CREATOR_LEN)
    wrapper=read(base,code,WORLD_WRAPPER_VA,WORLD_WRAPPER_LEN)
    common=read(base,code,COMMON_INIT_VA,COMMON_INIT_LEN)
    for va,n,block,sha in (
        (BOOTSTRAP_VA,BOOTSTRAP_LEN,boot,BOOTSTRAP_SHA),
        (CREATOR_VA,CREATOR_LEN,creator,CREATOR_SHA),
        (WORLD_WRAPPER_VA,WORLD_WRAPPER_LEN,wrapper,WORLD_WRAPPER_SHA),
        (COMMON_INIT_VA,COMMON_INIT_LEN,common,COMMON_INIT_SHA)):
        need(sha_ok(block,n,sha),f'whole original method SHA drift {va:#x}')
    need(wrapper[3:13]==bytes.fromhex('c7868004000000000000') and
         wrapper[-3:]==b'\xc2\x08\x00' and
         read(base,code,WORLD_WRAPPER_VA+WORLD_WRAPPER_LEN,4)==b'\xcc'*4,
         'original 44B world network wrapper field reset/RET8 drift')
    for va,global_va,sha,caller_offset in SOURCE_RESETS:
        helper=read(base,code,va,11)
        need(sha_ok(helper,11,sha) and
             helper==b'\xc7\x05'+struct.pack('<I',global_va)+b'\0\0\0\0\xc3',
             f'original 11B source global reset drift {va:#x}')
        need(read(base,code,va+11,5)==b'\xcc'*5,
             f'original 11B global reset padding drift {va:#x}')
        expected_e8(base,code,WORLD_WRAPPER_VA+caller_offset,va)
    expected_e8(base,code,WORLD_WRAPPER_VA+35,COMMON_INIT_VA)
    need(creator[:10]==bytes.fromhex('8b5424088b0df4f33324') and
         creator[18:24]==bytes.fromhex('ff9094000000') and
         creator[24:30]==b'\xa1'+struct.pack('<I',SOURCE_SINGLETON_GLOBAL_VA)+b'\x85' and
         creator[30:32]==b'\xc0\x74' and creator[33:35]==b'\x83\xc0' and
         creator[35]==SOURCE_NETSUBOBJECT_RETURN_OFFSET,
         'world source ClientClass factory singleton/virtual/return+8 drift')
    need(read(base,code,CREATOR_VA+CREATOR_LEN,8)==b'\xcc'*8,
         'world source creator padding drift')
    need(boot[0:6]==bytes.fromhex('5668b0040000'),
         'world zero allocator request changed')
    expected_e8(base,code,BOOTSTRAP_VA+6,0x240C4FF0)
    expected_e8(base,code,BOOTSTRAP_VA+22,0x240CCE30)
    # Four native PE-initialized VTABLE labels are installed in +0..+12
    # strictly AFTER the CWorld native constructor returns.
    for sourceoffset,field,vt in ((27,0,SOURCE_WORLD_VTABLES[0]),
                                  (33,4,SOURCE_WORLD_VTABLES[1]),
                                  (40,8,SOURCE_WORLD_VTABLES[2]),
                                  (47,12,SOURCE_WORLD_VTABLES[3])):
        block=boot[sourceoffset:sourceoffset+7]
        if field==0:
            need(block[:2]==b'\xc7\x06' and
                 struct.unpack_from('<I',block,2)[0]==vt,
                 'original world primary vtable stamp changed')
        else:
            need(block[:3]==bytes((0xc7,0x46,field)) and
                 struct.unpack_from('<I',block,3)[0]==vt,
                 f'original world sub-vtable +{field} stamp drift')
    need(boot[54:56]==b'\x89\x35' and
         struct.unpack_from('<I',boot,56)[0]==SOURCE_SINGLETON_GLOBAL_VA,
         'original source singleton global store drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    def vt_u32(va:int)->int:
        off=va-rd_base
        need(0<=off<=len(rd)-4,'original vtable outside .rdata')
        return struct.unpack_from('<I',rd,off)[0]
    need(vt_u32(SOURCE_WORLD_VTABLES[0]+0x94)==WORLD_WRAPPER_VA,
         'CWorld primary virtual +0x94 not source 44B wrapper')
    need(vt_u32(SOURCE_WORLD_VTABLES[1])==0x24054EC0,
         'CWorld secondary adjustor no longer source this-minus-4')
    need(common[-3:]==b'\xc2\x08\x00' and
         read(base,code,COMMON_INIT_VA+COMMON_INIT_LEN,5)==b'\xcc'*5 and
         b'\xff\x12' in common,
         'shared 75B network init is not original real virtual call dependency')
    print('PASS Phase1736 unchanged original 2006 PE32 client.dll: 74B '
          'CWorld bootstrap and four source vtables, singleton global, '
          '40B ClientClass creator +8 and virtual +0x94, complete 44B '
          'world network wrapper, twin 11B global zeros and hard stop '
          'before original engine-calling 75B shared network initializer')


def self_test()->None:
    need(len(SOURCE_RESETS)==2 and len(SOURCE_WORLD_VTABLES)==4 and
         BOOTSTRAP_LEN==74 and CREATOR_LEN==40 and WORLD_WRAPPER_LEN==44,
         'native world network methods inventory drift')
    for _,_,sha,_ in SOURCE_RESETS:
        need(not sha_ok(b'\x90'*11,11,sha),
             'fabricated source network reset helper accepted')
    need(not sha_ok(b'\x90'*COMMON_INIT_LEN,COMMON_INIT_LEN,COMMON_INIT_SHA),
         'fabricated native shared initializer accepted')
    print('PASS Phase1736 original-free world singleton/network reset SHAs')


def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client',type=Path,
                        help='unchanged private original 2006 client.dll')
    parser.add_argument('--self-test',action='store_true')
    args=parser.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (ValueError,OSError) as exc:
        print(f'FAIL Phase1736: {exc}',file=sys.stderr)
        sys.exit(1)
