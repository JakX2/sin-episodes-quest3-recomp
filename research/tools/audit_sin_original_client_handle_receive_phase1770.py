#!/usr/bin/env python3
"""Phase1770 original 2006 PE32 CBaseEntity three EHANDLE-like receive leaves.

--client needs the complete unchanged privately held client.dll.
Public GitHub Actions uses only --self-test synthetic SHA/E8 mutations.
Do not commit or distribute original commercial binary bytes.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_collision_change_phase1761 import (
    CLIENT_SHA, PE32, need, sha_ok,
)
SOURCE=(
 (0x241A8DB0,49,"a67004960a3f69d9cfbf0662c7a7f2cc5016d0f14d8f277fbd748507314a8067","shared owner/effect handle CDECL"),
 (0x241A8DF0,49,"a67004960a3f69d9cfbf0662c7a7f2cc5016d0f14d8f277fbd748507314a8067","moveparent handle CDECL"),
 (0x241A8C90,40,"e0afed5c7efeb9c3139d4c8b8dc2b59d95407082c545ab2e785abfd52fa71f8b","EHANDLE-specific RecvProp builder"),
 (0x240C7350,748,"3422ebadf8c9067163adcb12cc46c4fa89e4c494105582beb9c0e8a1384c17d0","24-slot DT_BaseEntity source builder"),
 (0x24126DF0,146,"c292491b77e181d88ab5c65d6c49667f99cbd9fcf82a6be39d62f1af23e7c4b5","Int RecvProp constructor"),
)
# Complete original push sequences at source builder sites:
# proxy VA, extra flags or zero, field offset, original name VA,
# source 60-byte BaseEntity RecvProp address. EHANDLE has 5 pushes,
# moveparent uses 6 with signed width=4/flags=0.
CONSTRUCTORS=(
 (0x240C74DF,bytes.fromhex(
    "68b08d1a24" "6a04" "6864040000" "68bc8d2824" "68b87f3324"),
  0x240C74F5,0x241A8C90),
 (0x240C74FD,bytes.fromhex(
    "68b08d1a24" "6a04" "6868040000" "6858902824" "68f47f3324"),
  0x240C7513,0x241A8C90),
 (0x240C7518,bytes.fromhex(
    "68f08d1a24" "6a00" "6a04" "6860010000" "68f0db2724" "6830803324"),
  0x240C7530,0x24126DF0),
)
HANDLE_BYTES=bytes.fromhex(
    "8b442404"
    "817804ffff1f00"    # compare received integer with 0x1FFFFF
    "750b"
    "8b44240c"
    "c700ffffffff"      # pOut = 0xFFFFFFFF on source invalid
    "c3"
    "8b4004"            # raw DWORD from NativeProxyData.value.integer
    "8b54240c"          # pOut
    "8bc8"              # ECX=raw
    "c1f90b"            # SAR ECX, 11
    "c1e10c"            # SHL ECX, 12
    "25ff070000"        # AND EAX,0x7FF
    "0bc8"              # OR ECX,EAX
    "890a"              # MOV [EDX],ECX
    "c3"
)
def source_e8(pe:PE32,callsite:int)->int:
    b=pe.read(callsite,5)
    need(b[0]==0xE8,"missing source E8 at "+hex(callsite))
    offset,=struct.unpack_from("<i",b,1)
    return callsite+5+offset
def verify_original(data:bytes)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"owner-original client SHA mismatch")
    pe=PE32(data)
    need(pe.base==0x24000000,"2006 original PE32 base drift")
    for va,n,sha,label in SOURCE:
        need(sha_ok(pe.read(va,n),n,sha),"source code fingerprint changed: "+label)
    need(len(HANDLE_BYTES)==49,"source handle complete wrapper size drift")
    need(pe.read(0x241A8DB0,49)==HANDLE_BYTES and
         pe.read(0x241A8DF0,49)==HANDLE_BYTES,
         "two original EHANDLE source converters byte equality changed")
    for start,raw,call,target in CONSTRUCTORS:
        need(pe.read(start,len(raw))==raw,
             "source DT_BaseEntity field callback/width/offset/name drift: "+hex(start))
        need(source_e8(pe,call)==target,
             "source RecvProp constructor E8 drift: "+hex(call))
    need(source_e8(pe,0x241A8CAC)==0x24126DF0,
         "source EHANDLE helper inner RecvPropInt call target drift")
    print("PASS Phase1770 private original: two byte-identical 49B x86 "
          "owner/effect and moveparent CDECL EHANDLE adapters, 40B "
          "special constructor, 748B BaseEntity builder, three "
          "source fields at +0x464/+0x468/+0x160, 4 E8 destinations; "
          "0x1FFFFF invalid maps 0xFFFFFFFF, 11-bit index and "
          "12-bit serial host packing; retail decoder BLOCKED")
def self_test()->None:
    need(len(SOURCE)==5 and len(CONSTRUCTORS)==3 and
         len(HANDLE_BYTES)==49,"source manifest count drift")
    for _,n,sha,label in SOURCE:
        need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
             "synthetic bad fingerprint accepted: "+label)
    for start,raw,call,target in CONSTRUCTORS:
        need(start+len(raw)==call,"source push site geometry changed")
        rel=b"\xE8"+struct.pack("<i",target-call-5)
        need(call+5+struct.unpack_from("<i",rel,1)[0]==target,
             "synthetic E8 drift")
    print("PASS Phase1770 original-free 2x49B SHA mutation and three source callback constructor checks")
def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.client is not None or args.self_test,"provide --self-test or --client")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1770: "+str(error),file=sys.stderr)
        sys.exit(1)
