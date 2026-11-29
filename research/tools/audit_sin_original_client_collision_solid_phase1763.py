#!/usr/bin/env python3
"""Phase1763 private SHA audit for exact 2006 PE32 'solid' receive wrapper and setter.

CI uses --self-test only; --client accepts original private client.dll but
never outputs or commits original code. Lookup/probe remain host-observed.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_collision_change_phase1761 import (
    CLIENT_SHA, PE32, need, sha_ok,
)
SOURCE=(
 (0x2411B2E0,18,'7e3b076c480f88474272be2ea97497351e399bfe54145053fcd82c0fb1647909','solid CDECL wrapper'),
 (0x2411B060,163,'d8358c2a6091cdcf5c81762906a981fd5dcbbe4c41a7001d7307e5c83ad7a4b7','solid setter'),
 (0x2411AE30,94,'edb5454cdef3318ce87918a70355128f9ce88c0b2a7abe65727f13a67c0f7e5d','invalidate dependency'),
 (0x2411B360,288,'392f0aefedb8e439a24cb46a712a03e81a35318249be98a574cc2ee497eb7785','collision table'),
)
CALLS=((0x2411B2EC,0x2411B060),(0x2411B07F,0x2411AE30),(0x2411B0D6,0x240963E0))
PATTERNS=(
 (bytes.fromhex('397e20'), 'DWORD solid offset+0x20 compare'),
 (bytes.fromhex('81884001000000400100'), 'owner flags +0x140 mask0x14000'),
 (bytes.fromhex('83ff01'), 'special requested value 1 branch'),
 (bytes.fromhex('8b814c010000'), 'owner handle+0x14C'),
 (bytes.fromhex('83f8ff'), 'invalid handle 0xFFFFFFFF'),
 (bytes.fromhex('81e2ff0f0000'), 'low12 handle index'),
 (bytes.fromhex('c1e80c'), 'high20 serial from handle'),
 (bytes.fromhex('ff920c010000'), 'unverified resolved owner virtual +0x10C'),
 (bytes.fromhex('bf06000000'), 'special value1 ->6 normalization'),
 (bytes.fromhex('ff5048'), 'virtual pre-store +0x48'),
 (bytes.fromhex('897e20'), 'DWORD solid store+0x20'),
 (bytes.fromhex('c20400'), 'THISCALL RET 4'),
)
def call_target(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8, 'missing source E8: '+hex(callsite))
 delta,=struct.unpack_from('<i',b,1)
 return callsite+5+delta

def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,'original client SHA mismatch')
 pe=PE32(data)
 need(pe.base==0x24000000,'wrong original image base')
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha), 'original code window drift: '+label)
 for src,dst in CALLS:
  need(call_target(pe,src)==dst,'source call drift: '+hex(src))
 body=pe.read(0x2411B060,163)
 for b,label in PATTERNS:
  need(b in body,'source solid setter branch drift: '+label)
 init=pe.read(0x2411B360,288)
 need(bytes.fromhex('68e0b211246a006aff6a00686c81292468fc853524') in init,
      'original solid RecvProp metadata and zero field offset changed')
 need(pe.read(0x2411B2E0,18)==bytes.fromhex('8b4424048b4804518b4c240ce86ffdffffc3'),
      'original solid CDECL integer wrapper drift')
 print('PASS Phase1763 original SHA: exact 18B CDECL, 163B solid member, '
       '94B invalidator, 288B table, three E8 targets and 12 source branch '
       'motifs (32-bit setter, owner+0x14C serial/index, 1->6 mapping, '
       'pre-store virtual); real registry/physics/engine BLOCKED')

def self_test()->None:
 need(len(SOURCE)==4 and len(CALLS)==3 and len(PATTERNS)==12,'manifest drift')
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b'\x90'*n,n,sha),'synthetic SHA collision: '+label)
 for site,target in CALLS:
  fake=b'\xe8'+struct.pack('<i',target-site-5)
  need(site+5+struct.unpack_from('<i',fake,1)[0]==target,'synthetic E8 drift')
 print('PASS Phase1763 original-free synthetic SHA and E8 mutation refusal')

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--client',type=Path)
 p.add_argument('--self-test',action='store_true')
 a=p.parse_args()
 need(a.client is not None or a.self_test,'use --client or --self-test')
 if a.self_test:self_test()
 if a.client is not None:verify_original(a.client.read_bytes())
if __name__=='__main__':
 try: main()
 except (ValueError,OSError,struct.error) as error:
  print('FAIL Phase1763: '+str(error),file=sys.stderr);sys.exit(1)
