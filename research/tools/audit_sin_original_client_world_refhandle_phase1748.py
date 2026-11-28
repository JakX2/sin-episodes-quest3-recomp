#!/usr/bin/env python3
"""SHA-pinned source CWorld::SetRefEHandle and GetRefEHandle virtuals.

2006 PE32 CWorld primary vtable byte+4 -> complete 15B SetRefEHandle,
byte+8 -> complete 7B GetRefEHandle. The source 106B CBaseEntityList
inserter calls entity vtable+4 after linked insertion; its complete 176B
remover invokes the same virtual with FFFFFFFF before unlink/serial ++.
Only the private unchanged owner original can authenticate these bytes.
Fixture-only native Win32 code never calls the original DLL.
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
from audit_sin_original_client_world_interpolator_zeroed_phase1729 import pe_section
from audit_sin_original_client_world_native32_spatial_phase1745 import (
    verify_original as verify_original_spatial,
)
from audit_sin_original_client_entity_registry_phase1740 import (
    verify_original as verify_original_registry,
)
WORLD_PRIMARY_VTABLE=0x2429632C
SETTER_VA=0x240C46B0
SETTER_N=15
SETTER_SHA="6e4d1072db3c2396b7c2d3e9ab6201c36292369fa1421b175b5933dc0bbf62aa"
GETTER_VA=0x240C46C0
GETTER_N=7
GETTER_SHA="0e4c36b562852394b91e68fddc1ac9c01c0c74ba84837d72719997278686c27e"
ORIGINAL_INSERT_VA=0x24127F50
ORIGINAL_REMOVE_VA=0x24127FC0

def verify_original(original:bytes)->None:
    need(hashlib.sha256(original).hexdigest()==CLIENT_SHA,
         "unchanged original 2006 PE32 client.dll whole SHA changed")
    verify_original_spatial(original)
    verify_original_registry(original)
    base,code=executable_text(original)
    setter=read(base,code,SETTER_VA,SETTER_N)
    getter=read(base,code,GETTER_VA,GETTER_N)
    need(sha_ok(setter,SETTER_N,SETTER_SHA) and
         setter==bytes.fromhex("8b4424048b108991b4000000c20400"),
         "complete 15B CWorld original SetRefEHandle source drift")
    need(sha_ok(getter,GETTER_N,GETTER_SHA) and
         getter==bytes.fromhex("8d81b4000000c3"),
         "complete 7B CWorld original GetRefEHandle source drift")
    need(read(base,code,SETTER_VA+SETTER_N,1)==b"\xcc" and
         read(base,code,GETTER_VA+GETTER_N,9)==b"\xcc"*9,
         "source CWorld handle virtual RET4/RET0 and INT3 boundaries drift")
    rd_base,rd,_,_=pe_section(original,".rdata")
    at=WORLD_PRIMARY_VTABLE-rd_base
    need(0<=at<=len(rd)-12 and
         struct.unpack_from("<I",rd,at+4)[0]==SETTER_VA and
         struct.unpack_from("<I",rd,at+8)[0]==GETTER_VA,
         "original source world primary virtual+4/+8 routing drift")
    add=read(base,code,ORIGINAL_INSERT_VA,106)
    remove=read(base,code,ORIGINAL_REMOVE_VA,176)
    # RemoveAtSlot has TWO separate virtual+4 dispatches:
    # first entity.SetRefEHandle(INVALID), then manager.OnRemoveEntity.
    # Both use FF 52 04; they must remain in this source order.
    calls=bytes.fromhex("ff5204")
    positions=[i for i in range(len(remove)) if remove.startswith(calls,i)]
    invalid=remove.find(bytes.fromhex("c7442410ffffffff"))
    need(add.count(calls)==1 and
         len(positions)==2 and 0<=invalid<positions[0]<positions[1] and
         bytes.fromhex("81e1ff7f0000") in remove,
         "source entity setter then manager OnRemove virtual+4, invalid handle or serial mask drift")
    print("PASS Phase1748 original 2006 PE32 SHA: complete 15B "
          "CWorld SetRefEHandle virtual+4 writes DWORD owner+0xB4 "
          "with RET4; complete 7B GetRefEHandle virtual+8 "
          "returns owner+0xB4 with RET0; native rdata vtable and "
          "106B insert/176B remove call sites authenticate "
          "FFFF_FFFF invalidation before serial increment")

def self_test()->None:
    for size,sha in ((SETTER_N,SETTER_SHA),(GETTER_N,GETTER_SHA)):
        need(len(sha)==64 and not sha_ok(b"\x90"*size,size,sha),
             "fabricated CWorld handle virtual wrongly accepted")
    need(SETTER_N==15 and GETTER_N==7 and
         WORLD_PRIMARY_VTABLE+8>WORLD_PRIMARY_VTABLE+4,
         "source handle virtual layout metadata mismatch")
    print("PASS Phase1748 original-free 15B/7B CWorld refhandle source mutation refusal")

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
        print(f"FAIL Phase1748: {exc}",file=sys.stderr)
        sys.exit(1)
