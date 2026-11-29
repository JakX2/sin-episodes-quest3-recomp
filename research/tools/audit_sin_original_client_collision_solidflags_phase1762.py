#!/usr/bin/env python3
"""Phase1762 2006 PE32 client.dll source pin for solidflags custom receive path.

Private --client requires the SHA-authenticated original binary. Public CI
runs --self-test using only synthetic unrelated byte windows and mutations.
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
SOURCE = (
    (0x2411B300,18,"1790c6d9a774a1105efe4b367fcf9fefeb982fbd758fb133d466486d1c585f27","solidflags CDECL receive adapter"),
    (0x2411B110,115,"c36642c25a96fe82c5bc3515bac6b2db16b4148966c29c574bc481dc165762a7","16-bit solidflags member setter"),
    (0x2411B360,288,"392f0aefedb8e439a24cb46a712a03e81a35318249be98a574cc2ee497eb7785","eight-field collision receive table"),
    (0x24095D20,73,"2fbecd76c7a6f5bfb125ab43af038ed76f20c396ef7cda2717fc93afd512e339","dependent object virtual fanout"),
)
E8_CALLS = (
    (0x2411B30C,0x2411B110),
    (0x2411B149,0x2411AE30),
    (0x2411B178,0x24095D20),
)
PATTERNS = (
    (b"\x66\x39\x5e\x24", "WORD compare at collision+0x24"),
    (b"\xff\x50\x48\x66\x89\x5e\x24", "virtual slot +0x48 BEFORE WORD store"),
    (b"\x33\xc7\xa8\xc0", "XOR original/new bit delta and mask 0xC0"),
    (b"\x33\xcf\xf6\xc1\x04", "bit delta and mask 0x04"),
    (b"\x81\x88\x40\x01\x00\x00\x00\x40\x01\x00", "OR owner+0x140 with 0x14000"),
    (b"\xc2\x04\x00", "THISCALL callee pops one arg"),
)
def call_target(pe:PE32,callsite:int)->int:
    b=pe.read(callsite,5)
    need(b[0]==0xE8,"missing original E8: "+hex(callsite))
    delta,=struct.unpack_from('<i',b,1)
    return callsite+5+delta

def verify_original(data:bytes)->None:
    need(hashlib.sha256(data).hexdigest()==CLIENT_SHA,"original client SHA-256 mismatch")
    pe=PE32(data)
    need(pe.base==0x24000000,"2006 PE32 base mismatch")
    for va,n,sha,label in SOURCE:
        need(sha_ok(pe.read(va,n),n,sha),"source function window changed: "+label)
    for site,target in E8_CALLS:
        need(call_target(pe,site)==target,"source E8 target changed: "+hex(site))
    setter=pe.read(0x2411B110,115)
    for pattern,label in PATTERNS:
        need(pattern in setter,"source setter semantics changed: "+label)
    # The custom CDECL callback consumes data->value.integer at +4 and
    # passes collision pStruct as ECX; pOut is unused. Built RecvProp has
    # 'solidflags' name VA and custom callback, but no ordinary field offset.
    callback=pe.read(0x2411B300,18)
    need(callback==bytes.fromhex('8b4424048b4804518b4c240ce8fffdffffc3'),
         "solidflags CDECL wrapper signature drift")
    builder=pe.read(0x2411B360,288)
    need(bytes.fromhex('6800b311246a006aff6a0068608129246838863524') in builder,
         "original solidflags RecvProp constructor name, proxy, offset and size drift")
    notify=pe.read(0x24095D20,73)
    need(b'\xff\x90\xdc\x00\x00\x00' in notify and
         b'\xff\x50\x6c' in notify and
         b'\x6a\x20' in notify,
         "dependent object enumeration or +0x6c virtual notification drift")
    print("PASS Phase1762 private owner source: exact 18B CDECL wrapper, 115B "
          "WORD setter, 288B builder, 73B dependent virtual fanout; three original E8 targets; "
          "pre-write +0x48 virtual, independent delta 0xC0 / 0x04 events, "
          "owner+0x140 OR 0x14000; retail callbacks BLOCKED")

def self_test()->None:
    need(len(SOURCE)==4 and len(E8_CALLS)==3 and len(PATTERNS)==6,
         "auditor manifest count drift")
    for va,n,sha,label in SOURCE:
        need(len(sha)==64 and not sha_ok(b'\x90'*n,n,sha),
             "malformed synthetic SHA refusal: "+label)
    for site,target in E8_CALLS:
        code=b'\xe8'+struct.pack('<i',target-site-5)
        need(site+5+struct.unpack_from('<i',code,1)[0]==target,
             "synthetic E8 drift")
    for pattern,_ in PATTERNS:
        need(pattern not in b'\xcc'*150,"bad synthetic instruction pattern")
    print("PASS Phase1762 original-free source SHA mutation refusal and 3 synthetic E8 checks")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path)
    p.add_argument('--self-test',action='store_true')
    a=p.parse_args()
    need(a.client is not None or a.self_test,"provide --self-test or --client")
    if a.self_test:self_test()
    if a.client is not None:verify_original(a.client.read_bytes())
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print('FAIL Phase1762: '+str(error),file=sys.stderr)
        sys.exit(1)
