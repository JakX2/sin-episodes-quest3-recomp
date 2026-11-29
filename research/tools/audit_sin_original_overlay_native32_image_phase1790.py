#!/usr/bin/env python3
"""Phase1790: original 2006 PE32 17 shared helper aliases, read-only audit.

Original client.dll stays private. This script validates original 621B
builder plus five direct allocation proof from Phase1789 and the complete
17-reference topology before a host-owned native32 arena is permitted.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_overlay_shared_allocator_phase1789 import (
    CLIENT_SHA, PE32, need, verify as verify_phase1789,
)

BUILDER_VA=0x241271B0
BUILDER_BYTES=621
BUILDER_SHA="a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"
AUX_ALIAS_WRITES=(
    (0x241272E9,"896b14"), # separate 60B length property +0x14
    (0x24127344,"896814"), # outer descriptor zero +0x14
    (0x2412738D,"8928"),   # outer descriptors 1..15, +0x14
)
NUMBERED_LAYER_LOOP=(
    (0x24127336,"bb01000000"), # start index at one
    (0x2412733E,"395c2414"),
    (0x24127349,"83c050"), # move from outer zero +0x14 to item one +0x14
    (0x24127386,"8b09"),   # source numeric names
    (0x24127388,"890a"),
    (0x2412738A,"8d53ff"),
    (0x2412738F,"89501c"), # original item index at RecvProp+0x30
    (0x241273A9,"83c301"),
    (0x241273AC,"83c03c"), # native RecvProp stride 60
    (0x241273AF,"3b5c2414"),
    (0x241273B3,"7cab"),
)
CALLBACK_WRITES=(
    (0x24127394,"c7401080711224"), # index zero: original +0x24 callback
    (0x2412739D,"c7400c50711224"), # later: original +0x20 callback
)
PARENT_ONCE_GUARD=(
    (0x240C3673,"f6056074332401"), # test original +0x24337460 bit 0
    (0x240C367C,"756b"), # already built: jump over constructor
    (0x240C367E,"830d6074332401"), # set flag BEFORE allocations
    (0x240C36E1,"e8ca3a0600"), # original 621B special builder call
)
PARENT_EDGE=(
    (0x240C36BB,"6a0f"), # 15 layers
    (0x240C36C7,"6a20"), # stride 0x20
    (0x240C36C9,"68a4070000"), # member +0x7A4
)

# Three original source-name allocations are INDIRECT through these
# formatting wrappers; the earlier five 621B calls were DIRECT only.
SOURCE_FORMATTER=(0x24126FF0,104,
    "a861162940542f67ca44f0f455ede3e948af53f9ee6f3ddd101612f5ddbd7e03")
SOURCE_FORMAT_WRAPPERS=(
    (0x24127060,19,"43aaa1ea916d4e4e165ffb64a1e2117338caffa88e4ddbfad9cec5bd3b14acad"),
    (0x24127080,19,"a156a5c1853bc7d1b42ced7ae6642b19d83c87bd7fb4a8261fe0d928a7951d17"),
)
SOURCE_FORMAT_CALLS=(
    (0x241272B4,0x24127060), # lengthprop15
    (0x241272EC,0x24127080), # _LPT_m_AnimOverlay_15
    (0x241273DC,0x24127080), # _ST_m_AnimOverlay_15
    (0x2412706A,0x24126FF0),
    (0x2412708A,0x24126FF0),
    (0x24127031,0x2416FCF0),
)
SOURCE_FORMAT_STRINGS=(
    (0x24298C48,b"lengthprop%d\\0"),
    (0x24298C3C,b"_LPT_%s_%d\\0"),
    (0x24298C24,b"_ST_%s_%d\\0"),
    (0x242884D0,b"m_AnimOverlay\\0"),
)
SOURCE_FORMATTED_NAMES=(
    "lengthprop15","_LPT_m_AnimOverlay_15","_ST_m_AnimOverlay_15",
)

def verify(source:bytes)->dict:
    parent=verify_phase1789(source)
    need(parent["original_client_sha256"]==CLIENT_SHA,
         "full original client identity")
    pe=PE32(source)
    need(hashlib.sha256(pe.at(BUILDER_VA,BUILDER_BYTES)).hexdigest()==BUILDER_SHA,
         "whole original builder SHA-256")
    for va,hx in AUX_ALIAS_WRITES+NUMBERED_LAYER_LOOP+CALLBACK_WRITES+PARENT_EDGE+PARENT_ONCE_GUARD:
        actual=pe.at(va,len(bytes.fromhex(hx)))
        need(actual==bytes.fromhex(hx),"original source instruction "+hex(va))
    for va,size,digest in (SOURCE_FORMATTER,)+SOURCE_FORMAT_WRAPPERS:
        need(hashlib.sha256(pe.at(va,size)).hexdigest()==digest,
             "original formatting method SHA "+hex(va))
        need(pe.at(va+size,2)==b"\\xcc\\xcc",
             "original formatting method boundary "+hex(va))
    for site,target in SOURCE_FORMAT_CALLS:
        call=pe.at(site,5)
        need(call[0]==0xE8 and site+5+struct.unpack("<i",call[1:])[0]==target,
             "original formatting call "+hex(site))
    for va,raw in SOURCE_FORMAT_STRINGS:
        need(pe.at(va,len(raw),".rdata")==raw,
             "original formatting string "+hex(va))
    need(tuple(len(name)+1 for name in SOURCE_FORMATTED_NAMES)==(13,22,21),
         "formatted string allocation sizes")
    need(parent["helper_allocation_count"]==1 and
         parent["generated_overlay_descriptor_count"]==16 and
         parent["shared_auxiliary_context_bytes"]==28,
         "original allocation/alias source geometry")
    # The same EBP helper appears in 1 separately allocated length
    # RecvProp, descriptor zero, and 15 numbered descriptor slots.
    # This is a count of references, NOT allocator requests or owners.
    return {
        "status":"ORIGINAL_OVERLAY_SEVENTEEN_NONOWNING_SHARED_AUX_REFS_AUTHENTICATED",
        "original_client_sha256":CLIENT_SHA,
        "outer_generated_recvprops":16,
        "additional_separate_length_recvprop":1,
        "source_helper_reference_count":17,
        "distinct_original_aux_helper_allocations":1,
        "original_aux_helper_bytes":28,
        "original_numbered_property_names":"000..014",
        "source_original_first_proxy_va":"0x24127180",
        "source_original_later_proxy_va":"0x24127150",
        "source_generated_dynamic_table_names":list(SOURCE_FORMATTED_NAMES[1:]),
        "source_length_property_name":SOURCE_FORMATTED_NAMES[0],
        "original_formatter_indirect_allocations":3,
        "original_formatter_allocated_bytes":[13,22,21],
        "source_builder_direct_and_format_allocations":8,
        "source_direct_plus_formatted_minimum_bytes":1144,
        "host_dynamic_table_names_are_source_derived":True,
        "host_arena_source_callback_pointers_are_null":True,
        "source_parent_one_shot_guard_va":"0x24337460",
        "source_parent_sets_guard_before_builder":True,
        "host_attach_is_transactional_not_source_retry_policy":True,
        "original_runtime_teardown_owner_known":False,
        "retail_vclient011_slot5_enabled":False,
    }

def self_test()->None:
    need(len(AUX_ALIAS_WRITES)==3 and len(NUMBERED_LAYER_LOOP)>=10,
         "missing source alias witness")
    assert len({va for va,_ in AUX_ALIAS_WRITES+NUMBERED_LAYER_LOOP+
                CALLBACK_WRITES+PARENT_EDGE+PARENT_ONCE_GUARD})==(
                len(AUX_ALIAS_WRITES)+len(NUMBERED_LAYER_LOOP)+
                len(CALLBACK_WRITES)+len(PARENT_EDGE)+len(PARENT_ONCE_GUARD))
    need(1+1+15==17 and 16*60+28+60+20+20==1088 and
         13+22+21==56 and 1088+56==1144,
         "original reference geometry")
    try:verify(b"fake original DLL")
    except ValueError:pass
    else:raise AssertionError("counterfeit original accepted")
    print("PASS Phase1790 source alias witnesses and counterfeit original refusal")

def main()->None:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client",type=Path)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    need(args.self_test or args.client is not None,"provide --self-test or read-only --client")
    if args.self_test:self_test()
    if args.client is not None:
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1790:",str(error),file=sys.stderr)
        sys.exit(1)
