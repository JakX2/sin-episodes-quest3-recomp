#!/usr/bin/env python3
"""Private SHA audit of 106B 2006 PE32 CWorld interpolation record walker.

Source 0x240C88E0 performs x87 float/engine callbacks and is intentionally
NOT executed. The C++ mirror only uses externally supplied float bits.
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
from audit_sin_original_client_world_spatial_handle_phase1738 import (
    verify_original as verify_spatial,
)
NETWORK_VA=0x240C8FE0
WALKER_VA=0x240C8E90
WALKER_LEN=106
WALKER_SHA='438624dc19de5a1ba26b06da3104ae1aa744b3ba082167e93921285601f0e4bc'
ORIGINAL_CLOCK_VA=0x240C88E0
ORIGINAL_CLOCK_LEN=362
ORIGINAL_CLOCK_SHA='5e433f3da25379e43c84498c37d40523a8747fee05a2863456b291758f60d9c2'
PROPS=(
    (0x24278AA4,0x24061770,0x24061790,0x240617A0),
    (0x24289418,0x240CB440,0x240CB460,0x240CB470),
)
BIND17_SHA='0832e465592c7863f8f463e38754a23122192fea9a1a43c051abc0bf6e13a08e'
TIME10_SHA='b4f3c0e5997d991ad194c8fd1a9871303aefe560b0803af4a518d7cd41634389'
MASK4_SHA='38058506e8e859d5be73a33baa621352c08ea01f2224ee170173253757193941'

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA changed')
    verify_spatial(original)
    base,code=executable_text(original)
    walk=read(base,code,WALKER_VA,WALKER_LEN)
    need(sha_ok(walk,WALKER_LEN,WALKER_SHA) and
         walk[-3:]==b'\xc2\x04\x00' and
         read(base,code,WALKER_VA+WALKER_LEN,6)==b'\xcc'*6,
         'full 106B original world network interpolation walker drift')
    need(b'\xff\x12' in walk and b'\xff\x57\x14' in walk and
         b'\xff\x57\x04' in walk and
         bytes.fromhex('83c30c') in walk and
         bytes.fromhex('8b6d18') in walk,
         'source walker vtable0/+14/+4, 12B stride or linked-chain drift')
    expected_e8(base,code,WALKER_VA+0x43,ORIGINAL_CLOCK_VA)
    expected_e8(base,code,NETWORK_VA+0x3C,WALKER_VA)
    clock=read(base,code,ORIGINAL_CLOCK_VA,ORIGINAL_CLOCK_LEN)
    need(sha_ok(clock,ORIGINAL_CLOCK_LEN,ORIGINAL_CLOCK_SHA) and
         b'\xff\x90\xa0\x01\x00\x00' in clock and
         struct.pack('<I',0x242FA458) in clock and
         clock[-3:]==b'\xc2\x04\x00',
         'full 362B original x87 network time function/source engine dependencies drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    for native_vt,binder,clock_setter,getter in PROPS:
        for offset,method in ((0,binder),(4,clock_setter),(0x14,getter)):
            index=native_vt+offset-rd_base
            need(0<=index<=len(rd)-4 and
                 struct.unpack_from('<I',rd,index)[0]==method,
                 f'original property vtable+{offset:#x} route drift {native_vt:#x}')
        block=read(base,code,binder,17)
        need(sha_ok(block,17,BIND17_SHA) and
             block==bytes.fromhex('8b4424048b542408894104895118c20800'),
             f'original source 17B property binder drift {binder:#x}')
        block=read(base,code,clock_setter,10)
        need(sha_ok(block,10,TIME10_SHA) and
             block==bytes.fromhex('8b442404894128c20400'),
             f'original source 10B time setter drift {clock_setter:#x}')
        block=read(base,code,getter,4)
        need(sha_ok(block,4,MASK4_SHA) and
             block==bytes.fromhex('8b4118c3'),
             f'original source 4B property mask getter drift {getter:#x}')
        for va,n,pad in ((binder,17,15),(clock_setter,10,6),(getter,4,12)):
            need(read(base,code,va+n,pad)==b'\xcc'*pad,
                 f'original source property method INT3 boundary drift {va:#x}')
    print('PASS Phase1739 original SHA, 106B network interpolation 12B-record '
          'walker and source vtable0/+0x14/+4, two 17B binders, two 4B '
          'mask getters, two 10B time stores, full 362B engine-backed '
          'x87 timing function fingerprinted but NEVER executed')

def self_test()->None:
    need(len(PROPS)==2 and len({p[0] for p in PROPS})==2,
         'source property vtable map drift')
    for n,sha in ((WALKER_LEN,WALKER_SHA),(ORIGINAL_CLOCK_LEN,ORIGINAL_CLOCK_SHA),
                  (17,BIND17_SHA),(10,TIME10_SHA),(4,MASK4_SHA)):
        need(not sha_ok(b'\x90'*n,n,sha),
             'fabricated source function accepted')
    print('PASS Phase1739 original-free source walker/property methods mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private unchanged 2006 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1739: {exc}',file=sys.stderr)
        sys.exit(1)
