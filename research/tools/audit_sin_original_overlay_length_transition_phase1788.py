#!/usr/bin/env python3
"""Phase1788 owner-original read-only 353B AnimOverlay count-change audit.

Checks original callback ordering and independent 32B/68B vector counts
without publishing 2006 PE32 executable bytes. CI uses self-test only.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_prepare_array_phase1787 import (
    CLIENT_SHA, PE32, need, verify as verify_phase1787,
)
METHODS=(
 (0x240C3500,353,"df9c1ac392cba85a2108dc7ff8e5130d4aaaed33e94a6c64c0aca54957abe309"),
 (0x240C04E0,111,"70a12f14cd7271ef260f44845ef1d45ec8fcfee9da034da92c4a84e76c980d6d"),
 (0x240C06E0,149,"1bef6acc6412e1b6e44b2e59537e5684534b4c3a978d5a992534e1064678890c"),
)
INSTRUCTIONS=(
 (0x240C350D,"8b8fb0070000"), # previous overlay count +0x7B0
 (0x240C3513,"8d9fa4070000"), # overlay array header +0x7A4
 (0x240C3521,"0f8434010000"), # unchanged count fast return
 (0x240C3531,"8b03"), # previous 32B backing pointer
 (0x240C3543,"3b730c"), # detach loop bounded by prior overlay count
 (0x240C3554,"8b4b0c"), # insert 32B items at prior overlay count
 (0x240C3566,"8b87c4070000"), # companion insert index from +0x7C4
 (0x240C3575,"50"), # pass separate companion count
 (0x240C357F,"8b430c"), # removal source previous overlay count
 (0x240C35B1,"29730c"), # remove N from overlay logical count
 (0x240C35C3,"396c242c"), # target count controls rebuild
 (0x240C35F4,"8bb7b8070000"), # companion vector pointer +0x7B8
 (0x240C3600,"8b3b"), # overlay backing pointer
 (0x240C364A,"8344241020"), # 32-byte overlay element increment
 (0x240C364F,"83c544"), # 68-byte companion element increment
 (0x240C04E3,"8b9694070000"), # detached registration count +0x794
 (0x240C04EF,"8b8688070000"), # detached registry data +0x788
 (0x240C07FC,"016b0c"), # insert 32B vector increments logical size
 (0x240C28C0,"017b0c"), # companion insert updates own logical size
 (0x240C2901,"83c644"), # companion stride 68 bytes
)
CALLS=(
 (0x240C3538,0x240C04E0), # detach old layer references
 (0x240C355D,0x240C07D0), # insert overlay slots
 (0x240C3576,0x240C2890), # append companion state
 (0x240C35A5,0x24248B50), # conditional memory relocation path
 (0x240C35BC,0x240C06E0), # remove companion entries
 (0x240C3622,0x24061220), # rebuild each requested layer
 (0x240C363C,0x240C88E0), # animation data interop
)

def verify(source:bytes)->dict:
    parent=verify_phase1787(source)
    need(parent["original_client_sha256"]==CLIENT_SHA,"parent source authentication")
    pe=PE32(source)
    for va,size,digest in METHODS:
        need(hashlib.sha256(pe.at(va,size)).hexdigest()==digest,
             "whole original source function "+hex(va))
        need(pe.at(va+size,1)==b"\xCC","source function boundary "+hex(va))
    for va,hx in INSTRUCTIONS:
        raw=bytes.fromhex(hx)
        need(pe.at(va,len(raw))==raw,"source instruction "+hex(va))
    for va,target in CALLS:
        op=pe.at(va,5)
        need(op[0]==0xE8 and va+5+struct.unpack("<i",op[1:])[0]==target,
             "original direct call "+hex(va))
    return {
        "status":"ORIGINAL_353B_ANIMATION_OVERLAY_LENGTH_TRANSITION_ORDER_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "source_length_handler_va":"0x240c3500",
        "source_length_handler_bytes":353,
        "source_detach_helper_va":"0x240c04e0",
        "source_detach_helper_bytes":111,
        "source_companion_remove_va":"0x240c06e0",
        "source_companion_remove_bytes":149,
        "old_overlay_active_count_parent_offset":"0x7b0",
        "old_companion_count_parent_offset":"0x7c4",
        "companion_insertion_uses_separate_count":True,
        "source_registered_layer_count_parent_offset":"0x794",
        "source_overlay_element_stride":32,
        "source_companion_element_stride":68,
        "source_detach_then_grow_or_shrink_then_reinitialize":True,
        "host_plan_executes_gameplay_callbacks":False,
        "native_change_handler_fully_reconstructed":False,
    }

def self_test()->None:
    need(len(INSTRUCTIONS)>=18 and len(CALLS)>=7,"source witness count")
    need(len({p for p,_ in INSTRUCTIONS})==len(INSTRUCTIONS),"unique instructions")
    need(len({p for p,_ in CALLS})==len(CALLS),"unique calls")
    try:verify(b"counterfeit original client")
    except ValueError:pass
    else:raise AssertionError("fabricated original accepted")
    print("PASS Phase1788 source-only count-change witness uniqueness and fake original rejection")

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
        print("FAIL Phase1788:",str(error),file=sys.stderr)
        sys.exit(1)
