#!/usr/bin/env python3
"""Phase1789 source-authenticated five direct original overlay allocations.

Read-only: verify original PE32, two byte-equivalent client allocator wrappers,
source 621B builder callsites and 16-to-one auxiliary context alias topology.
No original code bytes or binary are committed.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_length_transition_phase1788 import (
    CLIENT_SHA, PE32, need, verify as verify_phase1788,
)

BUILDER_VA=0x241271B0
BUILDER_BYTES=621
BUILDER_SHA="a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"
ALLOCATOR_ORIGINAL_OLD=0x2416F8F0
ALLOCATOR_ORIGINAL_NEW=0x2416FCF0
ALLOCATOR_BYTES=79
ALLOCATOR_OLD_SHA="e4682f7b52bf956d9769e11f7390b3f6b17076d25e36f35951211b5a6e1fe82a"
ALLOCATOR_NEW_SHA="84fffc04db883f146d64edf1f474b61b5fe03cb36e95b5fcd717ece17e793acf"
RESOLVER=0x2416F7F0
FREE_ORIGINAL_OLD=0x2416F940
FREE_ORIGINAL_NEW=0x2416FD60
FREE_BYTES=18
FREE_SHA="c597a60f0eca41a3544aef8a22df99bd70535de676d5bf7f73477f0865daea73"
ALLOC_CALL_SITES=(0x241271FE,0x24127233,0x2412728A,0x241272F5,0x241273B7)
DIRECT_BYTES=(960,28,60,20,20)
WITNESSES=(
    (0x241271D1,"8d7701"), # 15+1 = 16 descriptors
    (0x241271D6,"c1e104"), # 16x15 => ...
    (0x241271D9,"2bce"),
    (0x241271DB,"03c9"), # x2
    (0x241271DD,"03c9"), # x2 => 60 per descriptor
    (0x24127231,"6a1c"), # 28B helper allocation
    (0x24127288,"6a3c"), # 60B length property
    (0x241272F1,"6a14"), # 20B length table
    (0x241273B5,"6a14"), # 20B overlay table
    (0x241272E9,"896b14"), # length property's +20 shared helper reference
    (0x24127344,"896814"), # outer slot0's +20 helper reference
    (0x2412738D,"8928"), # all numbered type5 descriptors' +20 helper reference
    (0x241273A9,"83c301"), # 15 iterations
    (0x241273AF,"3b5c2414"),
    (0x241273B3,"7cab"),
)

def rel32_call_target(pe:PE32,site:int)->int:
    op=pe.at(site,5)
    need(op[0]==0xE8,"original direct call missing "+hex(site))
    return site+5+struct.unpack("<i",op[1:])[0]

def verify(data:bytes)->dict:
    parent=verify_phase1788(data)
    need(parent["original_client_sha256"]==CLIENT_SHA,"parent source")
    pe=PE32(data)
    builder=pe.at(BUILDER_VA,BUILDER_BYTES)
    need(hashlib.sha256(builder).hexdigest()==BUILDER_SHA,"original 621B builder")
    need(pe.at(BUILDER_VA+BUILDER_BYTES,2)==b"\xCC\xCC","source builder boundary")
    original_alloc=pe.at(ALLOCATOR_ORIGINAL_OLD,ALLOCATOR_BYTES)
    builder_alloc=pe.at(ALLOCATOR_ORIGINAL_NEW,ALLOCATOR_BYTES)
    need(hashlib.sha256(original_alloc).hexdigest()==ALLOCATOR_OLD_SHA,
         "existing Phase1720 allocator wrapper")
    need(hashlib.sha256(builder_alloc).hexdigest()==ALLOCATOR_NEW_SHA,
         "original overlay builder allocator wrapper")
    need(pe.at(ALLOCATOR_ORIGINAL_NEW+ALLOCATOR_BYTES,1)==b"\xCC",
         "original overlay allocator end")
    # Two 79B wrappers have identical instructions and shared native globals,
    # except the E8 relative call displacement to SAME lazy resolver.
    def normalized(blob:bytes)->bytes:
        need(blob[19]==0xE8,"lazy resolver E8 instruction")
        return blob[:20]+b"\0\0\0\0"+blob[24:]
    need(normalized(original_alloc)==normalized(builder_alloc),
         "allocator clone instruction mismatch")
    for address in (ALLOCATOR_ORIGINAL_OLD,ALLOCATOR_ORIGINAL_NEW):
        need(rel32_call_target(pe,address+19)==RESOLVER,
             "allocator wrapper uses different lazy context")
    need(pe.at(FREE_ORIGINAL_OLD,FREE_BYTES)==pe.at(FREE_ORIGINAL_NEW,FREE_BYTES),
         "original free wrapper aliases differ")
    need(hashlib.sha256(pe.at(FREE_ORIGINAL_NEW,FREE_BYTES)).hexdigest()==FREE_SHA,
         "original direct-free wrapper")
    for site,hx in WITNESSES:
        raw=bytes.fromhex(hx)
        need(pe.at(site,len(raw))==raw,"original helper alias/write witness "+hex(site))
    for site in ALLOC_CALL_SITES:
        need(rel32_call_target(pe,site)==ALLOCATOR_ORIGINAL_NEW,
             "builder direct allocator call changed "+hex(site))
    # Scan raw E8 patterns. False-positive overlapping operands can occur,
    # but every source target-match must still be one of the known five.
    alloc_found=[]
    free_found=[]
    for i in range(len(builder)-4):
        if builder[i]!=0xE8:continue
        target=BUILDER_VA+i+5+struct.unpack_from("<i",builder,i+1)[0]
        if target==ALLOCATOR_ORIGINAL_NEW:alloc_found.append(BUILDER_VA+i)
        if target in (FREE_ORIGINAL_OLD,FREE_ORIGINAL_NEW):
            free_found.append(BUILDER_VA+i)
    need(tuple(alloc_found)==ALLOC_CALL_SITES,"five exact source allocation sites")
    need(not free_found,"unexpected direct native free inside builder")
    need(sum(DIRECT_BYTES)==1088,"five direct allocation request size sum")
    return {
        "status":"ORIGINAL_OVERLAY_FIVE_DIRECT_ALLOCATIONS_16_SHARED_AUX_ALIASES_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "original_builder_va":hex(BUILDER_VA),
        "original_allocator_wrapper_va":hex(ALLOCATOR_ORIGINAL_NEW),
        "equivalent_existing_phase1720_wrapper_va":hex(ALLOCATOR_ORIGINAL_OLD),
        "original_free_wrapper_va":hex(FREE_ORIGINAL_NEW),
        "direct_allocation_sites":[hex(va) for va in ALLOC_CALL_SITES],
        "direct_allocation_request_bytes":list(DIRECT_BYTES),
        "direct_requests_total_bytes":sum(DIRECT_BYTES),
        "generated_overlay_descriptor_count":16,
        "shared_auxiliary_context_bytes":28,
        "helper_is_aliased_at_recvprop_plus":20,
        "helper_allocation_count":1,
        "direct_free_calls_inside_builder":0,
        "other_formatted_name_allocations_possible":True,
        "original_runtime_cleanup_owner_proven":False,
        "can_activate_original_callbacks":False,
    }

def self_test()->None:
    need(len(ALLOC_CALL_SITES)==5 and sum(DIRECT_BYTES)==1088,
         "direct request geometry")
    need(len({site for site,_ in WITNESSES})==len(WITNESSES),
         "unique source instruction witnesses")
    try:verify(b"fabricated original binary")
    except ValueError:pass
    else:raise AssertionError("fabricated game client accepted")
    print("PASS Phase1789 source-only allocator clone geometry and false-original refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "provide --self-test or unchanged read-only original --client")
    if args.self_test:self_test()
    if args.client is not None:
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1789: "+str(error),file=sys.stderr)
        sys.exit(1)
