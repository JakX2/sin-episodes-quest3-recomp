#!/usr/bin/env python3
"""Phase1793 original PE32 RecvTable constructor ABI, private read-only audit.

Original client.dll stays owner-private. Authenticates two distinct
original 2006 PE32 20B table constructors, complete body hashes and
two overlay source builder CALL sites to the dynamic constructor.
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

STATIC_VA=0x24126A30
STATIC_BYTES=34
STATIC_SHA="6f9e7546053378e2146df443c8244c8250fa214ff339c5404fefd8c291a05555"
DYNAMIC_VA=0x24126D50
DYNAMIC_BYTES=36
DYNAMIC_SHA="c6ebab665525b706f20c7c67603ec975f835084052ad0e3a0883029f54305697"
BUILDER_VA=0x241271B0
BUILDER_BYTES=621
BUILDER_SHA="a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"
ORIGINAL_CONSTRUCTOR_CALL_SITES=(0x24127307,0x241273F1)
# These are source opcode witnesses only, not bytes published from original DLL.
STATIC_FIELDS={
    0x24126A38:"8901",    # RecvTable +0 = prop array
    0x24126A3C:"895104",  # +4 = property count
    0x24126A43:"894108",  # +8 runtime metadata = zero
    0x24126A46:"89510c",  # +12 network table name
    0x24126A49:"884110",  # +16 flag = zero
    0x24126A4C:"884111",  # +17 visited flag = zero
}
DYNAMIC_FIELDS={
    0x24126D5A:"8908",
    0x24126D5E:"895004",
    0x24126D65:"894808",
    0x24126D68:"89500c",
    0x24126D6B:"884810",
    0x24126D6E:"884811",
}

def verify(original:bytes)->dict:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "whole original private client.dll identity")
    pe=PE32(original)
    for va,size,digest in ((STATIC_VA,STATIC_BYTES,STATIC_SHA),
                           (DYNAMIC_VA,DYNAMIC_BYTES,DYNAMIC_SHA),
                           (BUILDER_VA,BUILDER_BYTES,BUILDER_SHA)):
        need(hashlib.sha256(pe.at(va,size)).hexdigest()==digest,
             "whole original table constructor/builder SHA "+hex(va))
    for va,hx in {**STATIC_FIELDS,**DYNAMIC_FIELDS}.items():
        need(pe.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),
             "original RecvTable 20B field write "+hex(va))
    builder=pe.at(BUILDER_VA,BUILDER_BYTES)
    calls=[]
    for offset in range(len(builder)-4):
        if builder[offset]!=0xE8:continue
        rel=struct.unpack_from("<i",builder,offset+1)[0]
        site=BUILDER_VA+offset
        if site+5+rel==DYNAMIC_VA:calls.append(site)
    need(calls==list(ORIGINAL_CONSTRUCTOR_CALL_SITES),
         "original overlay exactly two dynamic RecvTable constructor sites")
    return {
        "status":"ORIGINAL_STATIC_AND_DYNAMIC_RECVTABLE_20B_CONSTRUCTOR_ABI_VERIFIED",
        "original_client_sha256":CLIENT_SHA,
        "static_constructor_va":hex(STATIC_VA),
        "static_constructor_bytes":STATIC_BYTES,
        "dynamic_constructor_va":hex(DYNAMIC_VA),
        "dynamic_constructor_bytes":DYNAMIC_BYTES,
        "native_prop_array_offset":0,
        "native_prop_count_offset":4,
        "native_runtime_metadata_offset":8,
        "native_table_name_offset":12,
        "native_zero_flags":[16,17],
        "original_overlay_dynamic_ctor_calls":[hex(x) for x in calls],
        "original_executable_bytes_published":False,
        "source_heap_destructor_ownership_proven":False,
        "retail_vclient011_slot5_enabled":False,
    }

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--client",type=Path)
    args=parser.parse_args()
    need(args.self_test or args.client is not None,
         "specify --self-test or read-only --client")
    if args.self_test:
        need(len(STATIC_FIELDS)==6 and len(DYNAMIC_FIELDS)==6 and
             len(ORIGINAL_CONSTRUCTOR_CALL_SITES)==2,
             "source constructor proof geometry")
        try:verify(b"counterfeit client")
        except ValueError:pass
        else:raise AssertionError("counterfeit original client accepted")
        print("PASS Phase1793 original static/dynamic 20B constructor source-ABI witnesses, fake-original rejection")
    if args.client is not None:
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (ValueError,OSError,struct.error) as error:
        print("FAIL Phase1793:",str(error),file=sys.stderr)
        sys.exit(1)
