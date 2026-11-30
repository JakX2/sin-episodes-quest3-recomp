#!/usr/bin/env python3
"""Phase1794: authenticate 14 original generic RecvTable +0x0C names.

Private optional --client checks the complete unchanged 351B generic
builder and 14 original caller sites without publishing original bytes.
Public --self-test checks 14 source property names and original total
generic generated allocation request geometry against Phase1704 CSV.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_shared_allocator_phase1789 import (
    CLIENT_SHA, PE32, need,
)

ROOT=Path(__file__).resolve().parents[2]
# Phase1705 corrected only DT_OverlayVars.m_AnimOverlay +44; names unchanged.
MANIFEST_SHA="ee990e1ee8a57ffc095ac2fbd49b29619ac28259df4b683a275215446d34f045"
GENERIC_VA=0x24126E90
GENERIC_BYTES=351
GENERIC_SHA="c6c8d8af7d77994a6ff4292d9a432172bad6e9a3d72d29b6ec8284c3a3eac0db"
FORMAT_VA=0x24127060
FORMAT_BYTES=19
FORMAT_SHA="43aaa1ea916d4e4e165ffb64a1e2117338caffa88e4ddbfad9cec5bd3b14acad"
CALL_SITES=(
    0x240B2369,0x240B23D4,0x240C37EA,0x240CE434,
    0x240D334D,0x240D39BD,0x240DD5F9,0x240EB873,
    0x240EB8BB,0x240EB903,0x240EB94B,0x240EB993,
    0x240EB9DB,0x240EBA23,
)
# Original Phase1697+1699 source array shapes, source class/aux order.
PARENT_ROUTES=(
    (93,0,"m_iPing",33),
    (93,1,"m_iScore",33),
    (93,2,"m_iDeaths",33),
    (93,3,"m_bConnected",33),
    (93,4,"m_iTeam",33),
    (93,5,"m_bAlive",33),
    (93,6,"m_iHealth",33),
    (108,9,"m_RawPanelBitVec",256),
    (119,1,"m_flexWeight",64),
    (125,8,"m_flPoseParameter",24),
    (125,10,"m_flEncodedController",4),
    (198,1,"m_hMyWeapons",48),
    (202,0,"m_chAreaBits",32),
    (203,5,"m_iAmmo",32),
)
# Original byte-accurate source instruction witnesses. The child
# RecvTable name uses the original caller-provided +8 argument, while
# the formatted "%s" heap copy is attached to the OUTER RecvProp.
WITNESSES=(
    (0x24126F4C,"55"), # push original outer name (EBP)
    (0x24126F4D,"68883f2824"), # push original %s format
    (0x24126F52,"e809010000"), # call formatter + heap string copy
    (0x24126F57,"898424a8000000"), # copy result into outer descriptor
    (0x24126FA3,"8b6c2454"), # reload ORIGINAL name argument
    (0x24126FAB,"6a14"), # allocate 20B generic child RecvTable
    (0x24126FBD,"8910"), # child RecvTable +0 = generated properties
    (0x24126FBF,"897004"), # child +4 = source element count
    (0x24126FC2,"895808"), # child +8 = zero
    (0x24126FC5,"89680c"), # child +12 = caller's ORIGINAL name
    (0x24126FC8,"885810"), # child +16 flag = zero
    (0x24126FCB,"885811"), # child +17 flag = zero
)
SOURCE_FORMAT_VA=0x24283F88
SOURCE_1ST_NAME_VA=0x24291668
SOURCE_1ST_CALLER_PUSH=0x240EB862
EXPECTED_MIN_ALLOCATIONS=42
EXPECTED_MIN_REQUESTED_BYTES=41911

def verify_names(raw:bytes)->dict:
    need(hashlib.sha256(raw).hexdigest()==MANIFEST_SHA,
         "exact Phase1705-corrected original 1110 RecvProp source CSV")
    rows=list(csv.DictReader(io.StringIO(raw.decode("utf-8"))))
    need(len(rows)==1110,"original 1110 RecvProp names")
    matches={}
    for row in rows:
        key=(int(row["table_ordinal"]),int(row["property_slot"]))
        matches[key]=(row["name"],int(row["native_type"]))
    need(len(matches)==1110,"all original static property slots unique")
    names=[]
    for parent,slot,name,count in PARENT_ROUTES:
        need(matches.get((parent,slot))==(name,5),
             "original generic builder parent name/type "+str((parent,slot)))
        need(0<count<=256,"original generic array count")
        names.append(name)
    need(len(set(names))==14 and len(PARENT_ROUTES)==14,
         "14 distinct original source generic table names")
    copied_bytes=sum(len(name.encode("ascii"))+1 for name in names)
    generated=sum(item[3] for item in PARENT_ROUTES)
    need(generated==691 and copied_bytes==171,
         "14 source generic array counts and formatted name bytes")
    direct=generated*60 + 14*20
    need(direct==41740 and
         direct+copied_bytes==EXPECTED_MIN_REQUESTED_BYTES and
         EXPECTED_MIN_ALLOCATIONS==14*3,
         "original generic builder minimum direct+indirect allocations")
    return {
        "generic_dynamic_recvtable_names":names,
        "distinct_names":14,
        "original_dynamic_generated_recvprops":691,
        "original_direct_allocations":28,
        "original_formatted_outer_name_allocations":14,
        "minimum_original_allocations":42,
        "minimum_requested_bytes":41911,
        "original_generic_table_name_is_caller_name":True,
        "original_formatted_outer_name_is_separate_allocation":True,
        "real_original_callbacks_executed":False,
        "retail_vclient011_slot5_enabled":False,
    }

def verify_original(raw:bytes)->dict:
    need(hashlib.sha256(raw).hexdigest()==CLIENT_SHA,
         "whole original private client.dll identity")
    pe=PE32(raw)
    need(hashlib.sha256(pe.at(GENERIC_VA,GENERIC_BYTES)).hexdigest()==GENERIC_SHA,
         "complete 351B original generic array RecvTable builder")
    need(pe.at(GENERIC_VA+GENERIC_BYTES,1)==b"\xcc",
         "original builder executable method boundary")
    need(hashlib.sha256(pe.at(FORMAT_VA,FORMAT_BYTES)).hexdigest()==FORMAT_SHA,
         "source original %s name formatter wrapper")
    for address,hx in WITNESSES:
        need(pe.at(address,len(bytes.fromhex(hx)))==bytes.fromhex(hx),
             "original source generic builder field/call "+hex(address))
    need(pe.at(SOURCE_FORMAT_VA,3,".rdata")==b"%s\0",
         "original builder name cloning format")
    need(pe.at(SOURCE_1ST_NAME_VA,8,".rdata")==b"m_iPing\0",
         "first original generic caller property name")
    need(pe.at(SOURCE_1ST_CALLER_PUSH,5)==
         bytes.fromhex("6868162924"),
         "first original generic array caller literal VA")
    source=pe.at(GENERIC_VA,GENERIC_BYTES)
    calls=[]
    for i in range(len(source)-4):
        if source[i]!=0xE8:continue
        rel=struct.unpack_from("<i",source,i+1)[0]
        if GENERIC_VA+i+5+rel==FORMAT_VA:calls.append(GENERIC_VA+i)
    need(calls==[0x24126F52],
         "generic builder exactly one %s formatter helper call")
    # Full original client text range, with all fourteen exact CALL
    # targets. We require precise positions but do not publish bytes.
    code_start,code_end=0x24001000,0x24264000
    code=pe.at(code_start,code_end-code_start)
    found=[]
    for i in range(len(code)-4):
        if code[i]!=0xE8:continue
        rel=struct.unpack_from("<i",code,i+1)[0]
        if code_start+i+5+rel==GENERIC_VA:
            found.append(code_start+i)
    need(tuple(found)==CALL_SITES,
         "exact 14 original generic array builder CALL sites")
    return {
        "status":"ORIGINAL_FOURTEEN_GENERIC_RECVTABLE_NAMES_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "generic_builder_va":hex(GENERIC_VA),
        "generic_builder_bytes":GENERIC_BYTES,
        "source_builder_call_sites":[hex(va) for va in found],
        "source_table_name_offset":12,
        "source_table_name_uses_original_caller_argument":True,
        "source_outer_property_name_uses_separately_formatted_string":True,
        "original_generic_table_heap_lifetime_proven":False,
        "retail_vclient011_slot5_enabled":False,
    }

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--names",type=Path,
        default=ROOT/"research/manifests/original_client_static_recvprops_phase1704.csv")
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--client",type=Path)
    args=parser.parse_args()
    need(args.self_test or args.client is not None,
         "select --self-test or read-only --client")
    report=verify_names(args.names.read_bytes())
    if args.self_test:
        try:verify_names(args.names.read_bytes().replace(b"m_iPing",b"m_iPong",1))
        except ValueError:pass
        else:raise AssertionError("altered original source name accepted")
        try:verify_original(b"forged original client")
        except ValueError:pass
        else:raise AssertionError("forged original client accepted")
        print("PASS Phase1794 original 14 generic child table names, source parent name/type/count, 691 properties, 42 allocation requests and counterfeit refusal")
    if args.client is not None:
        report.update(verify_original(args.client.read_bytes()))
        print(json.dumps(report,indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1794:",str(error),file=sys.stderr)
        sys.exit(1)
