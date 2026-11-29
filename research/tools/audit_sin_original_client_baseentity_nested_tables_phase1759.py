#!/usr/bin/env python3
"""Authenticate original 2006 PE32 CBaseEntity three nested RecvTables.

Source tree: CWorld DT_World baseclass -> DT_BaseEntity 24 records ->
  [0]  DT_AnimTimeMustBeFirst, 1 record;
  [21] DT_PredictableId, 2 records;
  [19] DT_CollisionProperty, 8 records.
All child names, record arrays, original complete initializer SHAs
and base parent pointer VAs are authenticated. All 11 custom/nested
game receiving callbacks remain unimplemented in the native fixture.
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
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_baseentity_recvtable_phase1758 import (
    verify_original as verify_original_base
)
TABLES=(
 (0x240C4440,96,
  "a4ef3b5f0dddeda32471bac4ccfcd4ab6314ce1ec009b098a33a0f27c9e67a13",
  0x24337944,0x24337A74,0x24337AB0,0x24288C94,
  "DT_AnimTimeMustBeFirst",1,0,
  (("m_flAnimTime",0x24285C88),)),
 (0x240C44A0,118,
  "1bf7d68f5743fe9557f00cac25edf26dc62ba7c01b88cc7e204addff7e833c66",
  0x2433795C,0x24337AF4,0x24337B6C,0x24288CAC,
  "DT_PredictableId",2,21,
  (("m_PredictableID",0x2428616C),
   ("m_bIsPlayerSimulated",0x24286154))),
 (0x2411B360,288,
  "392f0aefedb8e439a24cb46a712a03e81a35318249be98a574cc2ee497eb7785",
  0x2435878C,0x24358584,0x24358764,0x242980F8,
  "DT_CollisionProperty",8,19,
  (("m_vecMins",0x2427BA14),
   ("m_vecMaxs",0x2427BA08),
   ("solid",0x2429816C),
   ("solidflags",0x24298160),
   ("m_nSurroundType",0x24298150),
   ("m_flTriggerBloat",0x24297FE8),
   ("m_vecSpecifiedSurroundingMins",0x24298130),
   ("m_vecSpecifiedSurroundingMaxs",0x24298110))),
)
BASE_BUILDER=0x240C7350
BASE_BYTES=748

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged 2006 PE32 client.dll whole SHA mismatch")
    verify_original_base(original)
    start,code=executable_text(original)
    rd_base,rd,_,_=pe_section(original,".rdata")
    parent=read(start,code,BASE_BUILDER,BASE_BYTES)
    for init,n,sha,table,arr,guard,name_va,name,count,parent_slot,fields in TABLES:
        body=read(start,code,init,n)
        need(sha_ok(body,n,sha) and
             body[-1:]==b"\xc3" and
             body[:2]==b"\xf6\x05" and
             struct.pack("<I",guard) in body and
             struct.pack("<I",arr) in body and
             struct.pack("<I",table) in body and
             struct.pack("<I",name_va) in body and
             arr+60*count==guard,
             "source nested initializer full fingerprint/table geometry changed: "+name)
        off=name_va-rd_base
        expected=name.encode("ascii")+b"\0"
        need(0<=off<=len(rd)-len(expected) and
             rd[off:off+len(expected)]==expected,
             "source nested table name changed: "+name)
        need(struct.pack("<I",table) in parent and
             parent_slot in (0,19,21),
             "BaseEntity original parent does not link child table: "+name)
        need(len(fields)==count,"nested original field inventory drift")
        for i,(field,field_va) in enumerate(fields):
            at=field_va-rd_base
            e=field.encode("ascii")+b"\0"
            need(0<=at<=len(rd)-len(e) and rd[at:at+len(e)]==e,
                 "source nested property name changed: "+field)
            need(struct.pack("<I",field_va) in body and
                 struct.pack("<I",arr+60*i) in body,
                 "source nested RecvProp destination changed: "+field)
    # Three tables are made via original native 34B RecvTable ctor,
    # counts and table-name pointers are explicitly source-authored.
    for va in (0x240C4495,0x240C450B,0x2411B475):
        expected_e8(start,code,va,0x24126A30)
    print("PASS Phase1759 original 2006 PE32: three full 96B/118B/"
          "288B nested DT_BaseEntity source builders SHA, 1+2+8 "
          "60B RecvProps, three native table constructors, all "
          "original name/array/guard addresses and base parent links; "
          "original game side-effect proxies/decoder BLOCKED")

def self_test()->None:
    need(len(TABLES)==3 and
         sum(t[8] for t in TABLES)==11 and
         {t[9] for t in TABLES}=={0,19,21},
         "nested receive source record counts or parent slots changed")
    for t in TABLES:
        need(len(t[2])==64 and
             not sha_ok(b"\x90"*t[1],t[1],t[2]),
             "source nested table mutation fingerprint accepted")
    print("PASS Phase1759 original-free three nested 1+2+8 "
          "RecvTable source SHA/guard geometry mutation refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print("FAIL Phase1759: "+str(exc),file=sys.stderr)
        sys.exit(1)
