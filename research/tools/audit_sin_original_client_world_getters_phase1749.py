#!/usr/bin/env python3
"""Source-authenticate six original CWorld PE32 entity/ABI getter leaves.

These exact original 2006 methods return interior pointer adjustments
in the real host-owned world, but DO NOT implement source manager
OnAddEntity/OnRemoveEntity renderable and spatial collection callbacks.
Original commercial PE32 client.dll is owner-private and is never
copied, committed, executed or made a CI dependency.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_refhandle_phase1748 import (
    verify_original as verify_original_refhandle
)
WORLD_PRIMARY=0x2429632C
METHODS=(
 (0x0C,0x24054EE0,7,'b080974f6247530dc04b56e405c23ef21df32297b3efccc176458a934eb0aff9',
  '8d816c010000c3'),
 (0x10,0x24054EF0,11,'144869400e549c4796731a3ceb2776a5a3e82b4595262537b3e60881f07dd751',
  '85c974048d4108c333c0c3'),
 (0x14,0x24054F00,11,'36f849cc445515fcbe5872eaeec33b6fe43ee2a647db29af5f42151ce7efcf31',
  '85c974048d4104c333c0c3'),
 (0x18,0x24054F10,3,'58367ffa2a0179375018fa0f5c26da24391e42ebe0ed8fdda35a21fc7bdc396f',
  '8bc1c3'),
 (0x1C,0x24054F20,3,'58367ffa2a0179375018fa0f5c26da24391e42ebe0ed8fdda35a21fc7bdc396f',
  '8bc1c3'),
 (0x20,0x24054F30,11,'63714393a3fbc8fad72242e407906b40cbba7f2ad6d039a5054f47f1d6e0a295',
  '85c974048d410cc333c0c3'),
)
MANAGER_ON_ADD=0x241089D0
MANAGER_ON_ADD_N=157
MANAGER_ON_ADD_SHA='4c3874fcb23e149e035f7b7c853ae45b2c89c4cb5f9c64d7dc95ba4debfddd4e'
MANAGER_ON_REMOVE=0x24108A70
MANAGER_ON_REMOVE_N=161
MANAGER_ON_REMOVE_SHA='0d6734b30784e88c1e0aee96c4eef76cae0aa221f95086a62838bd37743996f0'

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA changed')
    verify_original_refhandle(original)
    code_base,code=executable_text(original)
    # The 573B source ctor initializes the CWorld packed CBaseHandle
    # at owner+0xB4 to FFFFFFFF before the object can register.
    need(read(code_base,code,0x240CCE8B,9)==
         bytes.fromhex('83cfff89beb4000000'),
         'source CWorld ctor original -1 handle initialization drift')
    rd_base,rd,_,_=pe_section(original,'.rdata')
    for slot,va,n,sha,expected in METHODS:
        blob=read(code_base,code,va,n)
        need(sha_ok(blob,n,sha) and blob==bytes.fromhex(expected),
             f'original getter source bytes drift {va:#x}')
        need(read(code_base,code,va+n,16-n)==b'\xcc'*(16-n),
             f'original getter INT3 boundary drift {va:#x}')
        at=WORLD_PRIMARY+slot-rd_base
        need(0<=at<=len(rd)-4 and
             struct.unpack_from('<I',rd,at)[0]==va,
             f'original CWorld primary vtable route drift +{slot:#x}')
    add=read(code_base,code,MANAGER_ON_ADD,MANAGER_ON_ADD_N)
    rem=read(code_base,code,MANAGER_ON_REMOVE,MANAGER_ON_REMOVE_N)
    need(sha_ok(add,MANAGER_ON_ADD_N,MANAGER_ON_ADD_SHA) and
         sha_ok(rem,MANAGER_ON_REMOVE_N,MANAGER_ON_REMOVE_SHA),
         'original CClientEntityList manager add/remove SHA drift')
    # Source manager OnAddEntity asks object for networkable virtual +10
    # and renderable virtual +1C; OnRemoveEntity asks renderable +1C.
    need(b'\xff\x50\x10' in add and b'\xff\x52\x1c' in add and
         b'\xff\x50\x1c' in rem,
         'original manager networkable/renderable vtable access changed')
    # Authentic source manager callbacks are more complex: include
    # renderable state+0xC4, linked-list update and helper calls.
    # None of that is permitted to run in the current native fixture.
    need(b'\xff\x92\xc4\x00\x00\x00' in add and
         b'\xff\x92\xc4\x00\x00\x00' in rem and
         add[-3:]==b'\xc2\x08\x00' and
         rem[-3:]==b'\xc2\x08\x00',
         'manager entity renderable virtual / RET8 source ABI changed')
    print('PASS Phase1749 owner original 2006 PE32: source CWorld ctor +0xB4=FFFFFFFF, six complete 3B/7B/11B '
          'CWorld primary virtual getters +0C/+10/+14/+18/+1C/+20, '
          'original SHA/INT3/vtable routes, genuine +8 networkable, '
          'source renderable owner, owner+0x16C interpolation component; '
          'complete 157B/161B manager callbacks SHA authentic but BLOCKED')

def self_test()->None:
    need(len(METHODS)==6 and len({m[0] for m in METHODS})==6,
         'source six getter map collision')
    for _,_,n,sha,_ in METHODS:
        need(len(sha)==64 and not sha_ok(b'\x90'*n,n,sha),
             'fabricated source CWorld getter was accepted')
    for n,sha in ((MANAGER_ON_ADD_N,MANAGER_ON_ADD_SHA),
                 (MANAGER_ON_REMOVE_N,MANAGER_ON_REMOVE_SHA)):
        need(not sha_ok(b'\x90'*n,n,sha),
             'fabricated source manager callback incorrectly accepted')
    print('PASS Phase1749 original-free six CWorld getter/manager fingerprint refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private original 2006 PE32 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1749: {exc}',file=sys.stderr)
        sys.exit(1)
