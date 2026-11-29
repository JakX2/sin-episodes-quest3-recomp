#!/usr/bin/env python3
"""Phase1791: authenticate 211 original client static RecvTable names.

Uses existing Phase1696 read-only PE32 parser, 214 constructor-call scanner,
and 191 class-to-RecvTable source auditor. The owner's original game DLL
never leaves its machine; public CI runs --self-test on pinned metadata.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import sys
import audit_sin_original_client_class_recvtable_links as source

CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
MANIFEST_SHA="1bb6abd724e80af96a5df03d537e018b75224974f9bf6357b80d609a54051512"
HEADER=("table_ordinal,original_recvtable_va,original_recvtable_name,"
        "source_property_count,original_props_va")

def need(condition:bool,what:str)->None:
    if not condition:raise ValueError("Phase1791: "+what)

def parse_manifest(raw:bytes)->list[tuple[int,int,str,int,int]]:
    need(hashlib.sha256(raw).hexdigest()==MANIFEST_SHA,
         "original 211-table canonical metadata SHA")
    text=raw.decode("ascii")
    need(text.endswith("\n") and text.splitlines()[0]==HEADER,
         "source manifest schema/terminal LF")
    rows=list(csv.reader(io.StringIO(text)))
    need(len(rows)==212,"211 original source table rows")
    result=[]
    names=set()
    table_vas=set()
    for i,parts in enumerate(rows[1:]):
        need(len(parts)==5 and parts[0]==str(i),"source original ordinal")
        _,va,name,count,props=parts
        need(name and len(name)<=127 and name.startswith("DT") and
             all(x.isascii() and (x.isalnum() or x=="_") for x in name),
             "original RecvTable name")
        need(name not in names and va not in table_vas,
             "duplicate original table or network table name")
        names.add(name);table_vas.add(va)
        result.append((i,int(va,16),name,int(count),int(props,16)))
    need(sum(row[3] for row in result)==1110,
         "original 1110 static RecvProps")
    need(result[0][2]=="DT_WeaponMelee" and
         result[190][2]=="DT_BaseTempEntity" and
         result[196][2]=="DT_Animationlayer" and
         result[197][2]=="DT_OverlayVars" and
         result[210][2]=="DT_HL2Local" and
         "DTKeypad" in names and "DT_World" in names,
         "known original source RecvTable identities")
    need(all(result[i-1][1]<result[i][1] for i in range(192,211)),
         "20 original auxiliary tables sorted by native VA")
    return result

def validate_catalog(raw:bytes,
                     rows:list[tuple[int,int,str,int,int]])->None:
    lines=[x for x in raw.decode("ascii").splitlines()
           if x and not x.startswith("#")]
    need(len(lines)==191,"source 191 class catalog")
    for i,line in enumerate(lines):
        parts=line.split("|")
        need(len(parts)==5 and int(parts[4],16)==rows[i][1],
             "ClientClass +12 original source RecvTable at ordinal "+str(i))
    need(lines[0].startswith("CWeaponMelee|") and
         lines[-1].startswith("CBaseTempEntity|"),
         "original class list head/tail")

def verify_original(client:bytes,
                    rows:list[tuple[int,int,str,int,int]])->dict:
    need(hashlib.sha256(client).hexdigest()==CLIENT_SHA,
         "whole original client.dll SHA")
    # Phase1696 verifies the unchanged original 34-byte RecvTable
    # constructor and original class list. Do not copy its PE parser.
    parent=source.verify(client)
    need(parent["distinct_source_recvtable_objects"]==211 and
         parent["total_source_recvtable_init_calls"]==214 and
         parent["class_recvtable_links"]==191,
         "inherited original class/source constructor audit")
    actual={}
    calls=source.scan_table_constructors(source.PEImage(client))
    need(len(calls)==214,"original constructor call count")
    for row in calls:
        t=row["table_va"]
        value=(row["name"],row["count"],row["props_va"])
        if t in actual:need(actual[t]==value,"duplicate source initializer drift")
        actual[t]=value
    need(len(actual)==211,"original distinct static table count")
    for ordinal,va,name,count,props in rows:
        need(actual.get(va)==(name,count,props),
             "original table identity/count/prop array mismatch "+str(ordinal))
    return {
        "status":"ORIGINAL_211_STATIC_RECVTABLE_NAMES_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "distinct_original_static_tables":211,
        "source_constructor_calls":214,
        "original_class_attached_tables":191,
        "original_auxiliary_tables":20,
        "source_static_recvprops":1110,
        "original_recvtable_name_pointer_offset":"0xc",
        "source_name_outlier":"DTKeypad",
        "native_2006_pe32_callbacks_executed":False,
        "retail_vclient011_slot5_enabled":False,
    }

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--manifest",type=Path,required=True)
    p.add_argument("--catalog",type=Path,required=True)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "specify --self-test or read-only --client")
    raw=args.manifest.read_bytes()
    rows=parse_manifest(raw)
    validate_catalog(args.catalog.read_bytes(),rows)
    if args.self_test:
        try:parse_manifest(raw.replace(b"DT_WeaponMelee",b"DT_WeaponMeleE"))
        except ValueError:pass
        else:raise AssertionError("altered original metadata accepted")
        need(hashlib.sha256(b"forged original client").hexdigest()!=CLIENT_SHA,
             "fabricated original SHA unexpectedly matches")
        print("PASS Phase1791 211 original names, 191 class links, 20 auxiliary, 1110 props, canonical SHA and mutation refusal")
    if args.client is not None:
        print(json.dumps(verify_original(args.client.read_bytes(),rows),
                         sort_keys=True,indent=2))

if __name__=="__main__":
    try:main()
    except (ValueError,OSError,UnicodeError,IndexError) as error:
        print("FAIL Phase1791:",str(error),file=sys.stderr)
        sys.exit(1)
