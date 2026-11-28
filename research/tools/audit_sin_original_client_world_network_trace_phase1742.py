#!/usr/bin/env python3
"""Private SHA audit: full source order of 2006 PE32 75B CWorld network init.

This does NOT claim native runtime callbacks are implemented. The C++
trace relies on explicit host observations and external x87 clock DWORDs.
Source internal getter and E8 calls are from unchanged original client.dll.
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
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_entity_entrypoints_phase1741 import (
    verify_original as verify_entity_entrypoints,
)
NETWORK_VA=0x240C8FE0
NETWORK_LEN=75
NETWORK_SHA='fc701a745f638b46ebb9bacae97369d2a46545dd9bef4351e500ecc8d20bbe92'
SOURCE_OWNER_GETTER_VA=0x24054EC0
SOURCE_OWNER_GETTER_LEN=4
SOURCE_OWNER_GETTER_SHA='b8bcfc02fb79817e275fdfb8a7c0c73dc6dff41e2b950288a2668b7d0ff6e92d'
WORLD_SECONDARY_VTABLE=0x242962C4
WORLD_PRIMARY_VTABLE=0x2429632C
ENTITY_MANAGER_GLOBAL_VA=0x242FA738
ENTITY_INSERT_WRAPPER_VA=0x241280A0
SPATIAL_CREATOR_VA=0x24119570
VIRTUAL44_LEAF_VA=0x24054E80
PROPERTY_WALKER_VA=0x240C8E90

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA drift')
    verify_entity_entrypoints(original)
    base,code=executable_text(original)
    net=read(base,code,NETWORK_VA,NETWORK_LEN)
    need(sha_ok(net,NETWORK_LEN,NETWORK_SHA) and
         net==bytes.fromhex(
             '8b44240856578b7c240c8bf18b56048d4e045057ff128b0d38a72f24508d44241c50'
             'e899f005008d8e6c010000e85e0505008b168bceff5244508bcee86ffeffff'
             '897e505fb0015ec20800'),
         'original 75B network init body/source E8 and field order drift')
    need(read(base,code,NETWORK_VA+NETWORK_LEN,5)==b'\xcc'*5,
         'source network initializer INT3 padding drift')
    expected_e8(base,code,0x240C9002,ENTITY_INSERT_WRAPPER_VA)
    expected_e8(base,code,0x240C900D,SPATIAL_CREATOR_VA)
    expected_e8(base,code,0x240C901C,PROPERTY_WALKER_VA)
    getter=read(base,code,SOURCE_OWNER_GETTER_VA,SOURCE_OWNER_GETTER_LEN)
    need(sha_ok(getter,SOURCE_OWNER_GETTER_LEN,SOURCE_OWNER_GETTER_SHA) and
         getter==bytes.fromhex('8d41fcc3') and
         read(base,code,SOURCE_OWNER_GETTER_VA+SOURCE_OWNER_GETTER_LEN,12)==b'\xcc'*12,
         'original second-subobject owner getter source this-minus-4 drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    def source_vtable_word(va:int)->int:
        off=va-rd_base
        need(0<=off<=len(rd)-4,'source vtable .rdata range drift')
        return struct.unpack_from('<I',rd,off)[0]
    need(source_vtable_word(WORLD_SECONDARY_VTABLE)==SOURCE_OWNER_GETTER_VA and
         source_vtable_word(WORLD_PRIMARY_VTABLE+0x44)==VIRTUAL44_LEAF_VA,
         'original CWorld subobject and virtual +0x44 targets changed')
    need(b'\x8b\x0d'+struct.pack('<I',ENTITY_MANAGER_GLOBAL_VA) in net and
         b'\x8d\x8e\x6c\x01\x00\x00' in net and
         b'\xff\x52\x44' in net and
         net[-8:]==bytes.fromhex('897e505fb0015ec20800')[-8:],
         'source entity-manager global, spatial offset, virtual and final network index drift')
    print('PASS Phase1742 whole original 2006 DLL SHA, complete 75B CWorld '
          'network initializer exact bytes, all 3 direct E8 targets, '
          'owner+4 virtual getter 4B this-minus-4 and vtable 0x242962C4, '
          'primary virtual +0x44, 4096-slot entity-manager global, '
          'spatial +0x16C create, 2-record interpolation walker, '
          'final owner+0x50=source index and AL=1; engine actions BLOCKED')

def self_test()->None:
    need(NETWORK_LEN==75 and SOURCE_OWNER_GETTER_LEN==4 and
         not sha_ok(b'\x90'*NETWORK_LEN,NETWORK_LEN,NETWORK_SHA) and
         not sha_ok(b'\x90'*4,4,SOURCE_OWNER_GETTER_SHA),
         'original-free source method identity mutation erroneously accepted')
    print('PASS Phase1742 original-free network initializer SHA mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='original unchanged private SHA-pinned 2006 PE32 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1742: {exc}',file=sys.stderr)
        sys.exit(1)
