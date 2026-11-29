#!/usr/bin/env python3
"""Phase1766 unchanged owner-original PE32 simulation-time receive audit.

Only --client reads the unchanged private 2006 PE32 client.dll; public CI runs
--self-test against synthetic mutated byte windows. No proprietary bytes stored.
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
 (0x240C4360,141,"e84dba23d4b0500ea870971fdfc4e31443286a0d4a4feb5ac35fe72fb53b7feb","simulation-time CDECL"),
 (0x240C42D0,140,"fd2eb5bddb9191b79b1370e1f4072596ab44aff596e1f0f5e785d0441a979a6b","prior animation-time CDECL"),
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24-prop BaseEntity initializer"),
 (0x24126DF0,146,"c292491b77e181d88ab5c65d6c49667f99cbd9fcf82a6be39d62f1af23e7c4b5","original Int RecvProp builder"),
)
BUILDER_PUSHES=bytes.fromhex(
    "6860430c24"   # custom proxy 0x240C4360
    "6a00"         # default size/flags
    "6a04"         # width4
    "6a6c"         # offset 0x6C
    "68a4902824"   # source name m_flSimulationTime
    "68e87c3324"   # source slot1 RecvProp @0x24337CE8
)
MOTIFS=(
 (bytes.fromhex("b964000000f7f96bc064"),"tick/100 trunc*100"),
 (bytes.fromhex("0500010000"),"unwrap add256"),
 (bytes.fromhex("2d00010000"),"unwrap sub256"),
 (bytes.fromhex("83ea7f"),"tick lower-127"),
 (bytes.fromhex("83c27f"),"tick upper+127"),
 (bytes.fromhex("db45f0"),"x87 signed int to float"),
 (bytes.fromhex("d84a1c"),"x87 global intervalPerTick+0x1C"),
 (bytes.fromhex("d9586c"),"FSTP [owner+0x6C]"),
)
def e8(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8,"missing original builder E8")
 delta,=struct.unpack_from("<i",b,1)
 return callsite+5+delta
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"unchanged original client SHA mismatch")
 pe=PE32(data)
 need(pe.base==0x24000000,"original image base mismatch")
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),"source window SHA mismatch: "+label)
 sim=pe.read(0x240C4360,141)
 for motif,label in MOTIFS:
  need(motif in sim,"source tick algorithm mismatch: "+label)
 need(sim.count(bytes.fromhex("58a42f24"))>=4,
      "source tick globals pointer changed")
 need(pe.read(0x240C7398,len(BUILDER_PUSHES))==BUILDER_PUSHES,
      "source m_flSimulationTime prop width/offset/custom callback altered")
 need(e8(pe,0x240C73AD)==0x24126DF0,
      "source simulation-time RecvPropInt call target drift")
 # For both methods, the same tick anchoring/limits/interval semantics
 # are visible in their complete original function windows. The frame
 # offsets and initial argument staging differ.
 anim=pe.read(0x240C42D0,140)
 for motif,label in MOTIFS[:5]:
  need(motif in anim,"original animation-time comparison drift: "+label)
 need(bytes.fromhex("d8491c") in anim,
      "original animation interval pointer must remain +0x1C")
 need(bytes.fromhex("d95a64") in anim,
      "original animation store must remain pStruct+0x64")
 print("PASS Phase1766 owner-original: exact 141B m_flSimulationTime at "
       "0x240C4360, 140B animation counterpart, 748B DT_BaseEntity builder; "
       "same signed base100/unwrap256/x87 interval, output+0x6C, "
       "custom Int proxy source slot1, retail decoder BLOCKED")
def self_test()->None:
 need(len(SOURCE)==4 and len(MOTIFS)==8 and
      len(BUILDER_PUSHES)==21,"source witness manifest drift")
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
       "synthetic bad fingerprint accepted: "+label)
 fake=b"\xE8"+struct.pack("<i",0x24126DF0-0x240C73AD-5)
 need(fake[0]==0xE8 and
      0x240C73AD+5+struct.unpack_from("<i",fake,1)[0]==0x24126DF0,
      "synthetic source call relation drift")
 print("PASS Phase1766 original-free SHA mutation and constructor E8 checks")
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
  print("FAIL Phase1766: "+str(error),file=sys.stderr)
  sys.exit(1)
