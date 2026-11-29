#!/usr/bin/env python3
"""Phase1782: full read-only original SiN 2006 PE32 server network class IDs.

Source inputs: unchanged server.dll, engine.dll, optional client.dll.
The server class constructor sorts 164 static registrations by a
case-insensitive name comparator; the engine's AssignClassIds enumerates
that list and writes sequential IDs at native ServerClass+0x0C.
Never writes or embeds commercial original executable bytes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
from audit_sin_original_engine_recvtable_growth_phase1776 import (
    PE32,ENGINE_SHA,need,exact,exact_call,
)

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
CLASS_CTOR=0x22001290
CLASS_CTOR_BYTES=149
CLASS_CTOR_SHA="d4aa45a01871ebd99105e2cd9570d37d81198ee6a9faa31d1ad78f040ac192da"
CLASS_COMPARE=0x223A5574
CLASS_COMPARE_BYTES=67
CLASS_COMPARE_SHA="d108c0f0291d63e422757a9255fa568f383a772601ba2a66a6f2b79ca9fe7f29"
ENGINE_ASSIGN=0x201534E0
ENGINE_ASSIGN_BYTES=111
ENGINE_ASSIGN_SHA="51c6e11312b74b03284d87adda44f564aa4ef7c48171147ed29a5ae432b9466b"
SERVER_CRT_BEGIN=0x224D6004
SERVER_CRT_POINTERS=2516
SERVER_CRT_SHA="044ad6363b5485bfaf54fa98b541cc815df697d673f5f30ddfcd79f3242af314"
SOURCE_CLASS_COUNT=164
SOURCE_INVENTORY_SHA="5f23f4f707c8c024fb2cc489b92b97d217e3227d793d192f2f1e407d3d9e6d5e"
PUBLIC_ID_CSV_SHA="c8157a64bbf613d7b150ab5398f6585a9d6ef18db0d082e0a6032e4b14343503"
REG_PATTERN=re.compile(rb"\x68(.{4})\x68(.{4})\xb9(.{4})\xe8(.{4})",re.S)

def pin(pe:PE32,va:int,length:int,sha:str)->None:
    need(hashlib.sha256(pe.at(va,length)).hexdigest()==sha,
         "whole source function changed at "+hex(va))

def source_registration_records(server:bytes,pe:PE32)->list[dict]:
    need(pe.base==0x22000000,"incorrect source PE32 server base")
    crt=pe.at(SERVER_CRT_BEGIN,SERVER_CRT_POINTERS*4)
    need(hashlib.sha256(crt).hexdigest()==SERVER_CRT_SHA,
         "2516 entry original MSVC CRT initializer sequence changed")
    pointers=struct.unpack("<"+"I"*SERVER_CRT_POINTERS,crt)
    need(len(set(pointers))==SERVER_CRT_POINTERS and
         pe.at(SERVER_CRT_BEGIN+SERVER_CRT_POINTERS*4,4)==b"\x00"*4,
         "original CRT initializer duplicate/missing terminator")
    index={p:i for i,p in enumerate(pointers)}
    need(all(pe.at(p,1) and p>=0x22001000 and p<0x223D1000
             for p in pointers),
         "original CRT function pointer out of source executable interval")
    textsec=next(x for x in pe.sections if x[0]==".text")
    _,rva,size,offset=textsec
    code=server[offset:offset+size]
    codeva=pe.base+rva
    rows=[]
    for match in REG_PATTERN.finditer(code):
        va=codeva+match.start()
        if va+20+struct.unpack("<i",match[4])[0]!=CLASS_CTOR:
            continue
        need(va in index,"original server registrar missing CRT pointer")
        need(pe.at(va+20,5)==b"\xC3"+b"\xCC"*4,
             "complete 21-byte original static class registration changed")
        table,name_va,node=[struct.unpack("<I",match[i])[0]
                            for i in (1,2,3)]
        need(0x22500000<=table<0x225B0000 and
             0x22500000<=node<0x225B0000,
             "original server class/SendTable storage outside .data")
        raw=pe.at(name_va,96)
        name=raw.split(b"\x00",1)[0].decode("ascii")
        need(bool(re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*",name)),
             "original network class name invalid")
        rows.append(dict(name=name,table=table-0x22000000,
                         obj=node-0x22000000,
                         reg=va-0x22000000,crt=index[va]))
    need(len(rows)==SOURCE_CLASS_COUNT and
         len({r["name"].lower() for r in rows})==SOURCE_CLASS_COUNT and
         len({r["obj"] for r in rows})==SOURCE_CLASS_COUNT,
         "164 static server class registrar inventory changed")
    # Independent byte scan verifies that all direct CALLs targeting the
    # native ServerClass constructor are the exact 164 verified registrars.
    callsites=[]
    for i,opcode in enumerate(code[:-4]):
        if opcode!=0xE8:continue
        rel=struct.unpack_from("<i",code,i+1)[0]
        if codeva+i+5+rel==CLASS_CTOR:
            callsites.append(codeva+i)
    need(len(callsites)==SOURCE_CLASS_COUNT and
         {site+0x0f for site in []}==set() and
         set(callsites)=={0x22000000+r["reg"]+15 for r in rows},
         "unrecognized original direct ServerClass constructor caller")
    rows.sort(key=lambda r:r["name"].lower())
    canonical="".join(
        f'{r["name"]}\t{r["table"]:08x}\t{r["obj"]:08x}\t{r["reg"]:08x}\n'
        for r in rows).encode("ascii")
    need(hashlib.sha256(canonical).hexdigest()==SOURCE_INVENTORY_SHA,
         "existing independently source-pinned 164-class inventory drift")
    return rows

def public_manifest(rows:list[dict])->bytes:
    encoded=("source_server_id,network_class\n"+
             "".join(f'{i},{r["name"]}\n' for i,r in enumerate(rows))).encode("ascii")
    need(hashlib.sha256(encoded).hexdigest()==PUBLIC_ID_CSV_SHA,
         "source server ordered ID manifest SHA drift")
    return encoded

def verify(server:bytes,engine:bytes,client:bytes|None=None,
           public_csv:bytes|None=None)->dict:
    need(hashlib.sha256(server).hexdigest()==SERVER_SHA,
         "whole original server.dll SHA mismatch")
    need(hashlib.sha256(engine).hexdigest()==ENGINE_SHA,
         "whole original engine.dll SHA mismatch")
    s=PE32(server);e=PE32(engine)
    pin(s,CLASS_CTOR,CLASS_CTOR_BYTES,CLASS_CTOR_SHA)
    pin(s,CLASS_COMPARE,CLASS_COMPARE_BYTES,CLASS_COMPARE_SHA)
    pin(e,ENGINE_ASSIGN,ENGINE_ASSIGN_BYTES,ENGINE_ASSIGN_SHA)
    exact(s,CLASS_CTOR+CLASS_CTOR_BYTES,b"\xCC"*5)
    exact(e,ENGINE_ASSIGN+ENGINE_ASSIGN_BYTES,b"\xCC")
    exact(s,0x221E7C30,bytes.fromhex("a150905822c3"))
    exact_call(s,0x220012CC,CLASS_COMPARE)
    exact_call(s,0x220012F8,CLASS_COMPARE)
    for va,raw in (
        (0x2200129D,bytes.fromhex("892b")),
        (0x2200129F,bytes.fromhex("894304")),
        (0x220012A2,bytes.fromhex("c74310ffff0000")),
        (0x220012A9,bytes.fromhex("8b3d50905822")),
        (0x220012B3,bytes.fromhex("891d50905822")),
        (0x220012B9,bytes.fromhex("897b08")),
        (0x220012D6,bytes.fromhex("7e18")),
        (0x220012E0,bytes.fromhex("894b08")),
        (0x220012E4,bytes.fromhex("891d50905822")),
        (0x22001316,bytes.fromhex("897308")),
        (0x2200131A,bytes.fromhex("895f08")),
        (0x223A5574,bytes.fromhex("833d00f5592200")),
        (0x201534EA,bytes.fromhex("ff5028")),
        (0x201534F5,bytes.fromhex("8b4008")),
        (0x201534FF,bytes.fromhex("81fe00020000")),
        (0x2015351B,bytes.fromhex("89b3fcee0200")),
        (0x20153531,bytes.fromhex("898300ef0200")),
        (0x20153541,bytes.fromhex("89480c")),
        (0x20153544,bytes.fromhex("8b4008")),
    ):exact(s if va>=0x22000000 else e,va,raw)
    # Verify original string comparison is case-insensitive by pinning
    # the complete comparator with a UTF/locale-independent ASCII path.
    exact(s,0x223A557D,bytes.fromhex("e98e2e0000"))
    rows=source_registration_records(server,s)
    manifest=public_manifest(rows)
    if public_csv is not None:
        need(public_csv.replace(b"\r\n",b"\n")==manifest,
             "repo server class-ID CSV disagrees with original static order")
    report={
        "status":"ORIGINAL_SERVER_164_STATIC_CLASS_IDS_ORDER_AUTHENTICATED",
        "original_server_sha256":SERVER_SHA,
        "original_engine_sha256":ENGINE_SHA,
        "source_registered_classes":SOURCE_CLASS_COUNT,
        "source_crt_initializer_pointer_count":SERVER_CRT_POINTERS,
        "source_ctor_bytes":CLASS_CTOR_BYTES,
        "source_ctor_sha256":CLASS_CTOR_SHA,
        "source_name_sort_comparator_sha256":CLASS_COMPARE_SHA,
        "engine_assign_class_ids_va":hex(ENGINE_ASSIGN),
        "engine_assign_class_ids_bytes":ENGINE_ASSIGN_BYTES,
        "engine_assign_class_ids_sha256":ENGINE_ASSIGN_SHA,
        "source_server_class_id_word_offset":"+0x0c",
        "source_server_class_next_offset":"+0x08",
        "source_sort_order":"ASCII case-insensitive ascending network class names",
        "source_world_server_id":156,
        "source_elite_grunt_server_id":59,
        "source_player_server_id":49,
        "public_csv_sha256":PUBLIC_ID_CSV_SHA,
        "whole_original_engine_server_class_count":"Not proven against dynamic registrations",
        "retail_networking_enabled":False,
    }
    need(rows[156]["name"]=="CWorld" and rows[59]["name"]=="CNPC_EliteGrunt" and
         rows[49]["name"]=="CHL2_Player" and
         rows[16]["name"]=="CBaseTempEntity",
         "original class ID selected representative names changed")
    if client is not None:
        need(hashlib.sha256(client).hexdigest()==CLIENT_SHA,
             "whole original client.dll SHA mismatch")
        from audit_sin_original_dll_interface_abi import PEImage
        from audit_sin_original_client_class_registry import registration_records
        source_client=registration_records(PEImage(client))
        client_names={r["name"].lower() for r in source_client}
        server_names={r["name"].lower() for r in rows}
        need(len(client_names)==191 and server_names<=client_names and
             len(client_names-server_names)==27,
             "original server/client class-name inventory mismatch")
        report["original_client_classes"]=191
        report["server_classes_matching_original_client"]=164
        report["client_only_extra_classes"]=27
    return report

def self_test()->None:
    need(SOURCE_CLASS_COUNT==164 and SERVER_CRT_POINTERS==2516,
         "source registry count invariant changed")
    fake=[dict(name="CWorld"),dict(name="CBaseEntity")]
    normalized=sorted(fake,key=lambda r:r["name"].lower())
    need([r["name"] for r in normalized]==["CBaseEntity","CWorld"],
         "source casefolded server ordering changed")
    try:verify(b"fake server.dll",b"fake engine.dll")
    except ValueError:pass
    else:raise AssertionError("untrusted original accepted")
    print("PASS Phase1782 original-free sorted server class-ID source identity gates")

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server",type=Path)
    parser.add_argument("--engine",type=Path)
    parser.add_argument("--client",type=Path)
    parser.add_argument("--catalog",type=Path)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    need(args.self_test or (args.server is not None and args.engine is not None),
         "pass --self-test or unchanged private --server + --engine")
    if args.self_test:self_test()
    if args.server is not None and args.engine is not None:
        print(json.dumps(verify(
            args.server.read_bytes(),args.engine.read_bytes(),
            args.client.read_bytes() if args.client else None,
            args.catalog.read_bytes() if args.catalog else None),
            indent=2,sort_keys=True))
    else:
        need(args.server is None and args.engine is None and
             args.client is None and args.catalog is None,
             "source originals require both --server and --engine")
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1782 original server class IDs: "+str(error),file=sys.stderr)
        sys.exit(1)
