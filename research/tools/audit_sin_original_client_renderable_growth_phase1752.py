#!/usr/bin/env python3
"""Authenticate original 2006 PE32 116B render-node array grow routine.

Owner-private unchanged original client.dll SHA-pinned. Neither original
commercial DLL bytes nor any executable source are committed; the
native Win32 source fixture uses C++ host new(nothrow) instead of the
source CRT malloc 0x2416F8F0 / realloc 0x2416F960, and refuses index
overflow beyond 0xFFFE (FFFF remains invalid).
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
from audit_sin_original_client_renderable_list_phase1751 import (
    verify_original as verify_source_list
)
SOURCE_GROW_VA=0x24106010
SOURCE_GROW_N=116
SOURCE_GROW_SHA="4b28687cce6676118984f4bb2c61efedb173f6e8093cd355181020e5e8c9c160"
SOURCE_RENDER_ALLOC=0x24106570
SOURCE_MALLOC=0x2416F8F0
SOURCE_REALLOC=0x2416F960

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "whole original private 2006 PE32 client.dll SHA changed")
    verify_source_list(original)
    base,code=executable_text(original)
    b=read(base,code,SOURCE_GROW_VA,SOURCE_GROW_N)
    need(sha_ok(b,SOURCE_GROW_N,SOURCE_GROW_SHA) and
         b[:4]==bytes.fromhex("568bf18b") and
         b[-3:]==bytes.fromhex("c20400") and
         read(base,code,SOURCE_GROW_VA+SOURCE_GROW_N,12)==b"\xcc"*12,
         "complete 116B source render allocator growth SHA/boundary drift")
    need(bytes.fromhex("8b4e0883f9ff") in b and
         bytes.fromhex("c7460404000000") in b and
         bytes.fromhex("03c0") in b and
         bytes.fromhex("03c1") in b and
         bytes.fromhex("03c903c903c9") in b and
         bytes.fromhex("894604") in b,
         "source growSize == -1, capacity=4, 2x/step or x8-node geometry drift")
    expected_e8(base,code,SOURCE_GROW_VA+0x4E,SOURCE_REALLOC)
    expected_e8(base,code,SOURCE_GROW_VA+0x66,SOURCE_MALLOC)
    expected_e8(base,code,SOURCE_RENDER_ALLOC+0x1A,SOURCE_GROW_VA)
    need(bytes.fromhex("8b460485c0") in b and
         bytes.fromhex("8b4e04") in b and
         bytes.fromhex("8b5604") in b,
         "source initial allocation vs realloc branch/capacity drift")
    print("PASS Phase1752 unchanged original 2006 PE32 whole SHA, full "
          "116B CUtlLinkedList source 8B-node growth 0x24106010, "
          "growSize -1 refusal, four-node seed, doubling/add-step "
          "capacity policy, exact E8 native CRT malloc/realloc and "
          "154B render index caller; host allocator substitutes "
          "C++ safe allocations, retail engine memory BLOCKED")

def self_test()->None:
    need(SOURCE_GROW_N==116 and len(SOURCE_GROW_SHA)==64 and
         not sha_ok(b"\x90"*SOURCE_GROW_N,
                    SOURCE_GROW_N,SOURCE_GROW_SHA),
         "fabricated native source allocator growth accepted")
    print("PASS Phase1752 original-free 116B growth source SHA mutation refusal")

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
        print(f"FAIL Phase1752: {exc}",file=sys.stderr)
        sys.exit(1)
