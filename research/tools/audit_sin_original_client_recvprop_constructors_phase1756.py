#!/usr/bin/env python3
"""SHA-pinned source 2006 PE32 CWorld 60B typed RecvProp builders/proxies.

The original 342B DT_World static initializer uses COMPLETE source:
  Vec3  0x24126A60 109B; DataTable 0x24126B50 113B;
  float 0x24126D80 106B; int 0x24126DF0 146B.
The native source function pointers for RecvProxy_FloatToFloat,
RecvProxy_VectorToVector, RecvProxy_Int32ToInt8 are complete
14B, 26B, 14B respectively. All use CDECL (pRecvProxyData,
pStruct,pOut), not virtual calls. The Source property declaration
order and names/offsets are authenticated by the Phase1755 audit.

The Phase1756 Win32 fixture RECONSTRUCTS their 15-DWORD / 60B
RecvProp layout, local typed proxy copy behavior and 20B RecvTable
geometry. It explicitly does NOT implement a real datatable
baseclass pointer, live receive decoder, runtime network registration,
or retail Source engine. Host fixture RecvTable is NEVER published
through the phase1754 ClientClass.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok
)
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_world_recvtable_metadata_phase1755 import (
    INIT_VA, INIT_N, SOURCE_BUILD_CALLS, verify_original as verify_metadata,
)
METHODS=(
    ("vector",0x24126A60,109,
     "e6ee428be652459bcc73755ac4c161f211ffa81dc203055f39c10678e3a2eb4a",
     0x02),
    ("datatable",0x24126B50,113,
     "dfac126f022ba2ac878f7d708e52d341477fb4f251cce7b919266837afb5355f",
     0x05),
    ("float",0x24126D80,106,
     "bd1fa7c7ccdc0a278ee0ad889437803cc195d10aa2bd53040b5b66f5f8b97257",
     0x01),
    ("int",0x24126DF0,146,
     "c292491b77e181d88ab5c65d6c49667f99cbd9fcf82a6be39d62f1af23e7c4b5",
     0x00),
)
PROXIES=(
    ("FloatToFloat",0x24126C40,14,
     "4c10fc0974c78557d955abfeaa3ce9ffdcec438069cd51b103595d7cdc569d81",
     "8b4424048b48048b54240c890ac3"),
    ("VectorToVector",0x24126C50,26,
     "da6843b9ae645f72bcba8cd99e4ddd566ad840ddc6856e598fcd5b1b1e763768",
     "8b4424048b50048b4c240c89118b50088951048b400c894108c3"),
    ("Int32ToInt8",0x24126C70,14,
     "a72672d7f606259b258d1d90e5d914ddcd6375fca84ae77714c2df93a4b8be91",
     "8b4424048a48048b54240c880ac3"),
)
EXPECTED_BUILDER_TARGETS=(
    0x24126B50,0x24126D80,0x24126A60,0x24126A60,
    0x24126DF0,0x24126D80,0x24126D80,0x24126D80,
    0x24126D80,
)

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged 2006 original PE32 client.dll whole SHA changed")
    verify_metadata(original)
    base,code=executable_text(original)
    for name,va,n,sha,typ in METHODS:
        blob=read(base,code,va,n)
        need(sha_ok(blob,n,sha) and
             blob[-1:]==b"\xc3" and
             b"\xf3\xa5" in blob and
             bytes.fromhex("b90f000000") in blob,
             f"complete {n}B source typed {name} 60B builder drift")
        need(read(base,code,va+n,2)==b"\xcc"*2,
             f"original {name} RecvProp helper INT3 boundary drift")
        if typ in (0x02,0x05):
            need(bytes((0xC7,0x44,0x24,0x0C,typ,0,0,0)) in blob,
                 f"source typed {name} DPT_{typ} tag changed")
        if typ==0x01:
            need(bytes.fromhex("b901000000") in blob,
                 "source float DPT=1 changed")
        if typ==0x00:
            need(bytes.fromhex("b8806c1224") in blob and
                 bytes.fromhex("b8906c1224") in blob and
                 bytes.fromhex("b8706c1224") in blob,
                 "source no-proxy int8/int16/int32 default selection changed")
    for name,va,n,sha,expect_hex in PROXIES:
        blob=read(base,code,va,n)
        expected=bytes.fromhex(expect_hex)
        need(len(expected)==n and
             sha_ok(blob,n,sha) and blob==expected and
             blob[-1:]==b"\xc3",
             f"complete source {name} CDECL proxy bytes changed")
        # These complete byte-level leaf methods are RET0 because
        # standard CDECL passes three arguments cleaned by caller.
    need(len(SOURCE_BUILD_CALLS)==len(EXPECTED_BUILDER_TARGETS)==9,
         "original DT_World builder call count drift")
    for (call,original_target),expected_target in zip(
            SOURCE_BUILD_CALLS,EXPECTED_BUILDER_TARGETS):
        need(original_target==expected_target,
             f"RecvProp type helper misrouted by source at {call:#x}")
        expected_e8(base,code,call,expected_target)
    init=read(base,code,INIT_VA,INIT_N)
    need(bytes.fromhex("68506c1224") in init and
         init.count(bytes.fromhex("68406c1224"))==5 and
         bytes.fromhex("6a01") in init and
         bytes.fromhex("689c040000") in init,
         "original DT_World float/vector/int8 proxy routes or 1-byte flag drift")
    print("PASS Phase1756 owner original 2006 PE32: complete "
          "109B Vec3, 113B DataTable, 106B float and 146B int "
          "constructor bodies, 60B rep-movsd 15-DWORD copy and "
          "source DPT tags; full 14B float, 26B vector, 14B "
          "int8 CDECL proxy bodies and nine original static builder "
          "calls. Native fixture uses safe NULL baseclass and "
          "cannot publish retail RecvTable")

def self_test()->None:
    need(len(METHODS)==4 and len(PROXIES)==3 and
         len(EXPECTED_BUILDER_TARGETS)==9,
         "original RecvProp source geometry changed")
    for _,_,n,sha,_ in (*METHODS,*PROXIES):
        need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
             "fabricated source typed RecvProp or proxy was accepted")
    print("PASS Phase1756 original-free four 60B typed builders and "
          "three CDECL proxy source SHA mutation refusal")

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
        print(f"FAIL Phase1756: {exc}",file=sys.stderr)
        sys.exit(1)
