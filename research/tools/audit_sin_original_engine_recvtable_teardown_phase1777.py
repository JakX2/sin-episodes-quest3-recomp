#!/usr/bin/env python3
"""Phase1777 original 2006 PE32 engine RecvTable recursive teardown audit.

Read-only whole-method SHA for 69B recursively clearing table flags and 168B
registry cleanup, exact native CALL edges and native field offsets.
Owner original DLLs never enter GitHub or public self-tests.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_engine_recvtable_growth_phase1776 import (
    PE32, ENGINE_SHA, need, exact, exact_call, exact_function,
    RESET_VA, RESET_SHA, RESET_BYTES,
)

TEARDOWN_VA = 0x20085750
TEARDOWN_BYTES = 69
TEARDOWN_SHA = '1d5d4014767999dfd755efdbdd08ecfb5aa8db6df078e38d9fb08857246c7f44'
REGISTRY_CLEANUP_VA = 0x200856A0
REGISTRY_CLEANUP_BYTES = 168
REGISTRY_CLEANUP_SHA = '9316c83c1f82c48628b17a99db334d0c1442b1e77578b030ff88f23ded29e6d8'
REGISTRY_ROOT_VA = 0x202FDC48
RECVTABLE_RECURSIVE_INIT_VA = 0x20085630
RECVTABLE_RECURSIVE_INIT_BYTES = 102
RECVTABLE_RECURSIVE_INIT_SHA = '09a4446ebba475508d1b87121e2df0c63752e1d60850150fe0e453b7f9f3a347'


def verify(binary: bytes) -> dict:
    need(hashlib.sha256(binary).hexdigest() == ENGINE_SHA,
         'whole original 2006 PE32 engine.dll SHA mismatch')
    image = PE32(binary)
    need(image.base == 0x20000000, 'incorrect PE32 image base')
    for va, size, sha in (
        (TEARDOWN_VA, TEARDOWN_BYTES, TEARDOWN_SHA),
        (REGISTRY_CLEANUP_VA, REGISTRY_CLEANUP_BYTES, REGISTRY_CLEANUP_SHA),
        (RECVTABLE_RECURSIVE_INIT_VA, RECVTABLE_RECURSIVE_INIT_BYTES,
         RECVTABLE_RECURSIVE_INIT_SHA),
        (RESET_VA, RESET_BYTES, RESET_SHA),
    ):
        exact_function(image,va,size,sha)
    exact_call(image,0x200856C1,TEARDOWN_VA)
    exact_call(image,0x2008577E,TEARDOWN_VA)
    exact_call(image,0x200856EA,RESET_VA)
    exact_call(image,0x20085736,0x20086A50)
    exact_call(image,0x20085740,0x20086C60)
    for va, raw in (
        (0x200856A0, bytes.fromhex('0fb70554dc2f20')),
        (0x200856A7, bytes.fromhex('3dffff0000')),
        (0x200856AE, bytes.fromhex('8b1548dc2f20')),
        (0x200856B4, bytes.fromhex('0fb7c8')),
        (0x200856B7, bytes.fromhex('03c903c903c9')),
        (0x200856BD, bytes.fromhex('8b041150')),
        (0x200856CC, bytes.fromhex('0fb7441106')),
        (0x200856DE, bytes.fromhex('385c2408')),
        (0x200856E5, bytes.fromhex('ba48dc2f20')),
        (0x200856EF, bytes.fromhex('833d50dc2f20ff')),
        (0x2008571C, bytes.fromhex('66c70558dc2f20ffff')),
        (0x20085725, bytes.fromhex('66891d5cdc2f20')),
        (0x2008572C, bytes.fromhex('a360dc2f20')),
        (0x20085750, bytes.fromhex('53568b74240c')),
        (0x20085758, bytes.fromhex('385e11')),
        (0x2008575D, bytes.fromhex('395e04')),
        (0x20085760, bytes.fromhex('885e11')),
        (0x20085763, bytes.fromhex('895e08')),
        (0x20085770, bytes.fromhex('8b0603c7')),
        (0x20085774, bytes.fromhex('83780405')),
        (0x2008577A, bytes.fromhex('8b4028')),
        (0x20085789, bytes.fromhex('83c73c')),
        (0x20085794, bytes.fromhex('c3')),
    ):
        exact(image,va,raw)
    return {
        'status': 'OWNER_ORIGINAL_RECVTABLE_RECURSIVE_TEARDOWN_AND_REGISTRY_CLEANUP_AUTHENTICATED',
        'original_engine_sha256': ENGINE_SHA,
        'recursive_teardown': {
            'va': hex(TEARDOWN_VA), 'bytes': TEARDOWN_BYTES,
            'sha256': TEARDOWN_SHA, 'check_flag_offset': '+0x11',
            'clear_flag_offset': '+0x11', 'clear_metadata_offset': '+0x08',
            'recvprop_type_offset': '+0x04', 'recvprop_nested_offset': '+0x28',
            'recvprop_stride': 60, 'nested_kind': 5,
        },
        'registry_cleanup': {
            'va': hex(REGISTRY_CLEANUP_VA), 'bytes': REGISTRY_CLEANUP_BYTES,
            'sha256': REGISTRY_CLEANUP_SHA,
            'root_va': hex(REGISTRY_ROOT_VA), 'root_head_field': '+0x0C',
            'tail_reset_flag_arg': True,
            'source_reset_helper': hex(RESET_VA),
            'auxiliary_cleanup_omitted': ['0x20086a50','0x20086c60'],
        },
        'retail_networking_enabled': False,
    }


def self_test() -> None:
    source,target=0x10001000,0x10001420
    original=b'\xE8'+struct.pack('<i',target-source-5)

    class Mock:
        def __init__(self,x:bytes):self.raw=x
        def at(self,addr:int,n:int)->bytes:return self.raw[:n]

    exact_call(Mock(original),source,target)
    for i in range(len(original)):
        other=bytearray(original);other[i]^=1
        try:exact_call(Mock(bytes(other)),source,target)
        except ValueError:pass
        else:raise AssertionError('mutated synthetic method CALL accepted')
    try:verify(b'fake engine.dll')
    except ValueError:pass
    else:raise AssertionError('wrong whole source SHA accepted')
    print('PASS Phase1777 fabricated CALL mutation and owner-original SHA refusal')


def main() -> None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--engine',type=Path)
    parser.add_argument('--self-test',action='store_true')
    args=parser.parse_args()
    need(args.engine is not None or args.self_test,
         'pass --self-test or owner-private --engine')
    if args.self_test:self_test()
    if args.engine is not None:
        print(json.dumps(verify(args.engine.read_bytes()),indent=2,sort_keys=True))

if __name__=='__main__':
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print('FAIL Phase1777: '+str(error),file=sys.stderr)
        sys.exit(1)
