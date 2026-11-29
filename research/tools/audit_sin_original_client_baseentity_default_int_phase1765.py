#!/usr/bin/env python3
"""Phase1765 SHA-authenticated eight default original DT_BaseEntity integer props.

The unchanged 748B original source initializer supplies eight sequences of
six explicit PUSH args to original RecvPropInt 0x24126DF0. Each has a NULL
custom proxy, so builder selects original 14B native DWORD/byte leaf.
Owner --client is private only. CI --self-test has no retail binary.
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
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24x60B BaseEntity initializer"),
 (0x24126DF0,146,"c292491b77e181d88ab5c65d6c49667f99cbd9fcf82a6be39d62f1af23e7c4b5","int receive-property builder"),
 (0x24126C90,14,"4c10fc0974c78557d955abfeaa3ce9ffdcec438069cd51b103595d7cdc569d81","default DWORD CDECL write"),
 (0x24126C70,14,"a72672d7f606259b258d1d90e5d914ddcd6375fca84ae77714c2df93a4b8be91","default byte CDECL write"),
)
# index, byte offset, data size, original name VA, push-start, E8 callsite
FIELDS=(
 (4,0x08C,4,0x2427AFB4,0x240C73EF,0x240C7404),
 (6,0x07C,4,0x242861A4,0x240C7426,0x240C7438),
 (7,0x054,4,0x242861B4,0x240C743D,0x240C744F),
 (8,0x05C,4,0x2427DBFC,0x240C7457,0x240C7469),
 (9,0x0A0,4,0x24288DCC,0x240C746E,0x240C7483),
 (10,0x2E4,4,0x24289090,0x240C7488,0x240C749D),
 (16,0x150,1,0x24289044,0x240C7535,0x240C754A),
 (20,0x46C,4,0x24289014,0x240C75A9,0x240C75BE),
)
def source_e8(pe:PE32,va:int)->int:
 b=pe.read(va,5)
 need(b[0]==0xE8,'original callback builder E8 missing: '+hex(va))
 off,=struct.unpack_from('<i',b,1)
 return va+5+off
def six_push_args(pe:PE32,start:int,end:int)->tuple[int,...]:
 args=[]
 cursor=start
 for _ in range(6):
  op=pe.read(cursor,1)[0]
  if op==0x6A:
   args.append(struct.unpack('<b',pe.read(cursor+1,1))[0])
   cursor+=2
  elif op==0x68:
   args.append(struct.unpack('<I',pe.read(cursor+1,4))[0])
   cursor+=5
  else:
   raise ValueError('not six original pushes at '+hex(cursor))
 need(cursor==end,'original six RecvPropInt pushes no longer contiguous: '+hex(start))
 return tuple(args)
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,'original SHA mismatch')
 pe=PE32(data)
 need(pe.base==0x24000000,'wrong original PE32 image base')
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),'original code fingerprint changed: '+label)
 builder=pe.read(0x24126DF0,146)
 need(bytes.fromhex('b8906c1224') in builder and
      bytes.fromhex('b8706c1224') in builder,
      'source default DWORD/BYTE proxy selection changed')
 for i,offset,width,name,start,call in FIELDS:
  args=six_push_args(pe,start,call)
  expected=(0,0,width,offset,name,0x24337CAC+i*60)
  need(args==expected,
       'original default RecvPropInt args mismatch at '+hex(start)+
       ': '+str(args))
  need(source_e8(pe,call)==0x24126DF0,
       'original RecvPropInt call target drift: '+hex(call))
 print('PASS Phase1765 original: exact 748B DT_BaseEntity initializer, '
       '146B Int builder, 14B native DWORD and BYTE proxies; '
       'eight six-PUSH constructor calls, 7x4B+1x1B source writes, '
       'no custom callbacks; retail engine BLOCKED')
def self_test()->None:
 need(len(SOURCE)==4 and len(FIELDS)==8,'source manifest count drift')
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b'\xcc'*n,n,sha),
       'fake mutated SHA accepted: '+label)
 for idx,offset,width,name,start,call in FIELDS:
  need(0<=idx<24 and width in (1,4) and offset+width<=1200,
       'invalid original mapping')
  need(start<call and call-start in (18,21) and name,
       'unexpected source push geometry')
 print('PASS Phase1765 original-free 8-field SHA mutation and constructor geometry')
def main()->None:
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--client',type=Path)
 p.add_argument('--self-test',action='store_true')
 a=p.parse_args()
 need(a.client is not None or a.self_test,'use --client or --self-test')
 if a.self_test:self_test()
 if a.client is not None:verify_original(a.client.read_bytes())
if __name__=='__main__':
 try:main()
 except (OSError,ValueError,struct.error) as error:
  print('FAIL Phase1765: '+str(error),file=sys.stderr)
  sys.exit(1)
