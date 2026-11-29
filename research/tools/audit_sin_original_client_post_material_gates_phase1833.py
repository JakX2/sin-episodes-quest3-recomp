#!/usr/bin/env python3
"""Phase1833: private source-authenticated original VClient011::Init gates.

Unchanged client 2006 PE32 whole DLL SHA and entire 1220B Init hash.
After hardware config original requires five direct BOOL functions,
one MatSystemSurface003 virtual slot+0x08 result, then three COMPLETE
6B static object getters with native provider virtual+0x24.
Any failed BOOL/NULL surface shares original fail-return 0x240FE59E.
Original success mov EAX=1 at 0x240FE595; RET 0x0C.

The source C++ host model permits selected true exit ONLY through
explicit synthetic-only skipping of still-unimplemented source
helper functions, NEVER claims standalone playable client.dll.
No commercial game binary bytes enter GitHub or public self-test.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

CLIENT_SHA="6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
INIT_SHA="14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db"
INIT_VA=0x240FE0E0
GATES=(
 (0x240FE39B,0x24164120,0x240FE3A0),
 (0x240FE3B9,0x2417F680,0x240FE3BE),
 (0x240FE3C7,0x241EDFB0,0x240FE3CF),
 (0x240FE4B3,0x24156860,0x240FE4B8),
 (0x240FE540,0x24182C60,0x240FE548),
)
GETTERS=(
 (0x240FE554,0x241ACF50,0x242FF474,0x240FE560,
  "cd97cd2b2afab5f047e23b40a1be15679464829d626687f242354f054e52c2bf"),
 (0x240FE56B,0x2418D1C0,0x24374290,0x240FE577,
  "f00d9c3490bc92a6e924748f13abd9d0ffa2ac33dfcda2974a3c41dfffb7930e"),
 (0x240FE581,0x241DAB30,0x2431CD70,0x240FE58D,
  "45beda64adef7150213186040ea6452729b2a159f9cda6d9f791b4679c88e7e9"),
)
def rel32(p,site):
    code=p.read(site,5)
    if code[0]!=0xe8:raise ValueError("not native original CALL rel32 at "+hex(site))
    return (site+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def fail_check(p,site):
    code=p.read(site,8)
    if code[0:2]!=b"\x84\xc0":
        raise ValueError("original TEST AL native branch missing at "+hex(site))
    if code[2:4]==b"\x0f\x84":
        return (site+8+struct.unpack("<i",code[4:8])[0])&0xffffffff
    if code[2:3]==b"\x74":
        return (site+4+struct.unpack("<b",code[3:4])[0])&0xffffffff
    raise ValueError("original branch opcode mismatch at "+hex(site))
def source_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_client_post_material_gates_phase1833.hpp").read_text(
        encoding="utf-8")
    keys=(
      "kOriginalFullClientInitVA=0x240FE0E0u",
      "kOriginalFullClientInitBytes=1220u",
      "kOriginalClientFailExitVA=0x240FE59Eu",
      "kOriginalClientTrueExitVA=0x240FE595u",
      'kOriginalSurfaceVersion[]="MatSystemSurface003"',
      "kOriginalSurfaceStoreVA=0x2433F6D0u",
      "kOriginalSurfaceQuerySite=0x240FE3E6u",
      "kOriginalSurfaceVirtualByteOffset=0x08u",
      "kOriginalRequiredMaterialConfigGlobalVA=0x2433F6A4u",
      "kOriginalRegistrationProviderGlobalVA=0x242FF470u",
      "kOriginalRegisterVirtualByteOffset=0x24u",
      "kOriginalFinalHelperCallVA=0x240FE590u",
      "kOriginalFinalHelperVA=0x240FCDD0u",
      "kOriginalStaticGetterCount=3u",
      "UnimplementedOriginalSideEffectsBeforeGate",
      "UnimplementedOriginalSideEffectsAfterSurface",
      "explicitSyntheticBypassOfUnmodeledOriginalSideEffects=false",
      "independentWindowsClientRunnable=false",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("original client Init source ABI model mismatch "+k)
    for site,target,test in GATES:
        for va in (site,target,test):
            if f"0x{va:08X}u" not in h:
                raise ValueError("missing original client direct BOOL caller/target "+hex(va))
    for site,target,retval,vcall,sha in GETTERS:
        for va in (site,target,retval,vcall):
            if f"0x{va:08X}u" not in h:
                raise ValueError("missing 6B client getter/native virtual site "+hex(va))
    test=(root/"tests/test_original_client_post_material_gates_phase1833.cpp").read_text(
        encoding="utf-8")
    for term in (
         "Run(h,false)", "Run(h,true)", "failGateResultIndex",
         "noSurface", "rejectGateIndex", "rejectRegistrationIndex",
         "rejectFinal", "MissingOriginalFactoryContext",
         "SyntheticSourceReachedOriginalClientTrueExit"):
        if term not in test:
            raise ValueError("selected original client source test missing "+term)
    return True
def audit(data):
    source_check()
    if hashlib.sha256(data).hexdigest()!=CLIENT_SHA:
        raise ValueError("whole original owner 2006 PE32 client SHA256 mismatch")
    p=PE(data)
    if p.base!=0x24000000:
        raise ValueError("source client image base mismatch")
    if hashlib.sha256(p.read(INIT_VA,1220)).hexdigest()!=INIT_SHA:
        raise ValueError("complete original client VClient011 Init 1220B mismatch")
    for site,target,test in GATES:
        if rel32(p,site)!=target:
            raise ValueError("original client bool external native CALL changed "+hex(site))
        if fail_check(p,test)!=0x240FE59E:
            raise ValueError("original client BOOL failed to branch to common false exit "+hex(test))
    if p.read(0x24296900,20)!=b"MatSystemSurface003\x00":
        raise ValueError("original client required surface version literal changed")
    if p.read(0x240FE3E6,3)!=bytes.fromhex("ff5008"):
        raise ValueError("original client surface virtual+0x08 source call changed")
    if p.read(0x240FE3EB,5)!=bytes.fromhex("a3d0f63324"):
        raise ValueError("surface source result global store changed")
    if p.read(0x240FE3F0,2)!=b"\x0f\x84":
        raise ValueError("client surface NULL required failure branch removed")
    if (0x240FE3F6+struct.unpack("<i",p.read(0x240FE3F2,4))[0])&0xffffffff!=0x240FE59E:
        raise ValueError("client surface NULL branch no longer aborts Init")
    for site,getter,static,vcall,digest in GETTERS:
        if rel32(p,site)!=getter:
            raise ValueError("original client final source getter CALL changed "+hex(site))
        raw=p.read(getter,6)
        if raw!=b"\xb8"+struct.pack("<I",static)+b"\xc3":
            raise ValueError("original 6B static getter not MOV EAX,RET "+hex(getter))
        if hashlib.sha256(raw).hexdigest()!=digest:
            raise ValueError("original six-byte client getter hash mismatch "+hex(getter))
        if p.read(vcall,3)!=bytes.fromhex("ff5624"):
            raise ValueError("original final client registration virtual+0x24 changed "+hex(vcall))
    if rel32(p,0x240FE590)!=0x240FCDD0:
        raise ValueError("original client final nonboolean helper changed")
    if p.read(0x240FE595,9)!=bytes.fromhex("b8010000005ec20c00"):
        raise ValueError("original client Init true EAX1/RET 0xC changed")
    if p.read(0x240FE59E,6)!=bytes.fromhex("33c05ec20c00"):
        raise ValueError("original client Init failure EAX0/RET 0xC changed")
    return {
       "whole_original_PE32_client_sha256":True,
       "entire_original_1220B_VClient011_Init_sha256":True,
       "required_native_direct_bool_functions":len(GATES),
       "required_native_surface_virtual_slot":"+0x08",
       "required_surface":"MatSystemSurface003",
       "original_source_static_getters_6B":3,
       "native_register_virtual_offset":"+0x24",
       "all_native_bool_failure_exits":"0x240FE59E",
       "original_success_return":"0x240FE595",
       "original_client_unmodeled_helpers":True,
       "original_free_Windows_client_dll_runnable":False
    }
def self_test():
    assert source_check()
    assert len(GATES)==5 and len(GETTERS)==3
    assert len(set(g[2] for g in GETTERS))==3
    try:audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "whole original" in str(exc)
    else:raise AssertionError("counterfeit original client accepted")
    print("PASS Phase1833 original-free full 1220B client Init post-material, five native BOOL failure exits, MatSystemSurface003 and 3 complete 6B static getters; fake original refused")
if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--self-test",action="store_true")
    ap.add_argument("--client",type=Path)
    opt=ap.parse_args()
    if not opt.self_test and not opt.client:
        ap.error("specify --self-test or private --client original DLL path")
    if opt.self_test:self_test()
    if opt.client:
        print("PASS Phase1833 owner original client Init gates:",audit(opt.client.read_bytes()))
