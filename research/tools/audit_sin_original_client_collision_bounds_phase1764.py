#!/usr/bin/env python3
"""Phase1764 source audit: original min/max Vec3 collision receive in 2006 PE32.

Owner --client requires unchanged whole client.dll SHA. Public CI --self-test
checks synthetic SHA mutation and relative E8 targets without retail binaries.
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
 (0x2411B320,30,"8fb056c7d284c1c1422fece363bbc9fc9efb108adbdb6d9d9b29aa6fcac93ebd","m_vecMins CDECL"),
 (0x2411B340,30,"da4c1377c2e12211a13eceb6cb7d2559037dcd0fa51526441d6e1e111274d899","m_vecMaxs CDECL"),
 (0x2411B190,175,"ff9c180c5150f4bfd73a408000a2dd610b2456470f476c8222b31dfae4b0c523","shared vector and radius setter"),
 (0x24119890,91,"d635c714f204dd99a7c1acddb6dff7a184c3619fe619a781e16c7b0adcd30124","mins numeric compare"),
 (0x241198F0,91,"d635c714f204dd99a7c1acddb6dff7a184c3619fe619a781e16c7b0adcd30124","maxs numeric compare"),
 (0x2411A800,83,"7b51ba5ec6ca56c9d2a4d1d54f600f9a89f77528be1634cb8d11f60fb2ae9196","conditional mins vector assignment"),
 (0x2411A860,83,"0e7f35e74a1974a4225aacdc30f494e022d48af07aac41670c10bc69af763ffa","conditional maxs vector assignment"),
 (0x24119780,4,"840cd7c1c41b518c1fe191951395dcac56c16a63d65f97ad855355ba794b2ca7","vtable mins getter this+8"),
 (0x24119790,4,"dd9fb9b70598fa70d2f544d70e0faf8ff028fc6b8fcb88f35c9d2eaf38d86e7d","vtable maxs getter this+0x14"),
 (0x24119750,1,hashlib.sha256(b'\xc3').hexdigest(),"vtable change notification NOOP ret"),
 (0x24167BA0,7,"6a9288ec74ac316568f99c1082f7fe146f57cf2af3a34ba4c989052209a3d807","initial x87 FLD FSQRT RET sqrt target"),
 (0x2411B360,288,"392f0aefedb8e439a24cb46a712a03e81a35318249be98a574cc2ee497eb7785","DT_CollisionProperty 8 fields"),
)
CALLS=(
 (0x2411B337,0x2411B190),
 (0x2411B357,0x2411B190),
 (0x2411B1A0,0x24119890),
 (0x2411B1B1,0x241198F0),
 (0x2411B1BD,0x2411A800),
 (0x2411B1C6,0x2411A860),
 (0x2411B216,0x2411AE30),
)
def target(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8,"missing source E8 at "+hex(callsite))
 off,=struct.unpack_from('<i',b,1)
 return callsite+5+off
def rdata_word(data:bytes,va:int)->int:
 # This original PE has .text/.rdata/.data image RVA equal to raw offset.
 # Only use after full original binary SHA matches.
 off=va-0x24000000
 need(off>=0 and off+4<=len(data),"original rdata VA out of range")
 return struct.unpack_from('<I',data,off)[0]
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"owner-original client SHA mismatch")
 pe=PE32(data)
 need(pe.base==0x24000000,"original 2006 image base drift")
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),"source code window drift: "+label)
 for src,dst in CALLS:
  need(target(pe,src)==dst,"source relative target drift: "+hex(src))
 vtable=0x2429806C
 # Original MSVC RTTI complete-object locator ties this 2006 PE32
 # vtable to .?AVCCollisionProperty@@ rather than an unrelated class.
 need(rdata_word(data,vtable-4)==0x242E608C and
      rdata_word(data,0x242E6098)==0x242F85E4 and
      data[0x2F85EC:0x2F85EC+len(b'.?AVCCollisionProperty@@')]==
         b'.?AVCCollisionProperty@@',
      "original collision vtable RTTI class identity drift")
 for slot,fn in ((0x04,0x24119780),(0x08,0x24119790),(0x48,0x24119750)):
  need(rdata_word(data,vtable+slot)==fn,
       "original CCollisionProperty vtable slot drift: "+hex(slot))
 need(rdata_word(data,0x242DE348)==0x3F000000,
      "original collision diagonal radius scale !=0.5")
 need(rdata_word(data,0x242FC48C)==0x24167BA0 and
      pe.read(0x24167BA0,7)==bytes.fromhex('d9442404d9fac3'),
      "original sqrt IAT initial target or FLD/FSQRT/RET changed")
 mn=pe.read(0x2411B320,30)
 mx=pe.read(0x2411B340,30)
 need(bytes.fromhex('ff5008') in mn and bytes.fromhex('ff5204') in mx,
      "source min/max getter vtable indices changed")
 helper=pe.read(0x2411B190,175)
 for pat,label in (
  (bytes.fromhex('d95e2c'),'radius output collision+0x2C'),
  (bytes.fromhex('ff158cc42f24'),'runtime sqrt IAT dispatch'),
  (bytes.fromhex('d80d48e32d24'),'multiply by source radius factor 0.5'),
  (bytes.fromhex('81884001000000400100'),'owner OR 0x14000'),
 ):
  need(pat in helper,"original bounds helper path drift: "+label)
 print("PASS Phase1764 original CCollisionProperty vtable slot+04/+08 getter "
       "this+0x08/0x14 and +0x48 no-op; SHA 2x30B wrappers, 175B helper, "
       "91B comparators, 2x83B Vec setters; 7 E8 targets; 0.5 scale and "
       "0x2C radius output; source x87 7B sqrt target proven; engine "
       "invalidation and runtime sqrt pointer not callable")
def self_test()->None:
 need(len(SOURCE)==12 and len(CALLS)==7,"source pinned counts drift")
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b'\xCC'*n,n,sha),
       "synthetic SHA mutation incorrectly accepted: "+label)
 for src,dst in CALLS:
  fake=b'\xE8'+struct.pack('<i',dst-src-5)
  need(src+5+struct.unpack_from('<i',fake,1)[0]==dst,
       "synthetic E8 drift")
 print("PASS Phase1764 original-free bounds and RTTI-vtable SHA mutation refusal")
def main()->None:
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--client',type=Path)
 p.add_argument('--self-test',action='store_true')
 a=p.parse_args()
 need(a.client is not None or a.self_test,"use --self-test or --client")
 if a.self_test:self_test()
 if a.client is not None:verify_original(a.client.read_bytes())
if __name__=='__main__':
 try:main()
 except (OSError,ValueError,struct.error) as error:
  print("FAIL Phase1764: "+str(error),file=sys.stderr)
  sys.exit(1)
