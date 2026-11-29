#!/usr/bin/env python3
"""Read-only authenticated 2006 PE32 54B server sv_cheats lookup audit.

The original 54-byte function is source VA 0x2225BC00; it follows
head global DWORD[0x2257AC28], calls each node's vtable+0x10
to resolve its name, compares against the requested name using
CRT helper 0x223A5574, traverses next at node+4, and returns
node or NULL. The startup callsite at 0x221E784C passes literal
"sv_cheats" and aborts on NULL.

Selected game-event manager virtual+0x04 callsite strings:
"resource/gameevents.res" and "resource/ModEvents.res".

Public CI uses only --self-test with a counterfeit MZ input. Entire
owner original PE32 file and executable code bytes remain private.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
LOOKUP_SHA="ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63"
def rel32(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not original x86 direct CALL")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_events_svcheats_phase1820.hpp").read_text(encoding="utf-8")
    keys=[
        "kOriginalLookupFunctionVA=0x2225BC00u",
        "kOriginalLookupFunctionBytes=54u",
        "kOriginalConsoleCommandHeadVA=0x2257AC28u",
        "kOriginalNodeNameVirtualByteOffset=0x10u",
        "kOriginalNodeNextByteOffset=4u",
        "kOriginalEventLoadVirtualByteOffset=4u",
        'kRequiredCheatName[]="sv_cheats"',
        'kEngineEventResource[]="resource/gameevents.res"',
        'kModEventResource[]="resource/ModEvents.res"',
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("Phase1820 original ABI source header drift "+key)
    return True
def audit(raw):
    host_check()
    if hashlib.sha256(raw).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 server.dll SHA256 mismatch")
    p=PE(raw)
    if p.base!=0x22000000:
        raise ValueError("original PE32 server image base mismatch")
    for va,n,sha in [
        (0x221E7640,875,INIT_SHA),
        (0x2225BC00,54,LOOKUP_SHA),
    ]:
        if hashlib.sha256(p.read(va,n)).hexdigest()!=sha:
            raise ValueError("original complete method SHA256 mismatch "+hex(va))
    exact=[
        (0x2225BC00,"56"),                # push ESI
        (0x2225BC01,"8b3528ac5722"),      # head global 0x2257AC28
        (0x2225BC07,"85f6"),              # test ESI
        (0x2225BC10,"8b068bceff5010"),   # node vptr[+0x10] getter
        (0x2225BC17,"5057"),              # push original name and requested name
        (0x2225BC1E,"83c40885c0"),        # compare result==0?
        (0x2225BC25,"8b7604"),            # source linked list NEXT at +4
        (0x2225BC2C,"5f33c05ec3"),        # NULL exit
        (0x2225BC31,"5f8bc65ec3"),        # matching NODE exit
    ]
    for at,hexcode in exact:
        literal=bytes.fromhex(hexcode)
        if p.read(at,len(literal))!=literal:
            raise ValueError("original list source opcode mismatch "+hex(at))
    if rel32(p,0x2225BC19)!=0x223A5574:
        raise ValueError("original CRT case-insensitive name compare target mismatch")
    if rel32(p,0x221E784C)!=0x2225BC00:
        raise ValueError("original ServerGameDLL003 Init sv_cheats lookup target mismatch")
    # Original locale-aware CRT helper does byte-case conversion, unlike
    # our bounded ASCII-only case-insensitive synthetic test model.
    assert p.read(0x223A558D,3)==bytes.fromhex("0fb606")
    assert rel32(p,0x223A5591)==0x223A72DA
    assert rel32(p,0x223A559D)==0x223A72DA
    for literalVA,name in (
        (0x224428F0,"resource/gameevents.res"),
        (0x224428CC,"resource/ModEvents.res"),
        (0x224428E4,"sv_cheats"),
    ):
        string=(name+"\0").encode("ascii")
        if p.read(literalVA,len(string))!=string:
            raise ValueError("original startup literal mismatch "+hex(literalVA))
    for site,stringVA in (
        (0x221E783A,0x224428F0),
        (0x221E791F,0x224428CC),
    ):
        assert p.read(site,5)==b"\x68"+struct.pack("<I",stringVA)
        assert p.read(site+5,3)==bytes.fromhex("ff5204") # event virtual[1]
    assert p.read(0x221E7847,5)==bytes.fromhex("68e4284422")
    assert p.read(0x221E7851,16)==bytes.fromhex(
        "83c40485c0a3685e57220f8440010000")
    # This original 16-byte source witness stores null/non-null EAX
    # before its native conditional branch to common Init failure.
    assert p.read(0x221E79A1,3)==bytes.fromhex("5f32c0")
    return {
        "original_complete_server_pe32_sha256":True,
        "original_complete_init_SHA256":True,
        "original_complete_54B_sv_cheats_lookup_SHA256":True,
        "original_registry_head_va":"0x2257AC28",
        "node_next_offset":4,
        "name_getter_virtual_offset":"0x10",
        "original_name_compare":"native 0x223A5574 locale-aware casefold",
        "native_event_manager_virtual_byte_offset":4,
        "selected_original_event_resource_names":[
            "resource/gameevents.res","resource/ModEvents.res"],
        "sv_cheats_missing_aborts_source_init":True,
        "original_opaque_bootstrap_helpers_still_unimplemented":True,
        "retail_modules_enabled":False,
    }
def self_test():
    assert host_check()
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1820 original-free 54B sv_cheats native ConVar name registry + two event source sites, fake retail rejection")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1820 original owner retail 54B sv_cheats lookup:",
              audit(opt.server.read_bytes()))
