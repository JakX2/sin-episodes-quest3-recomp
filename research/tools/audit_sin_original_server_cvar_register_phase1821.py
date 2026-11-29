#!/usr/bin/env python3
"""Read-only original 2006 PE32 server 36B ConVar registration dispatcher
and 35B developer lookup wrapper, called from retail GameDLL Init.

- Original 36B helper 0x2225B350 writes registration pointer into
  global 0x2257AC2C, loops linked list head 0x2257AC28, stores
  node+4 NEXT before calling virtual vtable+0x20 on each.
- Original 35B wrapper 0x221E6450 calls the 36B helper with
  original accessor-address label 0x22510164, then calls the
  original engine VEngineCvar002 object's virtual+0x0C with
  exact literal developer. EAX stored in 0x22571C58, no
  immediate original failure if null.
- Original required sv_cheats check is a SEPARATE 54B function
  recovered in Phase1820 and MUST still be satisfied afterward.

All private original hashes and opcode windows are read-only.
No original owner executable bytes enter public CI.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
REGISTER_SHA="50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79"
WRAPPER_SHA="93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470"
def rel32(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not original rel32 call")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_cvar_register_phase1821.hpp").read_text(encoding="utf-8")
    keys=[
        "kOriginalRegisterAllVA=0x2225B350u",
        "kOriginalRegisterAllBytes=36u",
        "kOriginalRegisterCallerVA=0x221E6450u",
        "kOriginalRegisterCallerBytes=35u",
        "kOriginalRegistrationAccessorGlobal=0x2257AC2Cu",
        "kOriginalRegistrationAccessorValueVA=0x22510164u",
        "kOriginalRegisterVtableByteOffset=0x20u",
        "kOriginalCvarGetNamedByteOffset=0x0Cu",
        'kDeveloperConVarName[]="developer"',
        "kOriginalDeveloperGlobalVA=0x22571C58u",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("Phase1821 source ABI header missing "+key)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("unchanged original 2006 server.dll SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("original PE32 server image base mismatch")
    for addr,n,sha in [
        (0x221E7640,875,INIT_SHA),
        (0x2225B350,36,REGISTER_SHA),
        (0x221E6450,35,WRAPPER_SHA),
    ]:
        if hashlib.sha256(p.read(addr,n)).hexdigest()!=sha:
            raise ValueError("complete original function SHA256 mismatch at "+hex(addr))
    exact=[
        (0x2225B350,"8b0d28ac5722"),  # ConVar linked-list head
        (0x2225B35C,"a32cac5722"),    # store source register accessor
        (0x2225B364,"8b11"),          # load vptr
        (0x2225B366,"8b7104"),        # SAVE next before callback
        (0x2225B369,"ff5220"),        # original virtual slot8
        (0x2225B36C,"85f68bce75f2"),  # loop uses saved ESI
        (0x2225B373,"c3"),            # RET, no stack cleanup
        (0x221E6450,"6864015122"),    # address of source accessory
        (0x221E645A,"8b0da0215722"),  # original VEngineCvar002
        (0x221E6465,"68341f4422"),    # original developer name
        (0x221E646A,"ff500c"),        # virtual GetNamed +0x0C
        (0x221E646D,"a3581c5722"),    # store EAX developer result
        (0x221E6472,"c3"),            # wrapper RET
    ]
    for at,coded in exact:
        literal=bytes.fromhex(coded)
        if p.read(at,len(literal))!=literal:
            raise ValueError("original ConVar opcode window drift "+hex(at))
    assert rel32(p,0x221E6455)==0x2225B350
    assert rel32(p,0x221E7842)==0x221E6450
    assert rel32(p,0x221E784C)==0x2225BC00
    assert p.read(0x22441F34,10)==b"developer\0"
    assert p.read(0x22510164,4)==struct.pack("<I",0x22441F44)
    assert p.read(0x221E783F,3)==bytes.fromhex("ff5204")
    assert p.read(0x221E7924,3)==bytes.fromhex("ff5204")
    return {
        "whole_original_server_sha256":True,
        "original_full_server_Init_sha256":True,
        "complete_registration_36B_sha256":True,
        "complete_developer_wrapper_35B_sha256":True,
        "saved_convar_next_pointer_before_callback":True,
        "original_register_virtual_offset":"0x20",
        "original_developer_engine_vtable_offset":"0x0C",
        "developer_return_pointer_immediately_required":False,
        "original_sv_cheats_lookup_separately_required":True,
        "native_original_functions_executed":False,
    }
def self_test():
    assert host_check()
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1821 original-free 36B ConVar registration and 35B developer wrapper complete source hashes and fake-source rejector")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1821 original 2006 ConVar registration/developer Init source:",audit(opt.server.read_bytes()))
