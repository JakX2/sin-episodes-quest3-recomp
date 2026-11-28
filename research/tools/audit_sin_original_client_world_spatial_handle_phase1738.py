#!/usr/bin/env python3
"""Authenticate the 2006 PE32 CWorld interpolation SpatialPartition calls.

Uses only an unchanged owner-provided client.dll with pinned whole-file SHA.
The original ABI and vtable slots come from the client image; the public
Source SDK is secondary evidence for the 16-bit SpatialPartitionHandle_t
and PARTITION_INVALID_HANDLE=0xffff, NOT original slot-number authority.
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
from audit_sin_original_client_world_virtual44_leaf_phase1737 import (
    verify_original as verify_world_leaf,
)
GETTER_VA=0x241194F0
GETTER_BYTES=4
GETTER_SHA='f7e0208f5e988ae39c7a45dfddbd12921d02f9c3deb5695d4c534c8ab0ccdb0f'
SPATIAL_CREATE_VA=0x24119570
SPATIAL_CREATE_BYTES=32
SPATIAL_CREATE_SHA='0c508eaa338464725ac5ef7f800140f9e4e96c6204c9d8d0b56da454f8bf60fd'
SPATIAL_DESTROY_VA=0x24119590
SPATIAL_DESTROY_BYTES=33
SPATIAL_DESTROY_SHA='5c380e33e88fbfe728c06e959f6eb1b169dbca15b9b8b2da870e0cbce65b8985'
SPATIAL_GLOBAL_VA=0x2433F6B8
INTERP_VTABLE_VA=0x24288E3C
INTERP_HANDLE_OFFSET=0x26
CREATE_VTABLE_BYTE=0x04
DESTROY_VTABLE_BYTE=0x08

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA changed')
    verify_world_leaf(original)
    base,code=executable_text(original)
    getter=read(base,code,GETTER_VA,GETTER_BYTES)
    creation=read(base,code,SPATIAL_CREATE_VA,SPATIAL_CREATE_BYTES)
    destroy=read(base,code,SPATIAL_DESTROY_VA,SPATIAL_DESTROY_BYTES)
    need(sha_ok(getter,GETTER_BYTES,GETTER_SHA) and
         getter==bytes.fromhex('8b4104c3') and
         read(base,code,GETTER_VA+GETTER_BYTES,12)==b'\xcc'*12,
         'original interpolator vtable +0 getter no longer MOV EAX,[ECX+4]')
    need(sha_ok(creation,SPATIAL_CREATE_BYTES,SPATIAL_CREATE_SHA) and
         creation==bytes.fromhex(
             'a1b8f63324568bf18b16578b38ff128b0db8f6332450ff57045f668946265ec3'),
         'complete original 32B spatial create call ABI / handle store drift')
    need(sha_ok(destroy,SPATIAL_DESTROY_BYTES,SPATIAL_DESTROY_SHA) and
         destroy==bytes.fromhex(
             '568bf1668b4626663dffff74128b0db8f633248b1150ff520866c74626ffff5ec3'),
         'complete original 33B spatial destroy source ABI/sentinel drift')
    need(read(base,code,SPATIAL_DESTROY_VA+SPATIAL_DESTROY_BYTES,15)==b'\xcc'*15,
         'native spatial destructor INT3 alignment changed')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    at=INTERP_VTABLE_VA-rd_base
    need(0<=at<=len(rd)-4 and
         struct.unpack_from('<I',rd,at)[0]==GETTER_VA,
         'original interpolator vtable[0] getter source target drift')
    need(creation.count(struct.pack('<I',SPATIAL_GLOBAL_VA))==2 and
         destroy.count(struct.pack('<I',SPATIAL_GLOBAL_VA))==1 and
         creation[-6:-1]==bytes.fromhex('668946265e'),
         'original client SpatialPartition001 interface global or handle field drift')
    need(bytes.fromhex('663dffff7412') in destroy,
         'source invalid-handle short branch fingerprint drift')
    need(b'\xff\x57\x04' in creation and b'\xff\x52\x08' in destroy,
         'source partition virtual slot ABI drift')
    print('PASS Phase1738 original client.dll SHA + complete 4B getter, '
          '32B create and 33B destroy source methods; original '
          'SpatialPartition001 global 0x2433F6B8, virtual +4/+8, '
          'UINT16 handle at interpolator+0x26, FFFF sentinel and no '
          'original engine invocation')

def self_test()->None:
    need((GETTER_BYTES,SPATIAL_CREATE_BYTES,SPATIAL_DESTROY_BYTES)==(4,32,33),
         'native source spatial method length metadata drift')
    for size,sha in ((GETTER_BYTES,GETTER_SHA),
                     (SPATIAL_CREATE_BYTES,SPATIAL_CREATE_SHA),
                     (SPATIAL_DESTROY_BYTES,SPATIAL_DESTROY_SHA)):
        need(len(sha)==64 and not sha_ok(b'\x90'*size,size,sha),
             'fabricated source function improperly accepted')
    print('PASS Phase1738 original-free spatial handle fingerprint/mutation refusal')

def main()->None:
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--client',type=Path,
                    help='private unchanged 2006 PE32 client.dll')
    ap.add_argument('--self-test',action='store_true')
    args=ap.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1738: {exc}',file=sys.stderr)
        sys.exit(1)
