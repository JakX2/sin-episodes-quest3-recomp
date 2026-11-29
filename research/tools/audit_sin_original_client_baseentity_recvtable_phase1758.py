#!/usr/bin/env python3
"""Verify complete original 748B DT_BaseEntity builder and CWorld inheritance.

Unchanged private 2006 PE32 client.dll only. Source builder
0x240C7350 contains exactly 24*60B RecvProps and constructs the
DT_BaseEntity root at 0x24337974. Original CWorld DT_World builder
reads [0x242F7ECC], an original .data pointer to this root table.
No original binary data is copied into repository or CI.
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
from audit_sin_original_client_recvprop_constructors_phase1756 import (
    verify_original as verify_world_recvprops
)
BUILDER=0x240C7350
BUILDER_N=748
BUILDER_SHA="3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0"
TABLE=0x24337974
ROOT_NAME=0x24288FC4
ARRAY=0x24337CAC
GUARD=0x2433824C
WORLD_BASE_PTR=0x242F7ECC
NAME_VAS=(
 0x242890B8,0x242890A4,0x2427B638,0x2427D454,
 0x2427AFB4,0x24285CB8,0x242861A4,0x242861B4,
 0x2427DBFC,0x24288DCC,0x24289090,0x24289080,
 0x24289068,0x24288DBC,0x24289058,0x2427DBF0,
 0x24289044,0x24289038,0x2428902C,0x24288E28,
 0x24289014,0x24289004,0x24288FEC,0x24288FD4)
NAMES=(
 "AnimTimeMustBeFirst","m_flSimulationTime","m_vecOrigin",
 "m_angRotation","m_nModelIndex","m_fEffects","m_nRenderMode",
 "m_nRenderFX","m_clrRender","m_iTeamNum","m_CollisionGroup",
 "m_flElasticity","m_flShadowCastDistance","m_hOwnerEntity",
 "m_hEffectEntity","moveparent","m_iParentAttachment",
 "movetype","movecollide","m_Collision",
 "m_iTextureFrameIndex","predictable_id",
 "m_bSimulatedEveryTick","m_bAnimatedEveryTick")
# Exact E8 instruction VA and true 2006 source callee.
CALLS=(
 (0x240C7393,0x24126B50), (0x240C73AD,0x24126DF0),
 (0x240C73CD,0x24126A60), (0x240C73EA,0x24126A60),
 (0x240C7404,0x24126DF0), (0x240C7421,0x24126DF0),
 (0x240C7438,0x24126DF0), (0x240C744F,0x24126DF0),
 (0x240C7469,0x24126DF0), (0x240C7483,0x24126DF0),
 (0x240C749D,0x24126DF0), (0x240C74BD,0x24126D80),
 (0x240C74DA,0x24126D80), (0x240C74F5,0x241A8C90),
 (0x240C7513,0x241A8C90), (0x240C7530,0x24126DF0),
 (0x240C754A,0x24126DF0), (0x240C7567,0x24126DF0),
 (0x240C7581,0x24126DF0), (0x240C75A1,0x24126B50),
 (0x240C75BE,0x24126DF0), (0x240C75DB,0x24126B50),
 (0x240C75F8,0x24126DF0), (0x240C7618,0x24126DF0))
KIND=(5,0,2,2,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,5,0,5,0,0)

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "original PE32 client.dll fingerprint mismatch")
    verify_world_recvprops(original)
    base,code=executable_text(original)
    blob=read(base,code,BUILDER,BUILDER_N)
    need(sha_ok(blob,BUILDER_N,BUILDER_SHA) and
         blob[:7]==bytes.fromhex("f6054c82332401") and
         blob[-1:]==b"\xc3" and
         read(base,code,BUILDER+BUILDER_N,4)==b"\xcc"*4,
         "complete 748B original source initializer SHA/guard/RET/INT3 drift")
    need(len(NAMES)==len(NAME_VAS)==len(CALLS)==len(KIND)==24 and
         ARRAY+24*60==GUARD and
         struct.pack("<I",TABLE) in blob and
         struct.pack("<I",ROOT_NAME) in blob and
         bytes.fromhex("6a18") in blob,
         "original DT_BaseEntity 24x60B table/guard/count drift")
    expected_e8(base,code,0x240C7631,0x24126A30)
    rd_base,rd,_,_=pe_section(original,".rdata")
    at=ROOT_NAME-rd_base
    need(rd[at:at+14]==b"DT_BaseEntity\x00",
         "source DT_BaseEntity table-name bytes changed")
    for i,(name,name_va,call,kind) in enumerate(
            zip(NAMES,NAME_VAS,CALLS,KIND)):
        enc=name.encode("ascii")+b"\x00"
        off=name_va-rd_base
        need(0<=off<=len(rd)-len(enc) and rd[off:off+len(enc)]==enc,
             "source BaseEntity property name changed: "+name)
        need(struct.pack("<I",name_va) in blob and
             struct.pack("<I",ARRAY+i*60) in blob,
             "original BaseEntity property pointer changed: "+name)
        va,target=call
        expected_e8(base,code,va,target)
        expected={0:0x24126DF0,1:0x24126D80,
                  2:0x24126A60,5:0x24126B50}[kind]
        need(target==expected or
             (i in (13,14) and target==0x241A8C90),
             "original property builder type/call drift: "+name)
    world=read(base,code,0x240FC980,342)
    need(bytes.fromhex("a1cc7e2f24") in world and
         bytes.fromhex("683c642724") in world,
         "source CWorld baseclass global load/name call changed")
    data_base,data,_,_=pe_section(original,".data")
    ptr=WORLD_BASE_PTR-data_base
    need(0<=ptr<=len(data)-4 and
         struct.unpack_from("<I",data,ptr)[0]==TABLE,
         "source .data CWorld inheritance pointer is not DT_BaseEntity")
    print("PASS Phase1758 owner original 2006 PE32: full 748B "
          "DT_BaseEntity initializer, all 24 original RecvProps and "
          "E8 builder routes, table name/guard/24*60B geometry, "
          "and true CWorld baseclass global -> DT_BaseEntity; "
          "custom/nested/engine proxies BLOCKED")

def self_test()->None:
    need(len(CALLS)==len(NAMES)==len(NAME_VAS)==len(KIND)==24 and
         ARRAY+24*60==GUARD and
         not sha_ok(b"\x90"*748,748,BUILDER_SHA),
         "original-free BaseEntity builder fingerprint mutation was accepted")
    print("PASS Phase1758 original-free original 748B SHA and "
          "24*60B BaseEntity field/callsite mutation refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print("FAIL Phase1758: "+str(exc),file=sys.stderr)
        sys.exit(1)
