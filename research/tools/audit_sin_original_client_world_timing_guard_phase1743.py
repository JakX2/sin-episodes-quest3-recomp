#!/usr/bin/env python3
"""Private SHA-only authentication of guarded source CWorld x87 tick timing.

Reimplements ONLY 0x240C88E0's FILD(1/2)*interval fast-return routes.
Its slow x87 rounding flow and native helper 0x240C8810 remain BLOCKED.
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
from audit_sin_original_client_world_network_trace_phase1742 import (
    verify_original as verify_source_network,
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
MULTIPLIER_VA=0x240969E0
MULTIPLIER_LEN=29
MULTIPLIER_SHA='6e1f35442e1e46ca155819220b54cca3b7a4719d8f89f74f409a24a4639f18c8'
TIME_VA=0x240C88E0
TIME_LEN=362
TIME_SHA='5e433f3da25379e43c84498c37d40523a8747fee05a2863456b291758f60d9c2'
SLOW_HELPER_VA=0x240C8810
SLOW_HELPER_LEN=199
SLOW_HELPER_SHA='7334e7762cc615440e09bcfca1209f60313b8c5b717918d6f2915d3ce2f70193'
GLOBAL_VARS_VA=0x242FA458
LOCAL_CLIENT_FLAGS_PTR_VA=0x2432BAF0
HALF_F32_VA=0x242DE348

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original owner 2006 PE32 client.dll SHA drift')
    verify_source_network(original)
    base,code=executable_text(original)
    for va,n,sha in ((MULTIPLIER_VA,MULTIPLIER_LEN,MULTIPLIER_SHA),
                      (TIME_VA,TIME_LEN,TIME_SHA),
                      (SLOW_HELPER_VA,SLOW_HELPER_LEN,SLOW_HELPER_SHA)):
        need(sha_ok(read(base,code,va,n),n,sha),
             f'complete source timing method SHA drift {va:#x}')
    m=read(base,code,MULTIPLIER_VA,MULTIPLIER_LEN)
    need(m==bytes.fromhex(
        'a158a42f2483781401740332c0c38b0df0ba322433c039412c0f95c0c3'),
        'source 29B multiplier: gpGlobals+14 maxClients==1 and local+2C source word changed')
    need(read(base,code,MULTIPLIER_VA+MULTIPLIER_LEN,3)==b'\xcc'*3,
         'source multiplier alignment after RET changed')
    src=read(base,code,TIME_VA,TIME_LEN)
    expected_e8(base,code,0x240C88EE,MULTIPLIER_VA)
    need(read(base,code,0x240C8900,7)==bytes.fromhex('80bee802000000') and
         read(base,code,0x240C8907,6)==bytes.fromhex('0f852b010000') and
         read(base,code,0x240C8911,6)==bytes.fromhex('ff90a0010000') and
         read(base,code,0x240C891F,10)==bytes.fromhex('8b0d58a42f2483791401') and
         read(base,code,0x240C8937,6)==bytes.fromhex('ff9234010000'),
         'original network timing fast branch byte+2E8, globals and virtual gates changed')
    need(read(base,code,0x240C8945,6)==bytes.fromhex('8a8671040000') and
         read(base,code,0x240C894F,7)==bytes.fromhex('80be7004000000') and
         read(base,code,0x240C895C,8)==bytes.fromhex('8a4c2410f6c10174') and
         read(base,code,0x240C897C,5)==bytes.fromhex('f6c102741c') and
         read(base,code,0x240C8981,7)==bytes.fromhex('80be7004000000'),
         'original world +470/+471 masked source fast return decision drift')
    need(read(base,code,0x240C8A38,4)==bytes.fromhex('db442408') and
         read(base,code,0x240C8A3C,5)==b'\xa1'+struct.pack('<I',GLOBAL_VARS_VA) and
         read(base,code,0x240C8A43,4)==bytes.fromhex('d8481c59') and
         read(base,code,0x240C8A47,3)==b'\xc2\x04\x00',
         'original FILD 1/2 and FMUL gpGlobals+1C early return changed')
    need(struct.pack('<I',LOCAL_CLIENT_FLAGS_PTR_VA) in m and
         struct.pack('<I',GLOBAL_VARS_VA) in m and
         struct.pack('<I',HALF_F32_VA) in src and
         b'\xdb\x5c\x24\x08' in src and
         b'\xff\x90\xa0\x01\x00\x00' in src,
         'original multiplier, half tick x87 slow path or engine dependency drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    half=HALF_F32_VA-rd_base
    need(0<=half<=len(rd)-4 and
         struct.unpack_from('<I',rd,half)[0]==0x3F000000,
         'original x87 rounding constant 0.5F changed')
    need(read(base,code,TIME_VA+TIME_LEN,6)==b'\xcc'*6,
         'original timing method INT3 boundary drift')
    print('PASS Phase1743 original SHA: complete 29B gpGlobals maxClients/flag '
          'multiplier helper, complete 362B x87 timing source, 199B slow '
          'callback helper, early +2E8 and +470/+471 gates, E8 routes, '
          'FILD multiplier 1/2, gpGlobals+1C interval and 0.5F source; '
          'engine-backed slow path remains BLOCKED')

def self_test()->None:
    need((MULTIPLIER_LEN,TIME_LEN,SLOW_HELPER_LEN)==(29,362,199),
         'original time body metadata mismatch')
    for n,sha in ((MULTIPLIER_LEN,MULTIPLIER_SHA),
                  (TIME_LEN,TIME_SHA),(SLOW_HELPER_LEN,SLOW_HELPER_SHA)):
        need(not sha_ok(b'\x90'*n,n,sha),
             'fabricated source function improperly accepted')
    print('PASS Phase1743 original-free time source SHA mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private untouched 2006 PE32 original client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1743: {exc}',file=sys.stderr)
        sys.exit(1)
