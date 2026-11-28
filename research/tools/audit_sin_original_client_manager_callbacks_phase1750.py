#!/usr/bin/env python3
"""Authenticate original 2006 PE32 CClientEntityList callbacks and CWorld leaves.

This phase corrects a material ABI distinction: source parent vtable
0x242973B8 slots 0/1 route to OnAddEntity/OnRemoveEntity. They are NOT
CBaseEntityList::AddEntityAtSlot/RemoveEntityAtSlot. Those base methods
call these manager callbacks after source SetRefEHandle.

OnAdd/OnRemove include an original dynamic renderable-index allocator at
manager+0x18028. The fixture records only a synthetic one-object 16-bit
index in original mirror fields; it does not claim source allocator state.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok
)
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_world_getters_phase1749 import (
    verify_original as verify_world_getters
)
MANAGER_VTABLE=0x242973B8
MANAGER_ON_ADD=0x241089D0
MANAGER_ON_ADD_N=157
MANAGER_ON_ADD_SHA="4c3874fcb23e149e035f7b7c853ae45b2c89c4cb5f9c64d7dc95ba4debfddd4e"
MANAGER_ON_REMOVE=0x24108A70
MANAGER_ON_REMOVE_N=161
MANAGER_ON_REMOVE_SHA="0d6734b30784e88c1e0aee96c4eef76cae0aa221f95086a62838bd37743996f0"
BASE_ADD=0x24127F50
BASE_REMOVE=0x24127FC0
PVS_ON_ADD=0x24108880
PVS_ON_REMOVE=0x24108910
DYNAMIC_RENDERABLE_LINK=0x24108680
DYNAMIC_RENDERABLE_UNLINK=0x24106C20
RECOMPUTE_HIGHWATER=0x24105B20
SECONDARY_VTABLE=0x242962C4
PRIMARY_VTABLE=0x2429632C
LEAVES=(
    (SECONDARY_VTABLE+0x14,0x240C49C0,3,
     "01cb47d078b4841b8408ec4fe278efa83115c6f6e101972987507d2b2b57dcf0",
     "32c0c3"),
    (SECONDARY_VTABLE+0x48,0x240C4890,3,
     "4bc724f3b1d0caf4fe369c18cba3102e6c4ea057f63fe1587e3973134a7f755e",
     "33c0c3"),
    (PRIMARY_VTABLE+0xC4,0x240C5AF0,3,
     "4bc724f3b1d0caf4fe369c18cba3102e6c4ea057f63fe1587e3973134a7f755e",
     "33c0c3"),
)

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged 2006 PE32 client.dll whole SHA changed")
    verify_world_getters(original)
    base,code=executable_text(original)
    rd_base,rd,_,_=pe_section(original,".rdata")
    def source_vtable_word(va:int)->int:
        at=va-rd_base
        need(0<=at<=len(rd)-4,
             f"original native vtable entry not in .rdata {va:#x}")
        return struct.unpack_from("<I",rd,at)[0]
    for slot,va in ((0,MANAGER_ON_ADD),(4,MANAGER_ON_REMOVE)):
        need(source_vtable_word(MANAGER_VTABLE+slot)==va,
             f"source manager is NOT the base AddAtSlot/RemoveAtSlot at {slot:#x}")
        need(va not in (BASE_ADD,BASE_REMOVE),"base and manager entrypoint conflated")
    add=read(base,code,MANAGER_ON_ADD,MANAGER_ON_ADD_N)
    rem=read(base,code,MANAGER_ON_REMOVE,MANAGER_ON_REMOVE_N)
    need(sha_ok(add,MANAGER_ON_ADD_N,MANAGER_ON_ADD_SHA) and
         sha_ok(rem,MANAGER_ON_REMOVE_N,MANAGER_ON_REMOVE_SHA) and
         add[-3:]==rem[-3:]==b"\xc2\x08\x00",
         "complete 157B/161B source OnAdd/OnRemove RET8 SHA mismatch")
    # Callsite source order: first networkable+0x10 cache and count,
    # then PVS helper, renderable getter+0x1C, dynamic handle alloc,
    # 16-bit mirror handle write, renderable flags+0xC4.
    expected_e8(base,code,0x24108A13,PVS_ON_ADD)
    expected_e8(base,code,0x24108A34,DYNAMIC_RENDERABLE_LINK)
    expected_e8(base,code,0x24108AA3,RECOMPUTE_HIGHWATER)
    expected_e8(base,code,0x24108AAF,PVS_ON_REMOVE)
    expected_e8(base,code,0x24108AEF,DYNAMIC_RENDERABLE_UNLINK)
    need(bytes.fromhex("ff5010") in add and
         bytes.fromhex("ff521c") in add and
         bytes.fromhex("ff92c4000000") in add and
         bytes.fromhex("ff501c") in rem and
         bytes.fromhex("ff92c4000000") in rem and
         bytes.fromhex("663dffff") in rem and
         bytes.fromhex("6689bcfe2c000100") not in add,
         "source manager virtual routing, renderable flags, or sentinel drift")
    need(bytes.fromhex("668984fe2c000100") in add and
         bytes.fromhex("66c784fe2c000100ffff") in add and
         bytes.fromhex("66c703ffff") in rem and
         bytes.fromhex("8186") not in add[:8],
         "source 16-bit render index and invalid sentinel field writing drift")
    # OnRemove source high-water scan runs while CBaseEntityList's raw
    # slot still contains the entity. The 48B rescan at 0x24105B20
    # itself checks source raw pointers for nonzero before returning.
    highwater=read(base,code,RECOMPUTE_HIGHWATER,48)
    need(sha_ok(highwater,48,
         "c0ca3b059853bb32b91236c0dcdecc0f47d98f1a7157657368071418c704d29a") and
         bytes.fromhex("833a00") in highwater,
         "source 48B highwater scan uses raw pointer state")
    for slot,va,n,sha,expected in LEAVES:
        leaf=read(base,code,va,n)
        need(sha_ok(leaf,n,sha) and leaf==bytes.fromhex(expected) and
             read(base,code,va+n,16-n)==b"\xcc"*(16-n),
             f"source original zero-return virtual method changed {va:#x}")
        need(source_vtable_word(slot)==va,
             f"original source world secondary/primary zero-return slot drift {slot:#x}")
    need(b"\xff\x50\x14" in read(base,code,PVS_ON_ADD,132) and
         b"\xff\x52\x48" in read(base,code,PVS_ON_ADD,132) and
         b"\xff\x50\x14" in read(base,code,PVS_ON_REMOVE,190) and
         b"\xff\x52\x48" in read(base,code,PVS_ON_REMOVE,190),
         "original source PVS helper indirect slots+14/+48 changed")
    print("PASS Phase1750 original 2006 PE32 SHA: genuine manager primary "
          "vtable OnAddEntity+0/OnRemoveEntity+4 (NOT base insertion), "
          "complete 157B/161B callbacks, native +0x10 networkable, "
          "+0x1C renderable, three 3B zero-result CWorld PVS/flag "
          "virtuals, dynamic render allocator 16-bit mirror index "
          "and FFFF reset, highwater rescan before source base raw unlink; "
          "real render allocator/engine manager BLOCKED")

def self_test()->None:
    need(MANAGER_ON_ADD!=BASE_ADD and MANAGER_ON_REMOVE!=BASE_REMOVE,
         "manager/base separation lost")
    for n,sha in ((MANAGER_ON_ADD_N,MANAGER_ON_ADD_SHA),
                 (MANAGER_ON_REMOVE_N,MANAGER_ON_REMOVE_SHA)):
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated source manager incorrectly accepted")
    for _,_,n,sha,_ in LEAVES:
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated source world PVS/flags leaf accepted")
    print("PASS Phase1750 original-free manager/base distinction and zero-leaf SHA refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path,
                   help="private unchanged original 2006 PE32 client.dll")
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print(f"FAIL Phase1750: {exc}",file=sys.stderr)
        sys.exit(1)
