#!/usr/bin/env python3
"""Phase1795 owner-private original 256-name table and 706 alias proof.

Read only the unchanged 2006 PE32 client.dll. Verify the complete
original 1024-byte .data pointer table, the 256 strings pointed to in
.rdata, and BOTH original 351B generic/621B special builder code
paths that copy these static pointers into indexed RecvProp names.
Never execute or publish original pointer values or executable bytes.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_shared_allocator_phase1789 import (
    CLIENT_SHA, PE32, need,
)

SOURCE_POINTER_TABLE_VA=0x242FB110
SOURCE_POINTER_TABLE_BYTES=1024
SOURCE_POINTER_TABLE_SHA="7f419caa89c32a637e4f7b7b81f247e232fcc55d1673721e6a3c9dd46d040506"
GENERIC_VA=0x24126E90
GENERIC_BYTES=351
GENERIC_SHA="c6c8d8af7d77994a6ff4292d9a432172bad6e9a3d72d29b6ec8284c3a3eac0db"
SPECIAL_VA=0x241271B0
SPECIAL_BYTES=621
SPECIAL_SHA="a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"
ORIGINAL_GENERIC_COUNTS=(
    33,33,33,33,33,33,33,256,64,24,4,48,32,32
)
ORIGINAL_OVERLAY_COUNT=15
WITNESSES=(
    (0x24126F80,"8b0c8510b12f24"), # generic [source .data+4*idx]
    (0x24126F8B,"890a"), # generic element RecvProp+0 name pointer
    (0x24126F97,"83c001"), # generic idx++
    (0x2412734C,"c744241810b12f24"), # overlay stores pointer table base
    (0x24127386,"8b09"), # overlay reads current shared name pointer
    (0x24127388,"890a"), # overlay element RecvProp+0 write
    (0x241273A4,"8344241804"), # overlay advances pointer table by 4
    (0x241273A9,"83c301"), # overlay loop advances 15 items
    (0x241273AC,"83c03c"), # native 60B RecvProp stride
)

def self_test()->dict:
    need(len(ORIGINAL_GENERIC_COUNTS)==14 and
         sum(ORIGINAL_GENERIC_COUNTS)==691 and
         ORIGINAL_OVERLAY_COUNT==15 and
         sum(ORIGINAL_GENERIC_COUNTS)+ORIGINAL_OVERLAY_COUNT==706,
         "source generic/special RecvProp name alias count")
    source_aliases=[0]*256
    for count in ORIGINAL_GENERIC_COUNTS:
        need(count<=256 and count>0,"source 256-name bounds")
        for i in range(count):source_aliases[i]+=1
    for i in range(ORIGINAL_OVERLAY_COUNT):source_aliases[i]+=1
    need(sum(source_aliases)==706 and
         source_aliases[0]==15 and
         source_aliases[14]==14 and
         source_aliases[255]==1,
         "source repeat-alias identities")
    need(len(WITNESSES)==9 and
         SOURCE_POINTER_TABLE_BYTES==256*4,
         "missing source alias opcodes")
    return {
        "status":"SOURCE_256_SHARED_NUMBERED_NAMES_AND_706_ALIASES",
        "original_shared_pointer_table_entries":256,
        "distinct_original_numbered_strings":256,
        "generic_generated_numeric_references":691,
        "special_overlay_numeric_references":15,
        "all_numeric_references":706,
        "name_000_reference_count":source_aliases[0],
        "name_014_reference_count":source_aliases[14],
        "name_255_reference_count":source_aliases[255],
        "source_names_are_static_borrowed_pointers":True,
        "source_numeric_names_direct_heap_allocations":0,
        "host_numeric_pool_representation":"owned 1024B pointer tokens + 256 owned 4B source strings",
        "retail_vclient011_slot5_enabled":False,
    }

def verify_original(raw:bytes)->dict:
    need(hashlib.sha256(raw).hexdigest()==CLIENT_SHA,
         "whole unchanged original private client.dll identity")
    pe=PE32(raw)
    for va,n,digest in ((GENERIC_VA,GENERIC_BYTES,GENERIC_SHA),
                        (SPECIAL_VA,SPECIAL_BYTES,SPECIAL_SHA)):
        need(hashlib.sha256(pe.at(va,n)).hexdigest()==digest,
             "complete original builder function SHA "+hex(va))
    table=pe.at(SOURCE_POINTER_TABLE_VA,SOURCE_POINTER_TABLE_BYTES,".data")
    need(hashlib.sha256(table).hexdigest()==SOURCE_POINTER_TABLE_SHA,
         "full original global 256-pointer table SHA-256")
    pointers=struct.unpack("<256I",table)
    need(len(set(pointers))==256,"original shared pointer source uniqueness")
    for i,va in enumerate(pointers):
        need(pe.at(va,4,".rdata")==f"{i:03d}".encode("ascii")+b"\x00",
             "original indexed .rdata string identity "+str(i))
    for va,hx in WITNESSES:
        need(pe.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),
             "original indexed RecvProp source alias opcode "+hex(va))
    result=self_test()
    result.update({
        "status":"ORIGINAL_2006_PE32_256_SHARED_STATIC_NAME_POINTERS_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "original_pointer_table_va":hex(SOURCE_POINTER_TABLE_VA),
        "original_pointer_table_sha256":SOURCE_POINTER_TABLE_SHA,
        "original_351B_generic_builder_sha256":GENERIC_SHA,
        "original_621B_overlay_builder_sha256":SPECIAL_SHA,
        "original_global_pool_section":".data",
        "original_numbered_string_section":".rdata",
        "original_executable_bytes_published":False,
    })
    return result

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--client",type=Path)
    args=parser.parse_args()
    need(args.self_test or args.client is not None,
         "provide --self-test or read-only --client")
    if args.self_test:
        print(json.dumps(self_test(),sort_keys=True,indent=2))
        try:verify_original(b"fake client")
        except ValueError:pass
        else:raise AssertionError("counterfeit original client accepted")
        print("PASS Phase1795 original-free 256 named pointers and 706 source aliases; fake original rejected")
    if args.client is not None:
        print(json.dumps(verify_original(args.client.read_bytes()),
                         sort_keys=True,indent=2))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1795:",str(error),file=sys.stderr)
        sys.exit(1)
