#!/usr/bin/env python3
"""Private SHA audit of original 2006 PE32 CBaseEntityList public wrappers.

Original RemoveEntity(CBaseHandle) masks only 12 index bits before a
TAIL-JMP into RemoveEntityAtSlot; it does not compare the supplied serial.
This differs intentionally from the safer, strict Phase1740 host Remove.
No original native callbacks, engine objects or executable bytes embedded.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_client_world_embedded_word_phase1726 import (
    CLIENT_SHA, executable_text, need, read, sha_ok,
)
from audit_sin_original_client_world_lazy_static_phase1727 import expected_e8
from audit_sin_original_client_entity_registry_phase1740 import (
    verify_original as verify_registry,
)
SOURCE_WRAPPERS=(
    (0x241280A0,32,'d94b9d0d4d8e4bc3c2f0b807c25f9e2219cc0c28f279b1e08f2169c2ab05a266',0),
    (0x241280C0,181,'e762b3bfac73a8566578848cfc8d7e7fcb8a285b1558789ae29b05aa24870583',11),
    (0x24128180,18,'fe23a8e377538a49ae4a22f04ca9d4057a0a356e92151e00597b9f245b17bad5',14),
)
SOURCE_ADD_AT_SLOT=0x24127F50
SOURCE_REMOVE_AT_SLOT=0x24127FC0
SOURCE_LIST_INSERT=0x24127E20

def expected_e9(base:int,code:bytes,caller:int,target:int)->None:
    b=read(base,code,caller,5)
    need(b[0]==0xe9 and caller+5+struct.unpack_from('<i',b,1)[0]==target,
         f'original source tail jump drift {caller:#x}')

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         'whole original 2006 PE32 client.dll SHA drift')
    verify_registry(original)
    base,code=executable_text(original)
    native={}
    for va,n,sha,pad in SOURCE_WRAPPERS:
        b=read(base,code,va,n)
        need(sha_ok(b,n,sha),f'original source entity entrypoint SHA drift {va:#x}')
        if pad:need(read(base,code,va+n,pad)==b'\xcc'*pad,
                    f'original source entity entrypoint INT3 boundary drift {va:#x}')
        native[va]=b
    wrap=native[0x241280A0]
    need(wrap[-3:]==b'\xc2\x10\x00' and
         wrap[:4]==bytes.fromhex('8b442410') and
         wrap[13:21]==bytes.fromhex('508b442410525056'),
         'original 32B networkable wrapper calling convention drift')
    expected_e8(base,code,0x241280B5,SOURCE_ADD_AT_SLOT)
    nonnet=native[0x241280C0]
    need(nonnet[:13]==bytes.fromhex('535556578bf98bb70c00010085') and
         b'\x81\xc1' not in nonnet and
         bytes.fromhex('2bf783ee04c1fe04') in nonnet and
         b'\xff\x52\x04' in nonnet and b'\xff\x12' in nonnet and
         nonnet[-3:]==b'\xc2\x08\x00',
         'original 181B non-networkable first free slot/callback ABI drift')
    expected_e8(base,code,0x24128136,SOURCE_LIST_INSERT)
    mask=native[0x24128180]
    need(mask[:13]==bytes.fromhex('8b44240425ff0f000089442404') and
         mask[13]==0xe9,
         'original 18B RemoveEntity no longer masks to 12-bit slot index')
    expected_e9(base,code,0x2412818D,SOURCE_REMOVE_AT_SLOT)
    # The source compares no caller serial bits: it applies AND 00000FFF
    # and hands that index to 176B source RemoveEntityAtSlot. Record
    # both the intentionally dangerous retail behavior and the safer
    # Phase1740 host Remove contract separately.
    print('PASS Phase1741 whole original DLL SHA, complete 32B networkable '
          'wrapper, 181B non-networkable free-slot add and 18B packed '
          'handle remove; exact E8/E9 source routes, add callbacks and '
          'index-only removal without original serial validation')

def self_test()->None:
    need(len(SOURCE_WRAPPERS)==3 and
         all(not sha_ok(b'\x90'*n,n,sha) for _,n,sha,_ in SOURCE_WRAPPERS),
         'fabricated source wrapper incorrectly accepted')
    print('PASS Phase1741 original-free networkable/nonnetworkable entrypoint SHA mutation refusal')

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--client',type=Path,
                   help='private SHA-pinned unchanged original 2006 client.dll')
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         'use --self-test or --client /private/client.dll')
    if args.self_test:self_test()
    if args.client is not None:verify_original(args.client.read_bytes())

if __name__=='__main__':
    try:main()
    except (OSError,ValueError) as exc:
        print(f'FAIL Phase1741: {exc}',file=sys.stderr)
        sys.exit(1)
