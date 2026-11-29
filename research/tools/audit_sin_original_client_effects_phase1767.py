#!/usr/bin/env python3
"""Phase1767 owner-original PE32 m_fEffects receive and invalidation audit.

Public CI --self-test uses synthetic SHA/callsite mutations only.
--client requires the private unchanged 2006 PE32 client.dll; never outputs it.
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
 (0x240C4420,18,"4429a7daca92de08fcc835e131c436123c28dc87645a1927807854dbf3b51c03","effects CDECL wrapper"),
 (0x24094260,20,"2bddc789de0d50068c8abb280321bc91f02b3ce6f2f40fb62ef9f13775a03e28","effects compare-and-store member"),
 (0x240C90B0,107,"3b67e75c16412f5d3ea3f971b11f0425cca7b96c4e610ad91c8f7d48537c0184","effects original engine invalidator"),
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24x60B BaseEntity initializer"),
)
CALLS=((0x240C442C,0x24094260),
       (0x2409426C,0x240C90B0),
       (0x240C7421,0x24126DF0))
CONSTRUCTOR=bytes.fromhex(
 "6820440c24"  # CDECL original effects custom callback
 "6a00"        # constructor flags
 "6a04"        # size DWORD
 "6a78"        # offset +0x78
 "68b85c2824"  # m_fEffects original source name VA
 "68d87d3324"  # original BaseEntity[5] record VA
)
def source_e8(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8,"missing source E8 at "+hex(callsite))
 off,=struct.unpack_from("<i",b,1)
 return callsite+5+off
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"original client SHA mismatch")
 pe=PE32(data)
 need(pe.base==0x24000000,"source image base mismatch")
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),"source window SHA drift: "+label)
 wrapper=pe.read(0x240C4420,18)
 setter=pe.read(0x24094260,20)
 need(wrapper==bytes.fromhex("8b4424048b4804518b4c240ce82ffefcffc3"),
      "effects CDECL wrapper arg staging/return changed")
 need(setter==bytes.fromhex("8b4424043b41787408894178e83f4e0300c20400"),
      "effects setter compare/write/invalidate RET4 changed")
 need(pe.read(0x240C740C,len(CONSTRUCTOR))==CONSTRUCTOR,
      "original m_fEffects RecvProp builder source args drift")
 for src,dst in CALLS:
  need(source_e8(pe,src)==dst,"original relative call target drift: "+hex(src))
 invalid=pe.read(0x240C90B0,107)
 for motif,label in (
  (bytes.fromhex("ff500c"),"vtable slot +0x0C"),
  (bytes.fromhex("ff5220"),"vtable slot +0x20"),
  (bytes.fromhex("66c786b8000000ffff"),"render handle reset +0xB8"),
  (bytes.fromhex("66c78636010000ffff"),"spatial handle reset +0x136")
 ):
  need(motif in invalid,"engine invalidator dependency drift: "+label)
 print("PASS Phase1767 private owner-original SHA: 18B CDECL, 20B "
       "effects compare/store +0x78, 107B original engine invalidator, "
       "748B BaseEntity builder, 3 exact E8 targets and custom "
       "m_fEffects record 5; runtime invalidation BLOCKED")
def self_test()->None:
 need(len(SOURCE)==4 and len(CALLS)==3 and len(CONSTRUCTOR)==21,
      "manifest drift")
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
       "mutated synthetic SHA incorrectly accepted: "+label)
 for src,dst in CALLS:
  code=b"\xe8"+struct.pack("<i",dst-src-5)
  need(src+5+struct.unpack_from("<i",code,1)[0]==dst,
       "synthetic E8 drift")
 print("PASS Phase1767 original-free SHA mutation and three E8 checks")
def main()->None:
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument("--client",type=Path)
 p.add_argument("--self-test",action="store_true")
 a=p.parse_args()
 need(a.client is not None or a.self_test,"provide --self-test or --client")
 if a.self_test:self_test()
 if a.client is not None:verify_original(a.client.read_bytes())
if __name__=="__main__":
 try:main()
 except (OSError,ValueError,struct.error) as error:
  print("FAIL Phase1767: "+str(error),file=sys.stderr)
  sys.exit(1)
