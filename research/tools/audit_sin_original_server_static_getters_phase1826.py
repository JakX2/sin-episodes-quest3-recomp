#!/usr/bin/env python3
"""Phase1826 original 2006 PE32 all 11 static object getter source audit.

All five original dictionary getter functions and all six original
AutoGameSystem getter functions are EXACTLY six native x86 bytes
MOV EAX,<absolute static data object VA>; RET.

The original 875B ServerGameDLL003 Init calls the five dictionary
getters followed by C++ vtable+0x24 registration on object loaded
through global 0x2251BA80, then calls the six game-system getters
followed by original Phase1825 23B array append 0x221F56E0.

Source entire game DLL/11 entire six-byte method SHA256 pins, exact
returned static VA operands, original direct rel32 callsite witnesses,
original provider object/vtable/method and source static addresses.
Public --self-test rejects fake game DLL; never outputs game bytes.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
DICT_METHOD_SHA="3a8efb448db7c64e88254d2123072b7b63b49173c387e266358e52b0fc96fce2"
GETTERS=(
 (0x22273BE0,0x221E7868,0x2251BA84,"1555f70add17804ad2f38a244a14bc005a50c6b34e6767513bedd58fa48e0a58"),
 (0x2222ECA0,0x221E787F,0x22575288,"4144e0bd3336da9acc06f0f2ad4262af0396ae69905de21a7e7b6a0ca27e2f38"),
 (0x2209DF20,0x221E7896,0x224E250C,"4f13f6fda9074adf712308dc394a586d6b816aa34ba5bf0cc2c261e7b2ebe5e3"),
 (0x221C2F90,0x221E78AC,0x2250967C,"5bf46d91411d10bf0b6a937453bf80c39c8ea31f0b18f09539386d1e65e581a0"),
 (0x22091790,0x221E78C3,0x224E1E4C,"1affecd605ab8beef37b72bfb2ff265740e73b986ab46013ca2092e103e474e9"),
 (0x221F3DB0,0x221E78D2,0x22572AE0,"7c0b1848cdcdedb4a2282dc2692fdccb5cc5b47ff7b8e8716ab4a80e2f3f7511"),
 (0x2220D900,0x221E78DD,0x22513AE0,"4880272a8c6842c4499d635a465572c6c1a424a0cf627e5e53f4db1db00da6f3"),
 (0x222F0FA0,0x221E78E8,0x22595F58,"c5a0621e1c388c131ebd357a8ffa13dd5aa65348de0997097ad445828b11140e"),
 (0x222B67D0,0x221E78F3,0x22521864,"f583f886419ed585527382e6cfabe9c3c3f7a06340d94de8ce4b837a3dc1db0b"),
 (0x2225F8E0,0x221E78FE,0x2257AE9C,"0ba20123f0ee2521be54e96c6fe16b38a52f4c197004cbb07674ba4a10175b5c"),
 (0x221B4E50,0x221E7909,0x22507558,"1cf7e29c59c1dbd7c298a1dfe264de058679fbb092a42e154abf1c4145969469"),
)
DICT_VIRTUAL_SITES=(
 0x221E7874,0x221E788B,0x221E78A2,0x221E78B8,0x221E78CF
)
ARRAY_SITES=(0x221E78D8,0x221E78E3,0x221E78EE,
             0x221E78F9,0x221E7904,0x221E790F)
def rel32(p,site):
    raw=p.read(site,5)
    if raw[0]!=0xe8:raise ValueError("not native original CALL")
    return (site+5+struct.unpack("<i",raw[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_static_getters_phase1826.hpp").read_text(
        encoding="utf-8")
    keys=(
      "kGetterCount=11u",
      "kDictionaryCount=5u",
      "kArrayCount=6u",
      "kOriginalGetterBytes=6u",
      "kOriginalDictProviderGlobalVA=0x2251BA80u",
      "kOriginalDictProviderObjectVA=0x2251BA90u",
      "kOriginalDictProviderVtableVA=0x22454CBCu",
      "kOriginalDictVirtualMethodVA=0x22278BD0u",
      "kOriginalDictVirtualByteOffset=0x24u",
      "kOriginalDictVirtualSlot=9u",
      "syntheticObjectsConstructed=false",
      "MissingConstructedObjects",
      "RegisterOriginalStaticObjects(",
      "array::AppendSix(",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("Phase1826 host original ABI code drift: "+k)
    for fn,site,ret,_ in GETTERS:
        for addr in (fn,site,ret):
            if f"0x{addr:08X}u" not in h:
                raise ValueError("original static object getter/source VA missing "+hex(addr))
    for site in DICT_VIRTUAL_SITES:
        if f"0x{site:08X}u" not in h:
            raise ValueError("original dictionary callsite not modeled "+hex(site))
    test=(root/"tests/test_original_server_static_getters_phase1826.cpp").read_text(
        encoding="utf-8")
    for term in ("RegisterOriginalStaticObjects(", "initialize_all(",
                 "MissingConstructedObjects", "MissingNativeDictionaryProvider",
                 "ArrayAppendRejected", "kOriginalGetters"):
        if term not in test:
            raise ValueError("native source integration test missing "+term)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("unexpected original server.dll image base")
    if hashlib.sha256(p.read(0x221E7640,875)).hexdigest()!=INIT_SHA:
        raise ValueError("complete original server GameDLL Init method mismatch")
    for getter,callsite,returned,digest in GETTERS:
        code=p.read(getter,6)
        if code!=b"\xb8"+struct.pack("<I",returned)+b"\xc3":
            raise ValueError("original getter not literal static address MOV EAX,RET "+hex(getter))
        if hashlib.sha256(code).hexdigest()!=digest:
            raise ValueError("original complete 6B getter SHA256 mismatch "+hex(getter))
        if rel32(p,callsite)!=getter:
            raise ValueError("original startup getter CALL target changed "+hex(callsite))
    assert p.read(0x2251BA80,4)==struct.pack("<I",0x2251BA90)
    assert p.read(0x2251BA90,4)==struct.pack("<I",0x22454CBC)
    assert p.read(0x22454CBC+0x24,4)==struct.pack("<I",0x22278BD0)
    if hashlib.sha256(p.read(0x22278BD0,16)).hexdigest()!=DICT_METHOD_SHA:
        raise ValueError("original provider virtual+0x24 entire 16B wrapper changed")
    assert p.read(0x22278BD0,16)==bytes.fromhex(
        "8d4424045083c124e803000000c20400")
    for site in DICT_VIRTUAL_SITES:
        assert p.read(site-1,1)==b"\x50"
        assert p.read(site,3)==bytes.fromhex("ff5724")
    for site in ARRAY_SITES:
        assert p.read(site-1,1)==b"\x50"
        assert rel32(p,site)==0x221F56E0
    assert p.read(0x221E791C,3)==bytes.fromhex("83c418")
    return {
        "whole_original_PE32":True,
        "complete_original_875B_Init_SHA256":True,
        "complete_original_6B_getters":11,
        "returned_static_game_object_addresses":[hex(x[2]) for x in GETTERS],
        "five_dictionary_virtual_callsite_count":5,
        "original_dictionary_provider_global":"0x2251BA80",
        "original_dictionary_virtual_offset":"0x24",
        "original_dictionary_virtual_method":"0x22278BD0",
        "six_Phase1825_append_callsite_count":6,
        "source_getter_runtime_allocations":0,
        "static_object_constructors_reconstructed":False,
        "original_server_Init_success":False,
    }
def self_test():
    assert host_check()
    assert len(GETTERS)==11 and len(DICT_VIRTUAL_SITES)==5 and len(ARRAY_SITES)==6
    assert len({x[2] for x in GETTERS})==11
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1826 original 11 complete 6B MOV EAX static getter source witnesses, five vtable+0x24 dictionary calls, six shared 23B appends, fake retail refused")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1826 original 11 static getter methods:",audit(opt.server.read_bytes()))
