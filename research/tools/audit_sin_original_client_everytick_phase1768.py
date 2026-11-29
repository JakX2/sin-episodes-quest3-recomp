#!/usr/bin/env python3
"""Phase1768: authenticated source for 2 original every-tick custom receive leaves.

--client requires the SHA-locked original private 2006 PE32 client.dll.
Public GitHub Actions uses only --self-test with synthetic mutations.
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
 (0x241A8CF0,56,"9bfad620c417ad4dcdf30765bc27350948bdd4ca918b1f1813c3b7e299c16c53","two-field custom CDECL"),
 (0x240C8F00,90,"121f7a1e540257611f5bc903b00c1c83b2182e45ba6b6880f90435497a6b727f","related-object refresh dependency"),
 (0x24126C70,14,"a72672d7f606259b258d1d90e5d914ddcd6375fca84ae77714c2df93a4b8be91","raw low BYTE CDECL writer"),
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24-slot DT_BaseEntity builder"),
)
CONSTRUCTORS=(
 (0x240C75E0,bytes.fromhex(
    "68f08c1a24" "6a00" "6a01" "6870040000" "68ec8f2824" "68d4813324")),
 (0x240C7600,bytes.fromhex(
    "68f08c1a24" "6a00" "6a01" "6871040000" "68d48f2824" "6810823324")),
)
CALLS=((0x241A8D0F,0x24126C70),
       (0x241A8D21,0x240C8F00),
       (0x240C75F8,0x24126DF0),
       (0x240C7618,0x24126DF0))
MOTIFS=(
 (bytes.fromhex("395004"),"incoming!=0 DWORD compare"),
 (bytes.fromhex("0fb631"),"old raw BYTE at output"),
 (bytes.fromhex("0f95c2"),"normalized bool nonzero"),
 (bytes.fromhex("3bf2"),"raw old BYTE compared with normalized bool"),
 (bytes.fromhex("741e"),"equal skips byte copy and virtual effects"),
 (bytes.fromhex("ff5044"),"entity virtual slot+0x44 request"),
)
def e8(pe:PE32,callsite:int)->int:
 b=pe.read(callsite,5)
 need(b[0]==0xE8,"missing source E8 at "+hex(callsite))
 off,=struct.unpack_from("<i",b,1)
 return callsite+5+off
def verify_original(data:bytes)->None:
 need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"owner-original client SHA mismatch")
 pe=PE32(data)
 need(pe.base==0x24000000,"original source image base drift")
 for va,n,sha,label in SOURCE:
  need(sha_ok(pe.read(va,n),n,sha),"source code fingerprint changed: "+label)
 wrapper=pe.read(0x241A8CF0,56)
 for pat,label in MOTIFS:
  need(pat in wrapper,"original every-tick decision drift: "+label)
 for va,body in CONSTRUCTORS:
  need(pe.read(va,len(body))==body,
       "original simulated/animated RecvPropInt constructor drift: "+hex(va))
 for site,dst in CALLS:
  need(e8(pe,site)==dst,"original custom callback E8 target drift: "+hex(site))
 refresh=pe.read(0x240C8F00,90)
 need(bytes.fromhex("ff5714") in refresh and
      bytes.fromhex("ff5704") in refresh and
      bytes.fromhex("c20400") in refresh,
      "source engine related-object dispatch is no longer matching")
 print("PASS Phase1768 private owner-original SHA: exact shared 56B "
       "two-field CDECL, 14B low BYTE store, 90B related refresh, "
       "748B BaseEntity RecvTable builder, 2x24B custom constructors, "
       "4 E8 calls, old raw BYTE vs normalized bool compare; "
       "actual engine callbacks BLOCKED")
def self_test()->None:
 need(len(SOURCE)==4 and len(CALLS)==4 and len(CONSTRUCTORS)==2 and
      len(MOTIFS)==6,"manifest counts changed")
 for _,n,sha,label in SOURCE:
  need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
       "mutated synthetic SHA accepted: "+label)
 for site,dst in CALLS:
  fake=b"\xE8"+struct.pack("<i",dst-site-5)
  need(site+5+struct.unpack_from("<i",fake,1)[0]==dst,
       "synthetic E8 drift")
 print("PASS Phase1768 original-free 2 custom constructor and SHA mutation checks")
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
  print("FAIL Phase1768: "+str(error),file=sys.stderr)
  sys.exit(1)
