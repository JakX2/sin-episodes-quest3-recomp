#!/usr/bin/env python3
"""Phase1787: source-proof 65B overlay zero-fill and 79B capacity helper.

Read-only original DLL verification. No 2006 PE32 executable bytes leave
this tool; public CI runs self-test without the owner-provided original.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_helper_abi_phase1786 import (
    CLIENT_SHA, PE32, need, verify as verify_phase1786,
)

CAPACITY_VA=0x240C0270
CAPACITY_SIZE=79
CAPACITY_SHA="1f2d88810887c04f40a02477a503bda3ccf2f6b07162d6044e04f632e4175ae4"
GROW_VA=0x240C0780
GROW_SIZE=65
GROW_SHA="f0e59c3637bdfdae7c8a73b72119f9a26992a6c57b81686cfbb8bece9a40fbdd"
INSTRUCTIONS=(
 (0x240C0277,"394604"), # original vector capacity at +4
 (0x240C027C,"837e08ff"), # external growth sentinel at +8
 (0x240C0284,"894604"), # update backing capacity +4
 (0x240C0287,"c1e005"), # allocation size = target x 32
 (0x240C0298,"8906"), # original backing pointer +0
 (0x240C029C,"894610"), # backing pointer mirror +16
 (0x240C02AF,"894e10"), # mirror on initial allocation
 (0x240C02B6,"8b16"), # sentinel skip-allocation branch
 (0x240C02B8,"895610"), # mirror on sentinel branch
 (0x240C078E,"8d3401"), # locate vector = object + offset
 (0x240C0792,"8b7e0c"), # logical active count at +12
 (0x240C0795,"3bfb"), # no processing if target <= live count
 (0x240C07A3,"2bcf"), # difference in element count
 (0x240C07A5,"c1e105"), # zero byte count = delta x 32
 (0x240C07A8,"c1e705"), # old active byte offset = count x 32
 (0x240C07AB,"033e"), # add backing pointer
 (0x240C07B4,"f3ab"), # zero whole DWORDs
 (0x240C07BB,"f3aa"), # zero trailing bytes
)

def verify(source:bytes)->dict:
    parent=verify_phase1786(source)
    need(parent["original_client_sha256"]==CLIENT_SHA,"parent source authentication")
    pe=PE32(source)
    need(hashlib.sha256(pe.at(CAPACITY_VA,CAPACITY_SIZE)).hexdigest()==CAPACITY_SHA,
         "full 79B native vector capacity helper")
    need(pe.at(CAPACITY_VA+CAPACITY_SIZE,1)==b"\xCC","source capacity boundary")
    need(hashlib.sha256(pe.at(GROW_VA,GROW_SIZE)).hexdigest()==GROW_SHA,
         "full 65B original overlay prepare")
    need(pe.at(GROW_VA+GROW_SIZE,2)==b"\xCC\xCC","source prepare boundary")
    for va,hx in INSTRUCTIONS:
        raw=bytes.fromhex(hx)
        need(pe.at(va,len(raw))==raw,"source opcode "+hex(va))
    call=pe.at(0x240C079C,5)
    need(call[0]==0xE8 and 0x240C079C+5+struct.unpack("<i",call[1:])[0]==CAPACITY_VA,
         "original overlay prepare calls original vector capacity helper")
    return {
        "status":"ORIGINAL_OVERLAY_ARRAY_PREPARE_65B_AND_CAPACITY_HELPER_79B_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "overlay_zero_fill_source_va":hex(GROW_VA),
        "overlay_zero_fill_source_bytes":GROW_SIZE,
        "capacity_helper_source_va":hex(CAPACITY_VA),
        "capacity_helper_source_bytes":CAPACITY_SIZE,
        "source_header_dwords":{"data":0,"capacity":4,"growth_mode":8,
                                "logical_count":12,"data_mirror":16},
        "source_overlay_array_parent_offset":"0x7a4",
        "source_overlay_logical_count_parent_offset":"0x7b0",
        "owner_overlay_maximum_items":15,
        "source_layer_bytes":32,
        "zeroes_new_items_after_grow":True,
        "grow_function_updates_logical_count":False,
        "external_capacity_sentinel_is_minus_one":True,
        "source_checks_allocator_failure":False,
        "host_fails_closed_before_unsafe_external_growth":True,
        "retail_callback_or_allocator_invoked":False,
    }

def self_test()->None:
    need(len(INSTRUCTIONS)>=15 and len(set(a for a,_ in INSTRUCTIONS))==len(INSTRUCTIONS),
         "unique source witnesses")
    try:verify(b"fabricated original client")
    except ValueError:pass
    else:raise AssertionError("fabricated original accepted")
    print("PASS Phase1787 source-only 79B/65B witness catalog and counterfeit DLL refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,"provide --self-test or read-only --client")
    if args.self_test:self_test()
    if args.client is not None:
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1787:",str(error),file=sys.stderr)
        sys.exit(1)
