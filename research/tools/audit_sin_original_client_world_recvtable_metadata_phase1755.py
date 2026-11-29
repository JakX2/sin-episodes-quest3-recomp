#!/usr/bin/env python3
"""Authenticate original 2006 PE32 CWorld DT_World 9-prop receive metadata.

Complete original 342B static init 0x240FC980 configures:
  0x2433F418 distinct 60B baseclass template,
  9*60B RecvProp array 0x2433F454..0x2433F66F,
  one-time static bit at 0x2433F670.
Complete 34B RecvTable constructor 0x24126A30 stores:
  [table+0]=property array, [+4]=9, [+8]=0, [+0xC]="DT_World",
  byte[+0x10]=byte[+0x11]=0.
The source dynamic data table / proxy function is NOT ported and the
native test exports INERT metadata only; retail RecvTable stays NULL.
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
from audit_sin_original_client_class_descriptor_phase1754 import (
    verify_original as verify_original_descriptor
)
INIT_VA=0x240FC980
INIT_N=342
INIT_SHA="51dd8b18456ae73be9c07739cd3394ef9ca786973a78078fc2fd387299f01b16"
TABLE_CTOR_VA=0x24126A30
TABLE_CTOR_N=34
TABLE_CTOR_SHA="6f9e7546053378e2146df443c8244c8250fa214ff339c5404fefd8c291a05555"
TABLE_VA=0x2433F3FC
ARRAY_VA=0x2433F454
TEMPLATE_VA=0x2433F418
STATIC_BIT_VA=0x2433F670
TABLE_NAME_VA=0x242961DC
PROP_STRIDE=60
NPROPS=9
PROPS=(
    ("baseclass",0x2427643C,None),
    ("m_flWaveHeight",0x24288970,0x480),
    ("m_WorldMins",0x24296264,0x484),
    ("m_WorldMaxs",0x24296258,0x490),
    ("m_bStartDark",0x24296248,0x49C),
    ("m_flMaxOccludeeArea",0x24296234,0x4A0),
    ("m_flMinOccluderArea",0x24296220,0x4A4),
    ("m_flMaxPropScreenSpaceWidth",0x24296204,0x4AC),
    ("m_flMinPropScreenSpaceWidth",0x242961E8,0x4A8),
)
SOURCE_BUILD_CALLS=(
    (0x240FC9C4,0x24126B50),  # baseclass link
    (0x240FC9E1,0x24126D80),  # wave height
    (0x240FCA01,0x24126A60),  # world mins Vec3
    (0x240FCA1E,0x24126A60),  # world maxs Vec3
    (0x240FCA38,0x24126DF0),  # start dark
    (0x240FCA58,0x24126D80),  # max occludee
    (0x240FCA75,0x24126D80),  # min occluder
    (0x240FCA92,0x24126D80),  # max prop screen width
    (0x240FCAB2,0x24126D80),  # min prop screen width
)

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged private original 2006 PE32 client.dll whole SHA changed")
    verify_original_descriptor(original)
    base,code=executable_text(original)
    init=read(base,code,INIT_VA,INIT_N)
    ctor=read(base,code,TABLE_CTOR_VA,TABLE_CTOR_N)
    need(sha_ok(init,INIT_N,INIT_SHA) and
         sha_ok(ctor,TABLE_CTOR_N,TABLE_CTOR_SHA) and
         init[-1:]==b"\xc3" and
         ctor[-3:]==b"\xc2\x0c\x00" and
         read(base,code,INIT_VA+INIT_N,5)==b"\xcc"*5 and
         read(base,code,TABLE_CTOR_VA+TABLE_CTOR_N,5)==b"\xcc"*5,
         "complete 342B static setup and 34B RecvTable ctor source SHA/RET drift")
    need(struct.pack("<I",STATIC_BIT_VA) in init and
         struct.pack("<I",TEMPLATE_VA) in init and
         struct.pack("<I",ARRAY_VA) in init and
         struct.pack("<I",TABLE_VA) in init and
         struct.pack("<I",TABLE_NAME_VA) in init and
         bytes.fromhex("6a09") in init,
         "static prop init guard, 9-property source table and DT_World root drift")
    need(bytes.fromhex("890133c0895104") in ctor and
         bytes.fromhex("894108") in ctor and
         bytes.fromhex("89510c") in ctor and
         bytes.fromhex("884110884111") in ctor,
         "RecvTable native fields +0/+4/+8/+C/+10/+11 changed")
    expected_e8(base,code,0x240FCACB,TABLE_CTOR_VA)
    for call,target in SOURCE_BUILD_CALLS:
        expected_e8(base,code,call,target)
    rd_base,rd,_,_=pe_section(original,".rdata")
    root=TABLE_NAME_VA-rd_base
    need(0<=root<=len(rd)-9 and
         rd[root:root+9]==b"DT_World\x00",
         "original DT_World root table name drift")
    need(len(PROPS)==NPROPS and
         ARRAY_VA+NPROPS*PROP_STRIDE==STATIC_BIT_VA,
         "nine original 60B RecvProp array ends at static guard")
    for i,(name,nameVA,field) in enumerate(PROPS):
        off=nameVA-rd_base
        encoded=name.encode("ascii")+b"\x00"
        need(0<=off<=len(rd)-len(encoded) and
             rd[off:off+len(encoded)]==encoded,
             f"source network property name drift {name}")
        need(struct.pack("<I",nameVA) in init,
             f"static initializer missing source property-name pointer {name}")
        need(struct.pack("<I",ARRAY_VA+PROP_STRIDE*i) in init,
             f"static initializer missing original 60B RecvProp destination {i}")
        if field is not None:
            need(field>=0x480 and field<1200 and
                 struct.pack("<I",field) in init,
                 f"source CWorld declared field offset changed for {name}")
    print("PASS Phase1755 original 2006 PE32: complete 342B "
          "one-time DT_World source builder, 34B RecvTable ctor, "
          "nine 60B RecvProp destinations, baseclass and eight "
          "source property names/offsets +0x480..+0x4AC, "
          "source 9 native E8 constructor helpers and DT_World root; "
          "actual proxies/RecvTable engine ownership BLOCKED")

def self_test()->None:
    need(NPROPS==9 and PROP_STRIDE==60 and
         ARRAY_VA+NPROPS*PROP_STRIDE==STATIC_BIT_VA and
         len({p[0] for p in PROPS})==9 and
         len(SOURCE_BUILD_CALLS)==9,
         "static 9-property CWorld table metadata changed")
    for n,sha in ((INIT_N,INIT_SHA),(TABLE_CTOR_N,TABLE_CTOR_SHA)):
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated original CWorld RecvTable setup unexpectedly accepted")
    print("PASS Phase1755 original-free 342B DT_World/34B table ctor "
          "SHA mutation and 9*60B source geometry refusal")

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
        print(f"FAIL Phase1755: {exc}",file=sys.stderr)
        sys.exit(1)
