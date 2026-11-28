#!/usr/bin/env python3
"""Authenticate original 2006 PE32 8B renderable-list allocator ABI.

The original CClientEntityList manager+0x18028 owns a list with 8-byte
nodes (renderable ptr, prev WORD, next WORD), 16-bit list heads, free
head at +0x10 and highwater at +0x14. The fixed-capacity C++ host
model never executes the native grow/allocator 0x24106010 and cannot
be passed to the retail engine as a CBaseEntity renderable collection.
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
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_manager_callbacks_phase1750 import (
    verify_original as verify_source_manager
)
NATIVE_ALLOC_VA=0x24106570
NATIVE_ALLOC_N=154
NATIVE_ALLOC_SHA="3f972fba67fca64b208624a577230cec867af88128418bce19a6df633314097a"
NATIVE_APPEND_VA=0x24108680
NATIVE_APPEND_N=105
NATIVE_APPEND_SHA="e6e8903a2ca41cf82c90d08ec01862893525edbb459db00db9de2ee6f3b05175"
NATIVE_UNLINK_VA=0x24106C20
NATIVE_UNLINK_N=137
NATIVE_UNLINK_SHA="17cb2bddf5ae89c032798869d9063ba42412e9a018f176e38928409529a3e743"
NATIVE_GROW_VA=0x24106010
MANAGER_ON_ADD=0x241089D0
MANAGER_ON_REMOVE=0x24108A70
INVALID=0xFFFF

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "whole original private 2006 PE32 client.dll SHA changed")
    verify_source_manager(original)
    base,code=executable_text(original)
    for va,n,sha in ((NATIVE_ALLOC_VA,NATIVE_ALLOC_N,NATIVE_ALLOC_SHA),
                     (NATIVE_APPEND_VA,NATIVE_APPEND_N,NATIVE_APPEND_SHA),
                     (NATIVE_UNLINK_VA,NATIVE_UNLINK_N,NATIVE_UNLINK_SHA)):
        need(sha_ok(read(base,code,va,n),n,sha) and
             read(base,code,va+n,6)==b"\xcc"*6,
             f"whole source renderable linked-list helper SHA/INT3 drift {va:#x}")
    alloc=read(base,code,NATIVE_ALLOC_VA,NATIVE_ALLOC_N)
    append=read(base,code,NATIVE_APPEND_VA,NATIVE_APPEND_N)
    unlink=read(base,code,NATIVE_UNLINK_VA,NATIVE_UNLINK_N)
    # Source allocator checks WORD free head at +0x10 for FFFF;
    # if empty, uses highwater+0x14, grows memory at+4 via 0x24106010.
    # Otherwise pop next free index from each 8B node+6.
    need(bytes.fromhex("668b7e10") in alloc and
         bytes.fromhex("668b4cd006") in alloc and
         bytes.fromhex("66894e10") in alloc and
         bytes.fromhex("0fb74614") in alloc and
         bytes.fromhex("66894e14") in alloc and
         bytes.fromhex("66897c1004") in alloc and
         bytes.fromhex("66897c0806") in alloc,
         "original source 16-bit free-head/highwater and 8B node layout drift")
    expected_e8(base,code,0x2410658A,NATIVE_GROW_VA)
    expected_e8(base,code,0x24108686,NATIVE_ALLOC_VA)
    expected_e8(base,code,0x24108A2E,NATIVE_APPEND_VA)
    expected_e8(base,code,0x24108AEF,NATIVE_UNLINK_VA)
    # Native list append+0x0C/+0x0E head/tail and +0x12 count.
    need(bytes.fromhex("6689560e") in append and
         bytes.fromhex("66897e0e") in append and
         bytes.fromhex("6683461201") in append and
         bytes.fromhex("668944240c") not in append[:10],
         "source list head/tail/count linked-list append geometry drift")
    # 0x24106C20 unlink adjusts neighboring 8B node link WORDs;
    # caller 0x24108a70 then pushes freed index into +0x10 freeHead.
    rem=read(base,code,MANAGER_ON_REMOVE,161)
    need(bytes.fromhex("668b5610") in rem and
         bytes.fromhex("668954c106") in rem and
         bytes.fromhex("66897e10") in rem and
         bytes.fromhex("66c703ffff") in rem and
         bytes.fromhex("66834"[:4]) not in unlink[:2],
         "source render node freeHead push or 16-bit mirror FFFF drift")
    need(bytes.fromhex("66034112") not in unlink and
         bytes.fromhex("66814112ffff") in unlink and
         bytes.fromhex("c20400") in unlink[-3:],
         "source render node unlink decrements 16-bit count and RET4 drift")
    print("PASS Phase1751 owner original 2006 PE32: complete 154B "
          "16-bit free-list allocator, 105B 8B-node tail append and "
          "137B unlink; original call paths, +0x10 free head, +0x14 "
          "highwater, WORD prev+4/next+6, count+0x12, native "
          "manager mirror+4 WORD source handle + FFFF reset. "
          "Host list bounded; engine growth allocator BLOCKED")

def self_test()->None:
    need(INVALID==0xFFFF and
         NATIVE_ALLOC_VA!=NATIVE_APPEND_VA!=NATIVE_UNLINK_VA,
         "source render list metadata drift")
    for n,sha in ((NATIVE_ALLOC_N,NATIVE_ALLOC_SHA),
                 (NATIVE_APPEND_N,NATIVE_APPEND_SHA),
                 (NATIVE_UNLINK_N,NATIVE_UNLINK_SHA)):
        need(not sha_ok(b"\x90"*n,n,sha),
             "fabricated source render helper unexpectedly accepted")
    print("PASS Phase1751 original-free 8B render node/16-bit free-list source SHA mutation refusal")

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
        print(f"FAIL Phase1751: {exc}",file=sys.stderr)
        sys.exit(1)
