#!/usr/bin/env python3
"""Authenticate original 2006 PE32 40B CWorld ClientClass creator ABI.

Complete original 40B ClientClass constructor/creator 0x240FC920:
loads singleton global, calls CWorld vtable+0x94 with two stack args
through 44B wrapper 0x240FCB10, returns singleton+8 networkable.

Source wrapper clears singleton+0x480, calls twin 11B global-zero leaves,
and calls engine-backed complete 75B 0x240C8FE0 initializer. The new
native host fixture validates 32-bit CDECL->thiscall RET8 routing and
its partial source-visible writes; the original engine services are NOT
executed and the test-only gate cannot certify retail game startup.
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
from audit_sin_original_client_renderable_growth_phase1752 import (
    verify_original as verify_original_growth
)
SOURCE_CREATOR_VA=0x240FC920
SOURCE_CREATOR_BYTES=40
SOURCE_CREATOR_SHA="8b06decbe2712135eef0780b69446b5147fbf52c618fa78e7c46aa3fcffde274"
SOURCE_WRAPPER_VA=0x240FCB10
SOURCE_WRAPPER_BYTES=44
SOURCE_WRAPPER_SHA="305044e8173fc81a50952318532ec1a5638e4c956dc056285e048ef92448b35d"
SOURCE_SHARED_INIT_VA=0x240C8FE0
SOURCE_SHARED_INIT_BYTES=75
SOURCE_SHARED_INIT_SHA="fc701a745f638b46ebb9bacae97369d2a46545dd9bef4351e500ecc8d20bbe92"
SOURCE_SECONDARY_GETTER_VA=0x24054EC0
SOURCE_CWORLD_PRIMARY_VTABLE=0x2429632C
SOURCE_SINGLETON_GLOBAL_VA=0x2433F3F4
SOURCE_NETWORK_VIRTUAL_OFFSET=0x94
SOURCE_NETWORKABLE_RETURN_OFFSET=8

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged 2006 PE32 original client.dll SHA changed")
    verify_original_growth(original)
    base,code=executable_text(original)
    for va,n,sha in ((SOURCE_CREATOR_VA,SOURCE_CREATOR_BYTES,SOURCE_CREATOR_SHA),
                     (SOURCE_WRAPPER_VA,SOURCE_WRAPPER_BYTES,SOURCE_WRAPPER_SHA),
                     (SOURCE_SHARED_INIT_VA,SOURCE_SHARED_INIT_BYTES,SOURCE_SHARED_INIT_SHA)):
        need(sha_ok(read(base,code,va,n),n,sha),
             f"whole source world creator/wrapper/network SHA drift {va:#x}")
        need(read(base,code,va+n,4)==b"\xcc"*4,
             f"source world creator/wrapper/network INT3 boundary drift {va:#x}")
    rd_base,rd,_,_=pe_section(original,".rdata")
    at=SOURCE_CWORLD_PRIMARY_VTABLE+SOURCE_NETWORK_VIRTUAL_OFFSET-rd_base
    need(0<=at<=len(rd)-4 and
         struct.unpack_from("<I",rd,at)[0]==SOURCE_WRAPPER_VA,
         "original primary CWorld network virtual+0x94 route changed")
    creator=read(base,code,SOURCE_CREATOR_VA,SOURCE_CREATOR_BYTES)
    wrapper=read(base,code,SOURCE_WRAPPER_VA,SOURCE_WRAPPER_BYTES)
    init=read(base,code,SOURCE_SHARED_INIT_VA,SOURCE_SHARED_INIT_BYTES)
    need(bytes.fromhex("8b0df4f33324") in creator and
         bytes.fromhex("ff9094000000") in creator and
         bytes.fromhex("83c008c3") in creator and
         creator[-1:]==b"\xc3",
         "source ClientClass singleton, virtual+0x94, owner+8 and CDECL RET drift")
    need(bytes.fromhex("c7868004000000000000") in wrapper and
         bytes.fromhex("8b44240c8b4c240850518bce") in wrapper and
         wrapper[-3:]==b"\xc2\x08\x00",
         "source world+0x480 field reset, two-arg forwarding and thiscall RET8 changed")
    expected_e8(base,code,0x240FCB1D,0x24085750)
    expected_e8(base,code,0x240FCB22,0x24129480)
    expected_e8(base,code,0x240FCB33,SOURCE_SHARED_INIT_VA)
    need(bytes.fromhex("ff12") in init and
         bytes.fromhex("ff5244") in init and
         bytes.fromhex("897e50") in init and
         init[-3:]==b"\xc2\x08\x00",
         "original shared 75B network init engine and property path drift")
    print("PASS Phase1753 unchanged original 2006 PE32: complete 40B "
          "ClientClass CDECL creator, 44B CWorld+0x94 native RET8 "
          "wrapper, true singleton global, owner+8 return, "
          "owner+0x480 reset, twin 11B zero helpers and exact "
          "E8 entry to complete 75B engine network initializer; "
          "host native ClientClass fixture only, retail engine BLOCKED")

def self_test()->None:
    need(SOURCE_NETWORK_VIRTUAL_OFFSET==0x94 and
         SOURCE_NETWORKABLE_RETURN_OFFSET==8 and
         len(SOURCE_CREATOR_SHA)==len(SOURCE_WRAPPER_SHA)==64,
         "source network creator metadata mismatch")
    for n,sha in ((SOURCE_CREATOR_BYTES,SOURCE_CREATOR_SHA),
                 (SOURCE_WRAPPER_BYTES,SOURCE_WRAPPER_SHA),
                 (SOURCE_SHARED_INIT_BYTES,SOURCE_SHARED_INIT_SHA)):
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated source CWorld creator fingerprint incorrectly accepted")
    print("PASS Phase1753 original-free creator 40B, wrapper 44B and "
          "engine 75B source SHA mutation refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path,
                   help="owner-private unchanged 2006 PE32 client.dll")
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=="__main__":
    try:main()
    except (OSError,ValueError) as exc:
        print(f"FAIL Phase1753: {exc}",file=sys.stderr)
        sys.exit(1)
