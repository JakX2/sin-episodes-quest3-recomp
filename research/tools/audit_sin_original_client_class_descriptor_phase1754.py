#!/usr/bin/env python3
"""Authenticate original 2006 PE32 CWorld six-word ClientClass metadata.

The original 24-byte .data descriptor at 0x242FA3BC is:
  creator 0x240FC920 | no event creator | "CWorld" 0x242965F4
  original RecvTable 0x2433F3FC | no next link | initial class ID=0.
The separate CWorld+8 IClientNetworkable tertiary vtable 0x2429628C
slot+8 -> COMPLETE 6B GetClientClass 0x240FC970 that returns descriptor.

Native host fixture reconstructs field offsets and getter ABI, but the
original RecvTable/global instance is UNPORTed; its pointer must stay
NULL in the fixture, and no real CHLClient ClientClass is published.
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
from audit_sin_original_client_class_creator_phase1753 import (
    verify_original as verify_original_creator
)
SOURCE_DESCRIPTOR=0x242FA3BC
SOURCE_DESCRIPTOR_N=24
SOURCE_DESCRIPTOR_SHA="010da88bb07d53fbf7d58f39200be7b4a0e39077e1c9fc6368a3528996e28dc4"
SOURCE_CREATOR=0x240FC920
SOURCE_NAME=0x242965F4
SOURCE_RECVTABLE=0x2433F3FC
SOURCE_WORLD_TERTIARY_VTABLE=0x2429628C
SOURCE_GETCLASS=0x240FC970
SOURCE_GETCLASS_N=6
SOURCE_GETCLASS_SHA="45b791b0c9300d6c2bfbb3a2bff1bcbec0b99f02ef41dec3f460398d3db48f8f"
SOURCE_RECVTABLE_NAME=0x242961DC

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged private original 2006 PE32 client.dll whole SHA changed")
    verify_original_creator(original)
    data_base,data,_,_=pe_section(original,".data")
    rd_base,rd,_,_=pe_section(original,".rdata")
    at=SOURCE_DESCRIPTOR-data_base
    need(0<=at<=len(data)-SOURCE_DESCRIPTOR_N,
         "original CWorld descriptor no longer in .data")
    raw=data[at:at+SOURCE_DESCRIPTOR_N]
    need(sha_ok(raw,SOURCE_DESCRIPTOR_N,SOURCE_DESCRIPTOR_SHA) and
         raw==struct.pack("<6I",
                         SOURCE_CREATOR,0,SOURCE_NAME,SOURCE_RECVTABLE,0,0),
         "original 24B ClientClass six source DWORDs drift")
    name_at=SOURCE_NAME-rd_base
    dt_at=SOURCE_RECVTABLE_NAME-rd_base
    need(0<=name_at<=len(rd)-7 and
         rd[name_at:name_at+7]==b"CWorld\x00" and
         0<=dt_at<=len(rd)-9 and
         rd[dt_at:dt_at+9]==b"DT_World\x00",
         "original CWorld/DT_World source strings differ")
    base,code=executable_text(original)
    get=read(base,code,SOURCE_GETCLASS,SOURCE_GETCLASS_N)
    need(sha_ok(get,SOURCE_GETCLASS_N,SOURCE_GETCLASS_SHA) and
         get==bytes.fromhex("b8bca32f24c3") and
         read(base,code,SOURCE_GETCLASS+SOURCE_GETCLASS_N,10)==b"\xcc"*10,
         "complete source GetClientClass six bytes or INT3 boundary drift")
    vt_at=SOURCE_WORLD_TERTIARY_VTABLE+8-rd_base
    need(0<=vt_at<=len(rd)-4 and
         struct.unpack_from("<I",rd,vt_at)[0]==SOURCE_GETCLASS,
         "original CWorld+8 networkable tertiary vtable+8 getter routing drift")
    print("PASS Phase1754 original 2006 PE32 SHA: complete 24B "
          "CWorld ClientClass .data descriptor, six native DWORDs "
          "creator/name/RecvTable/next/classID, CWorld and DT_World "
          "strings, CWorld+8 networkable vtable+8 complete 6B "
          "GetClientClass returning source global descriptor; "
          "original RecvTable unported and BLOCKED")

def self_test()->None:
    need(SOURCE_DESCRIPTOR_N==24 and SOURCE_GETCLASS_N==6 and
         len(SOURCE_DESCRIPTOR_SHA)==len(SOURCE_GETCLASS_SHA)==64,
         "original source ClientClass descriptor metadata drift")
    for n,sha in ((SOURCE_DESCRIPTOR_N,SOURCE_DESCRIPTOR_SHA),
                 (SOURCE_GETCLASS_N,SOURCE_GETCLASS_SHA)):
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated original CWorld ClientClass descriptor accepted")
    print("PASS Phase1754 original-free ClientClass 24B descriptor and 6B "
          "networkable GetClientClass source SHA mutation refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path,
                   help="owner-private unchanged 2006 PE32 client.dll")
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print(f"FAIL Phase1754: {exc}",file=sys.stderr)
        sys.exit(1)
