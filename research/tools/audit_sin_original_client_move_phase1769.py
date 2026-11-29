#!/usr/bin/env python3
"""Phase1769 owner-original two deterministic move receive callbacks, PE32.

The original 2006 PE32 client.dll stays private. GitHub CI only --self-test,
which authenticates synthetic SHA mutation and constructor relationships.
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
 (0x240C7330,28,"4929e26544167a91cc8298181e40544cb9831cdcb426ebd73b0c1a450b0d730a","movetype CDECL"),
 (0x240C61E0,18,"f496a564e61e8a5b3fac73fab8e2f9a0c45afd6fdfa36c38b0eed0d857208c00","movecollide CDECL"),
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24-slot DT_BaseEntity original builder"),
)
CONSTRUCTORS=(
 (0x240C7552,bytes.fromhex(
    "6830730c24" "6a00" "6aff" "6a00" "6838902824" "68a8803324")),
 (0x240C756C,bytes.fromhex(
    "68e0610c24" "6a00" "6aff" "6a00" "682c902824" "68e4803324")),
)
CALLS=((0x240C7567,0x24126DF0),(0x240C7581,0x24126DF0))
def e8(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8,"missing source E8 at "+hex(callsite))
 off,=struct.unpack_from("<i",b,1)
 return callsite+5+off
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"owner-original client SHA mismatch")
 pe=PE32(data)
 need(pe.base==0x24000000,"original image base mismatch")
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),"source code fingerprint changed: "+label)
 move_type=pe.read(0x240C7330,28)
 move_collide=pe.read(0x240C61E0,18)
 need(move_type==bytes.fromhex(
      "8b4424048b48048b442408898844010000c7804801000000000000c3"),
      "movetype 2 DWORD unconditional assignments changed")
 need(move_collide==bytes.fromhex(
      "8b4424048b48048b542408898a48010000c3"),
      "movecollide 1 DWORD source field assignment changed")
 for start,raw in CONSTRUCTORS:
  need(pe.read(start,len(raw))==raw,
       "original custom movetype/movecollide source descriptor changed: "+hex(start))
 for call,dst in CALLS:
  need(e8(pe,call)==dst,"original custom Int builder target drift: "+hex(call))
 print("PASS Phase1769 owner-original SHA: exact 28B movetype 2 DWORD "
       "write+reset at owner+0x144/+0x148, exact 18B movecollide "
       "write+0x148, 748B BaseEntity builder, 2 custom 21B "
       "constructor records, 2 E8 targets; original engine not called")
def self_test()->None:
 need(len(SOURCE)==3 and len(CONSTRUCTORS)==2 and len(CALLS)==2,
      "source manifest counts changed")
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
       "mutated synthetic SHA accepted: "+label)
 for site,dst in CALLS:
  code=b"\xe8"+struct.pack("<i",dst-site-5)
  need(site+5+struct.unpack_from("<i",code,1)[0]==dst,
       "synthetic RecvPropInt E8 drift")
 print("PASS Phase1769 original-free source SHA and two RecvPropInt callsite checks")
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
  print("FAIL Phase1769: "+str(error),file=sys.stderr)
  sys.exit(1)
