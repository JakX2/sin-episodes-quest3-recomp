#!/usr/bin/env python3
"""Phase1772 original 2006 PE32 client.dll: all direct class-head registrars.

The 1,582-entry CRT startup list includes exactly 66 complete 21-byte
preinitialized-descriptor registrars and 125 complete 61-byte inline
initializers; both prepend distinct 24-byte ClientClass records. These 191
code paths account for EVERY direct absolute-address class-head store in
original .text. An indirect/higher-level registration path is not disproven.

--client requires the SHA-locked private owner-original 2006 client.dll.
--self-test is original-free, with synthetic mutations and constructor cases.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_class_head_phase1771 import (
    CLIENT_SHA, PE32, need, section, section_bytes,
    CRT_TABLE_START, CRT_TABLE_END, CRT_TABLE_SHA,
    extract as extract_66,
)

EXACT_SIMPLE_COUNT=66
EXACT_INLINE_COUNT=125
EXACT_TOTAL_COUNT=EXACT_SIMPLE_COUNT+EXACT_INLINE_COUNT
NORMALIZED_191_SHA="a203815497aac4e43cb927ee28b588177162a2218693e0a0c972079d36176464"
SIMPLE_PREFIX=bytes.fromhex("a190fd3324a3")
COMPLEX_PREFIX=bytes.fromhex("a190fd3324c705")
DIRECT_HEAD_STORE=bytes.fromhex("c70590fd3324")
DIRECT_HEAD_LOAD=bytes.fromhex("a190fd3324")
CTOR_HEAD_STORE=bytes.fromhex("a390fd3324")
CTOR_HEAD_LOAD=bytes.fromhex("8b0d90fd3324")

def decode_one(blob:bytes)->tuple[str,int,int,int,int,int]|None:
    """Returns family, descriptor, creator, event creator, name, table."""
    if (len(blob)>=21 and blob[:6]==SIMPLE_PREFIX and
        blob[10:16]==DIRECT_HEAD_STORE and blob[20]==0xC3):
        descriptor,=struct.unpack_from("<I",blob,16)
        link,=struct.unpack_from("<I",blob,6)
        need(link==descriptor+16,"simple next-field address drift")
        return ("simple",descriptor,0,0,0,0)
    if (len(blob)>=61 and blob[:7]==COMPLEX_PREFIX and
        all(blob[k:k+2]==b"\xc7\x05" for k in (15,25,35)) and
        blob[45]==0xA3 and blob[50:56]==DIRECT_HEAD_STORE and
        blob[60]==0xC3):
        name_field,name=struct.unpack_from("<II",blob,7)
        creator_field,creator=struct.unpack_from("<II",blob,17)
        event_field,event=struct.unpack_from("<II",blob,27)
        table_field,table=struct.unpack_from("<II",blob,37)
        next_field,=struct.unpack_from("<I",blob,46)
        descriptor,=struct.unpack_from("<I",blob,56)
        need((name_field,creator_field,event_field,table_field,next_field)==
             (descriptor+8,descriptor,descriptor+4,descriptor+12,descriptor+16),
             "inline ClientClass descriptor absolute stores not source-shaped")
        return ("inline",descriptor,creator,event,name,table)
    return None

def catalog(data:bytes,image:PE32):
    raw=section_bytes(image,b".data",CRT_TABLE_START,
                      CRT_TABLE_END-CRT_TABLE_START+4)
    need(hashlib.sha256(raw).hexdigest()==CRT_TABLE_SHA,
         "whole original CRT function pointer table changed")
    values=struct.unpack("<"+str(len(raw)//4)+"I",raw)
    need(len(values)==1584 and values[0]==values[-1]==0 and
         len(set(values[1:-1]))==1582,
         "original CRT array count / sentinel uniqueness drift")
    out=[]
    data_rva,data_virtual,_,_=section(image,b".data")
    for ordinal,func in enumerate(values[1:-1],start=1):
        need(0x24001000<=func<0x24276000,
             "initializer pointer outside original executable text")
        source=image.read(func,61)
        parsed=decode_one(source)
        if parsed is None:continue
        family,descriptor,creator,event,name_va,table=parsed
        off=descriptor-image.base-data_rva
        need(off>=0 and off+24<=data_virtual,
             "initializer references descriptor outside original .data")
        if family=="simple":
            record=section_bytes(image,b".data",descriptor,24)
            creator,event,name_va,table,next_field,class_id=(
                struct.unpack("<6I",record))
            need(next_field==0 and class_id==0,
                 "simple static descriptor not originally unlinked")
        else:
            need(creator or event,"inline class has neither creator")
        need((creator==0 or 0x24001000<=creator<0x24276000) and
             (event==0 or 0x24001000<=event<0x24276000) and
             0x242F3000<=table<0x24390000,
             "original ClientClass creator/event/table pointer drift")
        name_bytes=section_bytes(image,b".rdata",name_va,96)
        name=name_bytes.split(b"\x00",1)[0].decode("ascii")
        need(name and name.isprintable() and len(name)<=95,
             "unreadable original network class name")
        out.append((ordinal,func,family,descriptor,creator,event,
                    name_va,table,name))
    return out

def manifest(rows)->str:
    return "\n".join(
        f"{index:04d}|{func:08X}|{family}|{record:08X}|{creator:08X}|"
        f"{event:08X}|{name_va:08X}|{table:08X}|{name}"
        for index,func,family,record,creator,event,name_va,table,name in rows
    )+"\n"

def verify_original(data:bytes,show_classes:bool=False)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,
         "owner original client.dll SHA-256 mismatch")
    image=PE32(data)
    need(image.base==0x24000000,"original 2006 PE32 base mismatch")
    rows=catalog(data,image)
    simple=[row for row in rows if row[2]=="simple"]
    inline=[row for row in rows if row[2]=="inline"]
    need(len(simple)==66 and len(inline)==125 and len(rows)==191,
         "original class family count drift")
    need(len({row[3] for row in rows})==191 and
         len({row[-1] for row in rows})==191 and
         all(rows[i][0]<rows[i+1][0] for i in range(len(rows)-1)),
         "descriptor/name uniqueness or CRT order drift")
    need(hashlib.sha256(manifest(rows).encode()).hexdigest()==NORMALIZED_191_SHA,
         "191 source class descriptor / creator / order / name manifest drift")
    known=extract_66(image)
    need({r[1] for r in simple}=={r[0] for r in known} and len(known)==66,
         "Phase1771 simple static registration subset changed")
    _,text_vsz,text_rawsize,text_raw=section(image,b".text")
    code=data[text_raw:text_raw+min(text_vsz,text_rawsize)]
    # 191 constant head stores in 191 direct class registrar functions,
    # 191 corresponding A1 head loads plus the six-byte getter;
    # only one A3 head store from the generic 46-byte constructor.
    need(code.count(DIRECT_HEAD_STORE)==191 and
         code.count(DIRECT_HEAD_LOAD)==192 and
         code.count(CTOR_HEAD_STORE)==1 and
         code.count(CTOR_HEAD_LOAD)==1,
         "original class-head direct load/store xrefs no longer covered")
    names={r[-1] for r in rows}
    need({"CWorld","CPrecipitation","CTEGaussExplosion",
          "CNPC_EliteGrunt","CWeaponPistol","CWeaponCrowbar"} <= names,
         "expected source class registrations missing")
    if show_classes:
        print(manifest(rows),end="")
    print("PASS Phase1772 SHA-authenticated original: 66 simple 21B and "
          "125 inline 61B direct ClientClass registrars, 191 unique network "
          "names/records, deterministic CRT ordinal and creator/event/table "
          "pointers, complete direct g_pClientClassHead original xrefs; "
          "generic ctor/indirect lifecycle and retail engine BLOCKED")

def self_test()->None:
    need(EXACT_TOTAL_COUNT==191 and len(NORMALIZED_191_SHA)==64,
         "source family counts or normalized digest malformed")
    rec=0x30001000
    simple=SIMPLE_PREFIX+struct.pack("<I",rec+16)+DIRECT_HEAD_STORE+(
        struct.pack("<I",rec))+b"\xc3"
    need(len(simple)==21 and decode_one(simple)[0:2]==("simple",rec),
         "synthetic original 21B source family refused")
    bad=bytearray(simple);bad[6]^=0x01
    try:decode_one(bytes(bad))
    except ValueError:pass
    else:raise ValueError("malformed synthetic simple linked record accepted")
    inline=(COMPLEX_PREFIX+struct.pack("<II",rec+8,0x242890A4)+
            b"\xc7\x05"+struct.pack("<II",rec,0x240C43A0)+
            b"\xc7\x05"+struct.pack("<II",rec+4,0)+
            b"\xc7\x05"+struct.pack("<II",rec+12,0x24337974)+
            b"\xa3"+struct.pack("<I",rec+16)+
            DIRECT_HEAD_STORE+struct.pack("<I",rec)+b"\xc3")
    need(len(inline)==61 and decode_one(inline)==
         ("inline",rec,0x240C43A0,0,0x242890A4,0x24337974),
         "synthetic 61B source family descriptor rejected")
    bad=bytearray(inline);bad[7]^=0x08
    try:decode_one(bytes(bad))
    except ValueError:pass
    else:raise ValueError("synthetic corrupted inline descriptor accepted")
    bad=bytearray(inline);bad[-1]=0xC2
    need(decode_one(bytes(bad)) is None,
         "synthetic non-RET inline accepted")
    print("PASS Phase1772 original-free 21B and 61B registrar "
          "positive/negative controls")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--show-class-manifest",action="store_true")
    a=p.parse_args()
    need(a.client is not None or a.self_test,
         "use --self-test or --client /private/owner-original/client.dll")
    if a.self_test:self_test()
    if a.client is not None:
        verify_original(a.client.read_bytes(),a.show_class_manifest)
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeDecodeError,struct.error) as error:
        print("FAIL Phase1772: "+str(error),file=sys.stderr)
        sys.exit(1)