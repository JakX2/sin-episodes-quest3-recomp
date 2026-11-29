#!/usr/bin/env python3
"""Phase1761 exact 2006 PE32 four collision receive callbacks.

Owner-only --client authentication requires the original unchanged client.dll.
Public GitHub Actions uses only --self-test with synthetic mutations.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_nested_leaf_proxies_phase1760 import (
    CLIENT_SHA, PE32, need, sha_ok,
)
SOURCE=(
 (0x2411AF10,154,"9e50ff1b2fa2e49f0b6dec848690c02a8f53301be93cd6bacfac92a04751fdcf","specified vector"),
 (0x2411AFB0,74,"a4c43e6e9415e2c0060b6f89d81be588d0523f90c59986d674af976ab25ccc36","surround type"),
 (0x2411B000,84,"3ffe67c2b682de5b0b8db8107b6ba2ccfd3d3823e6544c2aaee6bb87db5defda","trigger bloat"),
 (0x2411AE30,94,"edb5454cdef3318ce87918a70355128f9ce88c0b2a7abe65727f13a67c0f7e5d","conditional invalidate helper"),
 (0x2411B360,288,"392f0aefedb8e439a24cb46a712a03e81a35318249be98a574cc2ee497eb7785","DT_CollisionProperty 8-field initializer"),
)
CALLS=(
 (0x2411AF7D,0x2411AE30),
 (0x2411AFD5,0x2411AE30),
 (0x2411B02F,0x2411AE30),
 (0x2411B40B,0x24126DF0),
 (0x2411B428,0x24126D80),
 (0x2411B442,0x24126A60),
 (0x2411B45C,0x24126A60),
)
FIELDS=(
 (0x2411AFB0,0x28,0x24298150),
 (0x2411B000,0x30,0x24297FE8),
 (0x2411AF10,0x34,0x24298130),
 (0x2411AF10,0x40,0x24298110),
)
def source_e8(pe:PE32,callsite:int)->int:
    b=pe.read(callsite,5)
    need(b[0]==0xE8,"missing E8 original relative call: "+hex(callsite))
    d,=struct.unpack_from("<i",b,1)
    return callsite+5+d
def verify_original(data:bytes)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"unchanged original client SHA mismatch")
    pe=PE32(data)
    need(pe.base==0x24000000,"original image base mismatch")
    for va,n,sha,label in SOURCE:
        need(sha_ok(pe.read(va,n),n,sha),"original fingerprint drift: "+label)
    for src,dst in CALLS:
        need(source_e8(pe,src)==dst,"original E8 target drift: "+hex(src))
    init=pe.read(0x2411B360,288)
    for proxy,offset,name in FIELDS:
        need(struct.pack("<I",proxy) in init and
             struct.pack("<I",name) in init and
             (bytes((0x6A,offset)) in init or
              b"\x68"+struct.pack("<I",offset) in init),
             "original callback/offset/name drift: "+hex(proxy))
    body=pe.read(0x2411AFB0,74)
    need(b"\x39\x01" in body and b"\x89\x01" in body and
         b"\x6a\x01\x6a\x28" in init,
         "source surround constructor size1 versus 32-bit callback write mismatch")
    for va in (0x2411AF10,0x2411AFB0,0x2411B000):
        body=pe.read(va,next(n for where,n,_,_ in SOURCE if where==va))
        need(b"\x81\x88\x40\x01\x00\x00\x00\x40\x01\x00" in body,
             "source entity dirty-bit mask drift: "+hex(va))
    print("PASS Phase1761 private original SHA: exact 154B vector, 74B "
          "surround-type, 84B trigger-bloat and 94B invalidate method, "
          "288B table builder, 7 E8 call targets, all original fields "
          "and owner+0x140 mask; retail collision services BLOCKED")
def self_test()->None:
    need(len(SOURCE)==5 and len(CALLS)==7 and len(FIELDS)==4,
         "source counts drift")
    for _,n,sha,label in SOURCE:
        need(len(sha)==64 and not sha_ok(b"\x90"*n,n,sha),
             "mutated source fingerprint accepted: "+label)
    for src,dst in CALLS:
        b=b"\xE8"+struct.pack("<i",dst-src-5)
        need(src+5+struct.unpack_from("<i",b,1)[0]==dst,
             "synthetic E8 drift")
    print("PASS Phase1761 original-free source SHA mutation refusal and 7 E8 checks")
def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.client is not None or args.self_test,
         "use --self-test or --client /private/client.dll")
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1761: "+str(error),file=sys.stderr)
        sys.exit(1)
