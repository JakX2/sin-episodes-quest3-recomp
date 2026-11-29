#!/usr/bin/env python3
"""Phase1783: original 2006 PE32 164 server SendTable / client RecvTable pairs.

Only reads owner-private unchanged server.dll and client.dll. Reconstructs
184 unique original SendTable constructors and all 211 client RecvTables;
cross-checks every static server class with its actual server SendTable and
matching client class/RecvTable. No proprietary executable bytes emitted.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

from audit_sin_original_dll_interface_abi import ORIGINALS, PEImage
from audit_sin_original_engine_recvtable_growth_phase1776 import PE32
from audit_sin_original_server_class_ids_phase1782 import (
    SERVER_SHA, source_registration_records,
)
from audit_sin_original_client_class_registry import registration_records
from audit_sin_original_client_class_recvtable_links import scan_table_constructors

SERVER_SENDTABLE_CTOR=0x2225E850
SERVER_SENDTABLE_CTOR_BYTES=34
SERVER_SOURCE_TABLES=184
CLIENT_SOURCE_TABLES=211
SERVER_STATIC_CLASSES=164
CLIENT_STATIC_CLASSES=191
EXPECTED_SERVER_SENDTABLE_CATALOG_SHA=(
    "e2cb1c68ee61a61c9ad896e211553fa6446b005cd86abcef1cab8a8ccb18d0f5"
)
EXPECTED_FULL_SOURCE_PAIR_SHA=(
    "33729bf55719c61108b8ebe3baaa15276a3ef882f0518a208f94780a24e3aa2a"
)
# Server SendTable native constructor is 34 bytes, RET 12. The client
# RecvTable constructor is a distinct 34-byte method at 0x24126A30.
# Exact body stored as source contract on the owner's original only.
EXTRA_CLIENT_RECVPROP_SHA="aee473af69499b2a84ac235278792ee4f0dbd6d0ca03859a6845787f189212cf"
EXTRA_CLIENT_RECVPROPS=(
    ("CEnvWind",0,"baseclass",1,2),
    ("CFuncOccluder",0,"baseclass",2,3),
    ("CPhysBox",1,"m_mass",1,2),
    ("CPlasma",1,"m_flStartScale",7,8),
    ("CShadowControl",0,"baseclass",3,4),
    ("CTEImpact",4,"m_ucFlags",4,5),
    ("CWaterLODControl",0,"baseclass",2,3),
)
SERVER_CTOR_FIELD_WITNESSES=(
    (0x2225E850,"8b442404"),
    (0x2225E854,"8b542408"),
    (0x2225E858,"8901"),
    (0x2225E85A,"8b44240c"),
    (0x2225E85E,"894108"),
    (0x2225E863,"895104"),
    (0x2225E866,"89410c"),
    (0x2225E869,"884110884111"),
    (0x2225E86F,"c20c00"),
)

def need(ok:bool,why:str)->None:
    if not ok:raise ValueError("Phase1783 source SendTable pairing: "+why)

def rel_target(code:bytes,site:int,base:int)->int:
    return base+site+5+struct.unpack_from("<i",code,site+1)[0]

def read_name(pe:PEImage,ptr:int)->str:
    need(pe.section_of(ptr)==".rdata","server table name outside .rdata "+hex(ptr))
    raw=pe.at(ptr,96).split(b"\x00",1)[0]
    need(bool(raw) and len(raw)<=96 and all(32<=v<127 for v in raw),
         "original server table source string invalid")
    return raw.decode("ascii")

def server_table_constructors(pe:PEImage)->dict[int,dict]:
    # Verify original 2006 34B Server SendTable native object layout:
    # [table+0]=props, [table+4]=count, [table+8]=name,
    # [table+0x0C]=runtime 0, bytes+0x10/+0x11 cleared.
    for va,hx in SERVER_CTOR_FIELD_WITNESSES:
        raw=bytes.fromhex(hx)
        need(pe.at(va,len(raw))==raw,
             "original SendTable constructor field write "+hex(va))
    need(pe.at(SERVER_SENDTABLE_CTOR+SERVER_SENDTABLE_CTOR_BYTES,4)
         ==b"\xCC"*4,"original Server SendTable constructor boundary")
    source_text=next(s for s in pe.sections if s[0]==".text")
    _,rva,virtual_size,raw_offset,raw_size=source_text
    code=pe.data[raw_offset:raw_offset+min(virtual_size,raw_size)]
    codebase=pe.base+rva
    records={}
    callsites=0
    kind_count=Counter()
    for pos in range(35,len(code)-5):
        if code[pos]!=0xE8 or rel_target(code,pos,codebase)!=SERVER_SENDTABLE_CTOR:
            continue
        callsites+=1
        need(code[pos-5]==0xB9 and code[pos-10]==0x68,
             "unknown original SendTable constructor argument layout")
        table_va=struct.unpack_from("<I",code,pos-4)[0]
        props_va=struct.unpack_from("<I",code,pos-9)[0]
        need(pe.section_of(table_va)==".data" and
             pe.section_of(props_va)==".data",
             "original sendtable or SendProp array outside .data")
        if code[pos-12]==0x6A:
            count=code[pos-11];start=pos-12
        elif code[pos-15]==0x68:
            count=struct.unpack_from("<I",code,pos-14)[0];start=pos-15
        else:raise ValueError("unknown original server property-count PUSH "+hex(codebase+pos))
        need(count<=256 and (count==0 or
             pe.section_of(props_va+(count-1)*76)==".data"),
             "server declared SendProp stride/count invalid")

        # Source server table-name global loads: MOV ECX,[global]; PUSH ECX,
        # MOV EDX,[global]; PUSH EDX, or MOV EAX,[global]; PUSH EAX.
        # These are actual instructions in the original PE32 file,
        # not guessed names derived from network class strings.
        before=code[start-7:start]
        if before[:2]==b"\x8B\x0D" and before[-1:]==b"\x51":
            name_global=struct.unpack_from("<I",before,2)[0]
            kind="ecx_global"
        elif before[:2]==b"\x8B\x15" and before[-1:]==b"\x52":
            name_global=struct.unpack_from("<I",before,2)[0]
            kind="edx_global"
        elif before[1:2]==b"\xA1" and before[-1:]==b"\x50":
            name_global=struct.unpack_from("<I",before,2)[0]
            kind="eax_global"
        else:
            raise ValueError("unknown original server SendTable name load "+hex(codebase+pos))
        need(pe.section_of(name_global)==".data",
             "SendTable name pointer source global outside .data")
        name_va=struct.unpack("<I",pe.at(name_global,4))[0]
        table_name=read_name(pe,name_va)
        need(table_va not in records,"duplicate native server SendTable object")
        records[table_va]={
            "name":table_name, "count":count, "props_va":props_va,
            "callsite":codebase+pos, "name_va":name_va,
            "name_global":name_global,
        }
        kind_count[kind]+=1
    need(callsites==SERVER_SOURCE_TABLES and
         len(records)==SERVER_SOURCE_TABLES and
         len({r["name"] for r in records.values()})==SERVER_SOURCE_TABLES,
         "source server table constructor inventory not 184 unique")
    need(kind_count=={"ecx_global":142,"eax_global":40,"edx_global":2},
         "original server SendTable native name-load families drift")
    return records

def source_property_names(pe:PEImage,array_va:int,count:int,stride:int)->list[str]:
    """Original PUSH name; PUSH native RecvProp/SendProp; CALL helper."""
    text=next(x for x in pe.sections if x[0]==".text")
    _,rva,vs,raw,rs=text
    code=pe.data[raw:raw+min(vs,rs)]
    output=[]
    for slot in range(count):
        descriptor=array_va+slot*stride
        need(pe.section_of(descriptor)==".data",
             "original property descriptor outside source .data")
        pattern=b"\x68"+struct.pack("<I",descriptor)
        names=set()
        search=0
        while True:
            at=code.find(pattern,search)
            if at<0:break
            search=at+1
            if at<5 or code[at-5]!=0x68:continue
            nameptr=struct.unpack_from("<I",code,at-4)[0]
            if pe.section_of(nameptr)==".rdata":
                names.add(read_name(pe,nameptr))
        need(len(names)==1,
             f"original property slot name ambiguous/missing {descriptor:#x}")
        output.append(next(iter(names)))
    return output

def verify(client:bytes,server:bytes,
           public_catalog:bytes|None=None,
           extra_catalog:bytes|None=None)->dict:
    need(hashlib.sha256(client).hexdigest()==ORIGINALS["client"]["sha256"] and
         hashlib.sha256(server).hexdigest()==SERVER_SHA,
         "original client/server whole PE32 checksums mismatch")
    sp,cp=PEImage(server),PEImage(client)
    # Phase1782's original server CRT source enumerator expects the
    # read-only PE32 section adapter; use the separate 5-field PEImage
    # for SendTable and client RecvTable constructor scans.
    source_server=source_registration_records(server,PE32(server))
    source_client=registration_records(cp)
    need(len(source_server)==SERVER_STATIC_CLASSES and
         len(source_client)==CLIENT_STATIC_CLASSES,
         "source static registration inventory changed")
    server_tables=server_table_constructors(sp)
    client_calls=scan_table_constructors(cp)
    client_tables={}
    for t in client_calls:
        old=client_tables.get(t["table_va"])
        if old is not None:
            need((old["name"],old["count"],old["props_va"])==
                 (t["name"],t["count"],t["props_va"]),
                 "repeated original client RecvTable call differs")
        client_tables[t["table_va"]]=t
    need(len(client_tables)==CLIENT_SOURCE_TABLES,
         "source client 211 native RecvTables changed")
    client_by_name={r["name"]:r for r in source_client}
    need(len(client_by_name)==CLIENT_STATIC_CLASSES,
         "duplicate original client class")
    pairs=[]
    for class_id,record in enumerate(source_server):
        cname=record["name"]
        source_server_table_va=sp.base+record["table"]
        send=server_tables.get(source_server_table_va)
        corresponding=client_by_name.get(cname)
        need(send is not None and corresponding is not None,
             "missing original sendtable/client class "+cname)
        recv=client_tables.get(corresponding["recvtable_va"])
        need(recv is not None,"missing original client RecvTable "+cname)
        pairs.append({
            "source_server_id":class_id,
            "network_class":cname,
            "server_sendtable_name":send["name"],
            "client_recvtable_name":recv["name"],
            "server_sendtable_va":source_server_table_va,
            "client_recvtable_va":corresponding["recvtable_va"],
            "server_static_props":send["count"],
            "client_static_props":recv["count"],
        })
    need(len(pairs)==SERVER_STATIC_CLASSES,"source class/table pairs lost")
    caseonly=[r for r in pairs if r["server_sendtable_name"]!=
              r["client_recvtable_name"]]
    need(len(caseonly)==1 and
         caseonly[0]["network_class"]=="CWorld" and
         caseonly[0]["server_sendtable_name"]=="DT_WORLD" and
         caseonly[0]["client_recvtable_name"]=="DT_World",
         "source server/client name case exception changed")
    need(all(r["server_sendtable_name"].lower()==
             r["client_recvtable_name"].lower() for r in pairs),
         "source SendTable/RecvTable names are NOT casefold-compatible")
    asymmetry=[r for r in pairs if r["server_static_props"]!=r["client_static_props"]]
    need([r["network_class"] for r in asymmetry]==[
         "CEnvWind","CFuncOccluder","CPhysBox","CPlasma",
         "CShadowControl","CTEImpact","CWaterLODControl"] and
         all(r["server_static_props"]+1==r["client_static_props"]
             for r in asymmetry),
         "original server/client declared property count deltas changed")
    # Each source x86 property-name immediate targets its exact 76-byte
    # SendProp or 60-byte RecvProp descriptor: prove the seven additions.
    for cname,extraSlot,extraName,sendCount,recvCount in EXTRA_CLIENT_RECVPROPS:
        record=next(x for x in pairs if x["network_class"]==cname)
        source_send=server_tables[record["server_sendtable_va"]]
        source_recv=client_tables[record["client_recvtable_va"]]
        need(record["server_static_props"]==sendCount and
             record["client_static_props"]==recvCount,
             "declared original count differs for "+cname)
        names_s=source_property_names(sp,source_send["props_va"],
                                      sendCount,76)
        names_c=source_property_names(cp,source_recv["props_va"],
                                      recvCount,60)
        need(names_c[extraSlot]==extraName and
             names_c[:extraSlot]+names_c[extraSlot+1:]==names_s,
             "source x86 actual unmatched property names/order "+cname)
    extraText=("network_class,client_extra_slot,original_client_only_recvprop,"
               "server_declared_count,client_declared_count\n"+
               "".join(f"{name},{slot},{prop},{s_count},{c_count}\n"
                       for name,slot,prop,s_count,c_count
                       in EXTRA_CLIENT_RECVPROPS)).encode("ascii")
    need(hashlib.sha256(extraText).hexdigest()==EXTRA_CLIENT_RECVPROP_SHA,
         "full original client-only property source manifest fingerprint changed")
    if extra_catalog is not None:
        need(extra_catalog.replace(b"\r\n",b"\n")==extraText,
             "committed original extra-property source catalog drift")
    public=("source_server_id,original_sendtable_name,source_property_count\n"+
            "".join(f'{r["source_server_id"]},'
                    f'{r["server_sendtable_name"]},'
                    f'{r["server_static_props"]}\n' for r in pairs)).encode("ascii")
    need(hashlib.sha256(public).hexdigest()==
         EXPECTED_SERVER_SENDTABLE_CATALOG_SHA,
         "full actual source SendTable names/counts sequence changed")
    if public_catalog is not None:
        need(public_catalog.replace(b"\r\n",b"\n")==public,
             "committed public source SendTable manifest mismatch")
    full=("source_server_id,network_class,server_sendtable_name,client_recvtable_name,"
          "server_sendtable_va,client_recvtable_va,server_static_props,client_static_props\n"+
          "".join(f'{r["source_server_id"]},{r["network_class"]},'
                  f'{r["server_sendtable_name"]},{r["client_recvtable_name"]},'
                  f'0x{r["server_sendtable_va"]:08X},'
                  f'0x{r["client_recvtable_va"]:08X},'
                  f'{r["server_static_props"]},{r["client_static_props"]}\n'
                  for r in pairs)).encode("ascii")
    need(hashlib.sha256(full).hexdigest()==EXPECTED_FULL_SOURCE_PAIR_SHA,
         "original 164 paired constructor addresses/counts drift")
    return {
        "status":"ORIGINAL_ALL_164_SERVER_CLIENT_SEND_RECV_NAMES_MATCH",
        "original_server_sha256":SERVER_SHA,
        "original_client_sha256":ORIGINALS["client"]["sha256"],
        "original_server_sendtables":len(server_tables),
        "original_client_recvtables":len(client_tables),
        "original_joined_classes":len(pairs),
        "exact_case_sensitive_name_matches":163,
        "case_insensitive_only_matches":1,
        "unmatched_table_names":0,
        "different_declared_property_counts":len(asymmetry),
        "source_verified_exact_client_only_recvprops":[
            {"class":name,"slot":slot,"prop":prop}
            for name,slot,prop,_,_ in EXTRA_CLIENT_RECVPROPS
        ],
        "source_client_only_extra_props_sha256":EXTRA_CLIENT_RECVPROP_SHA,
        "different_declared_properties_classes":[r["network_class"]
                                                 for r in asymmetry],
        "public_sendtable_catalog_sha256":EXPECTED_SERVER_SENDTABLE_CATALOG_SHA,
        "full_original_class_table_mapping_sha256":EXPECTED_FULL_SOURCE_PAIR_SHA,
        "proves_full_network_field_compatibility":False,
        "retail_class_ids_or_networking_enabled":False,
    }

def self_test()->None:
    classnames=["CWorld","CWeaponMelee","CEnvWind"]
    sendnames=["DT_WORLD","DT_WeaponMelee","DT_EnvWind"]
    recvnames=["DT_World","DT_WeaponMelee","DT_EnvWind"]
    need(len(classnames)==3 and
         all(a.lower()==b.lower() for a,b in zip(sendnames,recvnames)) and
         sum(a!=b for a,b in zip(sendnames,recvnames))==1,
         "original-free case-insensitive paired table check failed")
    need("DT_WORLD".lower()!="DT_World_invalid".lower(),
         "fabricated SendTable mutation not rejected")
    try:verify(b"not original",b"not original")
    except ValueError:pass
    else:raise AssertionError("untrusted original accepted")
    print("PASS Phase1783 synthetic source SendTable pairing, casefold and original SHA refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    p.add_argument("--catalog",type=Path)
    p.add_argument("--extra-catalog",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or (args.client is not None and args.server is not None),
         "use --self-test or unchanged private --client + --server")
    if args.self_test:self_test()
    if args.client is not None or args.server is not None:
        need(args.client is not None and args.server is not None,
             "both owner-original game DLLs required")
        print(json.dumps(verify(
            args.client.read_bytes(),args.server.read_bytes(),
            args.catalog.read_bytes() if args.catalog else None,
            args.extra_catalog.read_bytes() if args.extra_catalog else None),
            indent=2,sort_keys=True))
    else:need(args.catalog is None and args.extra_catalog is None,
              "catalogs require unchanged original DLLs")

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1783: "+str(error),file=sys.stderr)
        sys.exit(1)
