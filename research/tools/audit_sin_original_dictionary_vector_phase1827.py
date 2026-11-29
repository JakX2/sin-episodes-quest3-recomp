#!/usr/bin/env python3
"""Phase1827: authenticate original 2006 PE32 dictionary provider vector.

Original x86 calls:
 vtable+0x24 -> 0x22278BD0 (16B wrapper)
 -> 0x22278BE0 (46B inner append)
 -> 0x22278C50 (46B count/capacity update)
 -> 0x22278C80 (110B original CRT allocator/capacity)
 -> 0x22278C10 (53B shift; zero-copy on append at end).

Original vector source global fields:
 0x2251BAB4 array, +4 capacity, +8 grow policy,
 +12 count, +16 cached array pointer.
Original file-backed initial values are all zero.

Public --self-test rejects fake retail binary, source CRC/hash
acceptance requires whole unchanged owner original server.dll.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
METHODS=(
 (0x22278BD0,16,"3a8efb448db7c64e88254d2123072b7b63b49173c387e266358e52b0fc96fce2"),
 (0x22278BE0,46,"b9d40877af9af3a9c8c97ecc1449a68186058a400fcd929b5ecfd5ea47ec0887"),
 (0x22278C10,53,"a92fe9cd0c3a2c67e262c2600be374abd0842b7824889a56e473d5b1617268b6"),
 (0x22278C50,46,"cbf299c9e47c91e3792dc81f460ecce773b43976c7bcb95915ebb0e544026ca0"),
 (0x22278C80,110,"fcda59f975d0fdc4d46e2faee1f7a066703af93fa28ab84a690ba54060059267"),
)
DICTIONARY_SOURCE_OBJECTS=(
 0x2251BA84,0x22575288,0x224E250C,0x2250967C,0x224E1E4C
)
def rel32(p,site):
    code=p.read(site,5)
    if code[0]!=0xe8:raise ValueError("not original 2006 x86 CALL rel32")
    return (site+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_dictionary_vector_phase1827.hpp").read_text(
        encoding="utf-8")
    keys=(
      "kOriginalProviderGlobalVA=0x2251BA80u",
      "kOriginalProviderObjectVA=0x2251BA90u",
      "kOriginalProviderVtableVA=0x22454CBCu",
      "kOriginalArrayOwnerVA=0x2251BAB4u",
      "kOriginalWrapperVA=0x22278BD0u",
      "kOriginalInnerAppendVA=0x22278BE0u",
      "kOriginalGrowByOneVA=0x22278C50u",
      "kOriginalCapacityGrowVA=0x22278C80u",
      "kOriginalShiftVA=0x22278C10u",
      "kOriginalCountFieldVA=0x2251BAC0u",
      "kInitialOriginalGrowCapacity=8u",
      "kOriginalCrtAllocatorReconstructed=false",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("dictionary source layout mismatch "+k)
    native=(root/"tests/test_original_dictionary_vector_native_phase1827.cpp").read_text(
        encoding="utf-8")
    for term in ("RegisterOriginalStaticObjects(", "AppendSourceObject(",
                 "initialize_all(", "virtual void AddOriginalStaticObject("):
        if term not in native:
            raise ValueError("native dictionary connector missing "+term)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("original PE32 server image base mismatch")
    if hashlib.sha256(p.read(0x221E7640,875)).hexdigest()!=INIT_SHA:
        raise ValueError("complete original server GameDLL Init method changed")
    for va,size,digest in METHODS:
        if hashlib.sha256(p.read(va,size)).hexdigest()!=digest:
            raise ValueError("original whole dictionary vector method SHA256 mismatch "+hex(va))
    assert p.read(0x2251BA80,4)==struct.pack("<I",0x2251BA90)
    assert p.read(0x2251BA90,4)==struct.pack("<I",0x22454CBC)
    assert p.read(0x22454CBC+0x24,4)==struct.pack("<I",0x22278BD0)
    # Original file-backed dictionary pointer/capacity/growpolicy/count
    # and cached pointer all initialize to zero. This does NOT prove
    # DLL constructors cannot change them before GameDLL Init.
    assert p.read(0x2251BAB4,20)==bytes(20)
    # Real complete 16B THISCALL method takes one pointer argument,
    # converts it to stack &arg, appends through ECX=this+0x24,
    # and RET 4 pops one 32-bit original argument.
    assert p.read(0x22278BD0,16)==bytes.fromhex(
        "8d4424045083c124e803000000c20400")
    assert rel32(p,0x22278BD8)==0x22278BE0
    assert rel32(p,0x22278BE9)==0x22278C50
    assert rel32(p,0x22278BF3)==0x22278C10
    assert rel32(p,0x22278C6C)==0x22278C80
    # Original caller stores one DWORD from original arg pointer
    # at computed source array[oldCount]. The grow helper updates
    # count before the 46B inner append writes this pointer value.
    exact={
      0x22278BE4:"8b7e0c",
      0x22278BF8:"8b068d04b8",
      0x22278C01:"8b4c240c8b118910",
      0x22278C53:"8b460c",
      0x22278C56:"8b4e04",
      0x22278C71:"017e0c",
      0x22278C74:"8b065f894610",
      0x22278CB1:"c7460408000000",
    }
    for va,opcode in exact.items():
        b=bytes.fromhex(opcode)
        if p.read(va,len(b))!=b:
            raise ValueError("original native dictionary count/capacity/store opcode mismatch "+hex(va))
    # Exactly five statically produced dictionary object pointers
    # feed original provider's same +0x24 method in Init.
    for site in (0x221E7874,0x221E788B,0x221E78A2,0x221E78B8,0x221E78CF):
        if p.read(site,3)!=bytes.fromhex("ff5724"):
            raise ValueError("original dictionary vtable+0x24 call instruction changed")
    return {
        "whole_original_PE32":True,
        "complete_original_875B_Init_sha256":True,
        "complete_source_dictionary_methods_verified":len(METHODS),
        "native_original_provider_slot9":"0x22278BD0",
        "original_array_owner_va":"0x2251BAB4",
        "array_pointer_offset":0,
        "capacity_offset":4,
        "growpolicy_offset":8,
        "count_offset":12,
        "cache_offset":16,
        "file_backed_initial_zero_count_capacity":True,
        "normal_zero_growpolicy_capacity_after_first_insert":8,
        "five_static_dictionary_objects":len(DICTIONARY_SOURCE_OBJECTS),
        "original_crt_alloc_realloc_reconstructed":False,
        "retail_game_module_init_success":False,
    }
def self_test():
    assert host_check()
    assert len(METHODS)==5 and len(DICTIONARY_SOURCE_OBJECTS)==5
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1827 original dictionary provider whole 16B/46B/46B/53B/110B source methods, 8-capacity grow and 5 virtual registry source calls, fake retail refused")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1827 original dictionary append and capacity source:",audit(opt.server.read_bytes()))
