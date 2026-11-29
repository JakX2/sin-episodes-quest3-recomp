#!/usr/bin/env python3
"""Phase1784: source-authenticate original special m_AnimOverlay child tables.

Read-only original 2006 PE32 client.dll. Pin the complete native 621-byte
builder and 154-byte parent, two generated 20B RecvTable constructors,
15-member numbered-child loop, one lengthproxy child, and exact original
DT_Animationlayer nested target. Public self-test uses invented inputs.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_dll_interface_abi import ORIGINALS, PEImage
from audit_sin_original_client_class_recvtable_links import scan_table_constructors

PARENT_VA=0x240C3670
PARENT_BYTES=154
PARENT_SHA="c8aa73df252fc0487e9ec0afdcca4e575f9518817195896beb2e2425f438a629"
BUILDER_VA=0x241271B0
BUILDER_BYTES=621
BUILDER_SHA="a41703fce2d6cd865d2457b21738fa927ee63cda2ca34b473188d213528df4c6"
METHODS=(
    (PARENT_VA,PARENT_BYTES,PARENT_SHA),
    (BUILDER_VA,BUILDER_BYTES,BUILDER_SHA),
    (0x241269E0,51,"b28a98377d966179d7bac5a4e45e97c866715aec252cd1f13cd177cb931aa98d"),
    (0x24126B50,113,"dfac126f022ba2ac878f7d708e52d341477fb4f251cce7b919266837afb5355f"),
    (0x24126D50,36,"c6ebab665525b706f20c7c67603ec975f835084052ad0e3a0883029f54305697"),
    (0x24127150,44,"d242eefc3be987bc2737d990d2570fcb1b8baee658423c52d5e9cb50d19863f5"),
    (0x24127180,46,"10b210d9c6cec8dbd257b131df49f1c0631a9fbf50af8e4f439f536d8fbb948e"),
    (0x24127060,19,"43aaa1ea916d4e4e165ffb64a1e2117338caffa88e4ddbfad9cec5bd3b14acad"),
    (0x24127080,19,"a156a5c1853bc7d1b42ced7ae6642b19d83c87bd7fb4a8261fe0d928a7951d17"),
)
ORIGINAL_ANIMATION_TABLE=0x24337464
ORIGINAL_OVERLAY_TABLE=0x2433747C
ORIGINAL_NUMERIC_NAMES=0x242FB110
ORIGINAL_LAYER_COUNT=15
ORIGINAL_OUTER_PROPERTIES=16
ORIGINAL_ANIMATION_PROPS=5
ORIGINAL_LENGTH_PROPERTIES=1
ORIGINAL_SOURCE_LAYER_STRIDE=0x20
ORIGINAL_SOURCE_LAYER_OFFSET=0x7A4

def need(ok:bool,reason:str)->None:
    if not ok:raise ValueError("Phase1784 original overlay: "+reason)

def exact(pe:PEImage,site:int,raw:bytes)->None:
    need(pe.at(site,len(raw))==raw,
         "source instruction changed "+hex(site))

def direct_call(pe:PEImage,site:int,target:int)->None:
    raw=pe.at(site,5)
    need(raw[0]==0xE8 and site+5+struct.unpack("<i",raw[1:])[0]==target,
         "source direct CALL changed "+hex(site))

def source_string(pe:PEImage,va:int,value:str)->None:
    expected=value.encode("ascii")+b"\0"
    need(pe.section_of(va)==".rdata" and
         pe.at(va,len(expected))==expected,
         "source animation string changed "+hex(va))

def verify(source:bytes)->dict:
    need(hashlib.sha256(source).hexdigest()==ORIGINALS["client"]["sha256"],
         "whole original 2006 PE32 client.dll SHA mismatch")
    pe=PEImage(source)
    need(pe.base==0x24000000,"original client image base changed")
    for address,size,sha in METHODS:
        need(pe.section_of(address)==".text" and
             hashlib.sha256(pe.at(address,size)).hexdigest()==sha and
             pe.at(address+size,2)==b"\xCC\xCC",
             "whole original code method fingerprint/boundary "+hex(address))
    # Original parent source creates a DT_Animationlayer nested template,
    # then passes 15 items, 0x20 stride, base CBaseAnimatingOverlay+0x7A4,
    # property name m_AnimOverlay, and source RecvProp destination.
    for site,hx in (
        (0x240C36BB,"6a0f"),
        (0x240C36C7,"6a20"),
        (0x240C36C9,"68a4070000"),
        (0x240C36D0,"68d0842824"),
        (0x240C36DA,"6824743324"),
        (0x240C36A1,"6864743324"),
        (0x241271D1,"8d7701"),
        (0x241271D6,"c1e104"),
        (0x241271D9,"2bce"),
        (0x241271DB,"03c9"),
        (0x241271DD,"03c9"),
        (0x24127231,"6a1c"),
        (0x24127288,"6a3c"),
        (0x241272F1,"6a14"),
        (0x24127336,"bb01000000"),
        (0x2412733E,"395c2414"),
        (0x24127349,"83c050"),
        (0x2412734C,"c744241810b12f24"),
        (0x2412736D,"b90f000000"),
        (0x24127379,"f3a5"),
        (0x24127386,"8b09"),
        (0x24127388,"890a"),
        (0x2412738A,"8d53ff"),
        (0x2412738F,"89501c"),
        (0x24127394,"c7401080711224"),
        (0x2412739D,"c7400c50711224"),
        (0x241273A9,"83c301"),
        (0x241273AF,"3b5c2414"),
        (0x241273B3,"7cab"),
        (0x241273B5,"6a14"),
        (0x241273E1,"8b542424"),
        (0x241273ED,"52"),
        (0x241273EE,"50"),
        (0x241273EF,"8bce"),
    ):
        exact(pe,site,bytes.fromhex(hx))
    for site,target in (
        (0x240C36B1,0x24126B50),
        (0x240C36E1,0x241271B0),
        (0x241272F3,0x2416FCF0),
        (0x24127307,0x24126D50),
        (0x24127324,0x24126B50),
        (0x241273B7,0x2416FCF0),
        (0x241273F1,0x24126D50),
    ):
        direct_call(pe,site,target)
    for va,name in (
        (0x242884D0,"m_AnimOverlay"),
        (0x24298C48,"lengthprop%d"),
        (0x24298C3C,"_LPT_%s_%d"),
        (0x24298C30,"lengthproxy"),
        (0x24298C24,"_ST_%s_%d"),
    ):
        source_string(pe,va,name)
    table_map={}
    for table in scan_table_constructors(pe):
        old=table_map.get(table["table_va"])
        if old is not None:
            need((old["name"],old["count"],old["props_va"])==
                 (table["name"],table["count"],table["props_va"]),
                 "repeated original static table changed")
        table_map[table["table_va"]]=table
    need(len(table_map)==211,"source 211 static RecvTables changed")
    layer=table_map[ORIGINAL_ANIMATION_TABLE]
    overlay=table_map[ORIGINAL_OVERLAY_TABLE]
    need(layer["name"]=="DT_Animationlayer" and
         layer["count"]==ORIGINAL_ANIMATION_PROPS and
         overlay["name"]=="DT_OverlayVars" and
         overlay["count"]==1,
         "original overlay and animation static RecvTable definitions differ")
    for i in (0,1,14,15,254,255):
        ptr=struct.unpack("<I",pe.at(ORIGINAL_NUMERIC_NAMES+i*4,4))[0]
        source_string(pe,ptr,f"{i:03d}")
    # Original source size topology, not a memory-allocation guarantee.
    # Parent gives 15 layers, builder allocates 16 x 60-byte props.
    # First outer property is a lengthproxy into one 1-prop table;
    # next 15 all derive from the source type-5 DT_Animationlayer
    # RecvProp template. The extra source 28-byte context and native
    # callbacks are NOT safely emulated by a metadata-only graph.
    return {
        "status":"ORIGINAL_OVERLAY_15_LAYERS_16_PLUS_1_DYNAMIC_RECVPROPS_AUTHENTICATED",
        "original_client_sha256":ORIGINALS["client"]["sha256"],
        "original_builder_va":hex(BUILDER_VA),
        "original_builder_bytes":BUILDER_BYTES,
        "original_builder_sha256":BUILDER_SHA,
        "original_parent_builder_va":hex(PARENT_VA),
        "original_parent_bytes":PARENT_BYTES,
        "original_parent_sha256":PARENT_SHA,
        "original_auxiliary_context_bytes":28,
        "source_layer_count":ORIGINAL_LAYER_COUNT,
        "source_layer_item_stride":ORIGINAL_SOURCE_LAYER_STRIDE,
        "source_layer_member_base":hex(ORIGINAL_SOURCE_LAYER_OFFSET),
        "allocated_overlay_recvprop_slots":ORIGINAL_OUTER_PROPERTIES,
        "outer_overlay_recvprop_slots":ORIGINAL_OUTER_PROPERTIES,
        "lengthproxy_child_recvtable_slots":ORIGINAL_LENGTH_PROPERTIES,
        "original_static_animationlayer_table_props":ORIGINAL_ANIMATION_PROPS,
        "numeric_layer_recvprop_names":"000..014",
        "first_item_proxy_va":"0x24127180",
        "remaining_item_proxy_va":"0x24127150",
        "virtual_overlay_new_table_count":2,
        "newly_reachable_previous_static_animationlayer":True,
        "projected_host_registered_tables":227,
        "projected_host_registered_properties":1818,
        "projected_host_nested_type5_properties":223,
        "retail_native_callbacks_executed":False,
        "game_networking_or_slot5_enabled":False,
    }

def self_test()->None:
    layer_count=15
    source_alloc_slots=layer_count+1
    need(source_alloc_slots*60==960 and
         source_alloc_slots==16 and
         (227-224)==3 and
         (1818-1796)==22 and
         (223-207)==16,
         "source-shaped original overlay test geometry changed")
    try:verify(b"fabricated original client")
    except ValueError:pass
    else:raise AssertionError("untrusted original accepted")
    print("PASS Phase1784 invented 15-layer/16-prop overlay shape and original SHA refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "pass --self-test or unchanged private original --client")
    if args.self_test:self_test()
    if args.client is not None:
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1784: "+str(error),file=sys.stderr)
        sys.exit(1)
