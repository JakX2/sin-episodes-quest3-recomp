#!/usr/bin/env python3
"""Phase1781: source-authenticate original 2006 PE32 engine server class-ID map.

Read-only original engine/client/server identity, complete 283B matcher,
105B case-insensitive comparison wrapper and 78B ASCII lower-case helper.
This does not recover the real server class list order or execute networking.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_engine_recvtable_growth_phase1776 import (
    PE32, ENGINE_SHA, need, exact, exact_call,
)

CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
MATCH_VA=0x20007C30
MATCH_BYTES=283
MATCH_SHA="eef60794ea5ad69e8b429830b1b2dbcc5de84e375ef9006c8e28e447226a3292"
COMPARE_VA=0x20268E83
COMPARE_BYTES=105
COMPARE_SHA="170e53a11554f7c08b97ad49a727a9577942d0d8d8a30790f291b2696206ae5c"
ASCII_VA=0x20269380
ASCII_BYTES=78
ASCII_SHA="9208efe7b20ebf707490aa3334dabf576a42bfabcb93356dfd2505c20dd6d658"
SOURCE_CLIENT_WORLD_NAME=0x242961DC
SOURCE_SERVER_WORLD_NAME=0x2243D020

def whole(pe:PE32,va:int,length:int,sha:str)->None:
    need(hashlib.sha256(pe.at(va,length)).hexdigest()==sha,
         "complete 2006 engine function fingerprint changed "+hex(va))

def source_text(pe:PE32,va:int,phrase:str)->None:
    need(pe.at(va,len(phrase)+1)==phrase.encode("ascii")+b"\x00",
         "original source client/server table name changed "+hex(va))

def verify(engine:bytes,client:bytes|None=None,server:bytes|None=None)->dict:
    need(hashlib.sha256(engine).hexdigest()==ENGINE_SHA,
         "whole original engine SHA differs")
    image=PE32(engine)
    need(image.base==0x20000000,"original engine PE32 base mismatch")
    whole(image,MATCH_VA,MATCH_BYTES,MATCH_SHA)
    whole(image,COMPARE_VA,COMPARE_BYTES,COMPARE_SHA)
    whole(image,ASCII_VA,ASCII_BYTES,ASCII_SHA)
    exact(image,MATCH_VA+MATCH_BYTES,b"\xCC"*5)
    # The two original name checks call exactly the SAME case-insensitive
    # compare wrapper; it uses the ASCII case-folding fallback when locale
    # tables are absent, or applies locale mapping when configured.
    exact_call(image,0x20007CB7,COMPARE_VA)
    exact_call(image,0x20007CDD,COMPARE_VA)
    exact_call(image,0x20268EAB,ASCII_VA)
    for va,raw in (
        (0x20007C30,bytes.fromhex("83ec08558be9")),
        (0x20007C36,bytes.fromhex("8b8de4410000")),
        (0x20007C45,bytes.fromhex("8b95e0410000")),
        (0x20007C50,bytes.fromhex("3932")),
        (0x20007C70,bytes.fromhex("8bb5e0410000")),
        (0x20007C82,bytes.fromhex("8b5e04")),
        (0x20007CB2,bytes.fromhex("8b4708")),
        (0x20007CC3,bytes.fromhex("8b7f10")),
        (0x20007CCB,bytes.fromhex("893e")),
        (0x20007CD2,bytes.fromhex("8b4f0c")),
        (0x20007CD5,bytes.fromhex("8b790c")),
        (0x20007CD8,bytes.fromhex("8b5e08")),
        (0x20007CE9,bytes.fromhex("8b16")),
        (0x20007CEB,bytes.fromhex("8b442410")),
        (0x20007CEF,bytes.fromhex("894214")),
        (0x20007D0A,bytes.fromhex("8344241410")),
        (0x20007D0F,bytes.fromhex("83c001")),
        (0x20007D25,bytes.fromhex("b001")),
        (0x20007D44,bytes.fromhex("32c0")),
        (0x20268E9F,bytes.fromhex("837b1400")),
        (0x202693A2,bytes.fromhex("2c413c1a")),
        (0x202693B1,bytes.fromhex("2c413c1a")),
    ):exact(image,va,raw)
    # The original 16-byte server class-info record stores its client
    # class pointer at +0, name +4, SendTable name +8. The CLIENT class
    # record's classId at +0x14 receives the ZERO-BASED SERVER INDEX.
    report={
        "status":"ORIGINAL_ENGINE_SERVER_ORDER_CLASS_ID_BINDING_AUTHENTICATED",
        "original_engine_sha256":ENGINE_SHA,
        "matcher_va":hex(MATCH_VA),
        "matcher_bytes":MATCH_BYTES,
        "matcher_sha256":MATCH_SHA,
        "source_server_class_array_offset":"+0x41e0",
        "source_server_class_count_offset":"+0x41e4",
        "source_server_class_record_bytes":16,
        "source_server_record_name_offset":"+0x04",
        "source_server_record_sendtable_name_offset":"+0x08",
        "source_clientclass_network_name_offset":"+0x08",
        "source_clientclass_recvtable_pointer_offset":"+0x0c",
        "source_clientclass_next_offset":"+0x10",
        "source_recvtable_name_offset":"+0x0c",
        "assigned_client_class_id_offset":"+0x14",
        "class_id_source":"zero-based SERVER class-info ordinal",
        "case_insensitive_comparison_va":hex(COMPARE_VA),
        "case_insensitive_wrapper_sha256":COMPARE_SHA,
        "ascii_fallback_va":hex(ASCII_VA),
        "ascii_fallback_sha256":ASCII_SHA,
        "missing_client_class":"logged and skipped; nonfatal",
        "mismatched_datatable_name":"error; returns false",
        "real_server_network_class_order_recovered":False,
        "production_class_ids_enabled":False,
    }
    if client is not None or server is not None:
        need(client is not None and server is not None,
             "client.dll and server.dll must both be supplied to check World names")
        need(hashlib.sha256(client).hexdigest()==CLIENT_SHA and
             hashlib.sha256(server).hexdigest()==SERVER_SHA,
             "original client/server whole module SHA mismatch")
        c,s=PE32(client),PE32(server)
        need(c.base==0x24000000 and s.base==0x22000000,
             "wrong original client/server base")
        source_text(c,SOURCE_CLIENT_WORLD_NAME,"DT_World")
        source_text(s,SOURCE_SERVER_WORLD_NAME,"DT_WORLD")
        report["source_world_client_recvtable"]="DT_World"
        report["source_world_server_sendtable"]="DT_WORLD"
        report["original_case_mismatch_is_compatible"]=True
    return report

def self_test()->None:
    def ascii_eq(a:str,b:str)->bool:
        return len(a)==len(b) and all(
            (ord(c)+32 if "A"<=c<="Z" else ord(c))==
            (ord(d)+32 if "A"<=d<="Z" else ord(d))
            for c,d in zip(a,b))
    need(ascii_eq("DT_World","DT_WORLD") and
         ascii_eq("CWorld","cWORLD") and
         not ascii_eq("DT_World","DT_WORLDS"),
         "original-free ASCII casefold comparison changed")
    try:verify(b"fake retail engine.dll")
    except ValueError:pass
    else:raise AssertionError("incorrect owner original accepted")
    print("PASS Phase1781 source class-ID matcher: ASCII World table names and original SHA refusal")

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine",type=Path)
    parser.add_argument("--client",type=Path)
    parser.add_argument("--server",type=Path)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    need(args.self_test or args.engine is not None,
         "use --self-test or unchanged private --engine")
    if args.self_test:self_test()
    if args.engine is not None:
        print(json.dumps(verify(
            args.engine.read_bytes(),
            args.client.read_bytes() if args.client else None,
            args.server.read_bytes() if args.server else None),
            indent=2,sort_keys=True))
    else:
        need(args.client is None and args.server is None,
             "--client/--server require --engine")
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1781 original engine class IDs: "+str(error),file=sys.stderr)
        sys.exit(1)
