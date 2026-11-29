#!/usr/bin/env python3
"""Phase1824: original 875-byte server Init exact call-order witness.

Read-only original PE32 server.dll whole SHA256 and complete original
Init/MathBootstrap/ConVar/AutoGameSystem method hashes. This
authenticates the sequence that the SYNTHETIC Win32 integration
exercises and the 17 DIRECT original registration/helper calls it
INTENTIONALLY DOES NOT implement. Do not equate selected-source tests
with a real successful retail GameDLL Init.

Public --self-test rejects fake retail binary, no owner game code
bytes enter the source repository or GitHub Actions.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
COMPLETE_FUNCTIONS=(
 (0x221E7640,875,"abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"),
 (0x2226DCC0,391,"cc4c0d42f1f76549ee7d1410edb51317c7c4167e9b029b7e4cee35577fe27450"),
 (0x22263C30,30,"6afe433d107efed129d77950d3fb9c8049e684409fc86dc8c45822c09f3349d8"),
 (0x2225B350,36,"50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79"),
 (0x221E6450,35,"93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470"),
 (0x2225BC00,54,"ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63"),
 (0x221F5700,277,"1e2a6e068b24b061fbd5cba16741f8ca8f470421b7ccbca3fa0239f579a9c530")
)
SELECTED_DIRECT_CALLS=(
 (0x221E7810,0x2226DCC0),  # math/bootstrap after VSoundEmitter001
 (0x221E782A,0x22263C30),  # exact three factory context globals
 (0x221E7842,0x221E6450),  # ConVar register/developer
 (0x221E784C,0x2225BC00),  # required sv_cheats
 (0x221E7927,0x221F5700),  # AutoGameSystem Init bool gate #1
 (0x221E7930,0x221AD8A0),  # still-unmodeled bool gate #2
 (0x221E7939,0x22149B60),  # still-unmodeled bool gate #3
)
UNIMPLEMENTED_REGISTRATION_CALLS=(
 (0x221E7868,0x22273BE0),
 (0x221E787F,0x2222ECA0),
 (0x221E7896,0x2209DF20),
 (0x221E78AC,0x221C2F90),
 (0x221E78C3,0x22091790),
 (0x221E78D2,0x221F3DB0),
 (0x221E78D8,0x221F56E0),
 (0x221E78DD,0x2220D900),
 (0x221E78E3,0x221F56E0),
 (0x221E78E8,0x222F0FA0),
 (0x221E78EE,0x221F56E0),
 (0x221E78F3,0x222B67D0),
 (0x221E78F9,0x221F56E0),
 (0x221E78FE,0x2225F8E0),
 (0x221E7904,0x221F56E0),
 (0x221E7909,0x221B4E50),
 (0x221E790F,0x221F56E0),
)
SOURCE_GATES=(
 (0x221E785B,"0f8440010000"), # sv_cheats required result
 (0x221E792C,"84c07471"),     # AutoGameSystem AL first BOOL
 (0x221E7935,"84c07468"),     # second original BOOL
 (0x221E793E,"84c0745f"),     # third original BOOL
)
def call_target(p,source):
    encoded=p.read(source,5)
    if encoded[0]!=0xe8:raise ValueError("not native original CALL rel32")
    return (source+5+struct.unpack("<i",encoded[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_init_composition_phase1824.hpp").read_text(
        encoding="utf-8")
    keys=(
        "kOriginalInitVA=0x221E7640u",
        "kOriginalInitBytes=875u",
        "kMathBootstrapCallVA=0x221E7810u",
        "kContextStoreCallVA=0x221E782Au",
        "kFirstGameEventVirtualCallVA=0x221E783Fu",
        "kCvarRegisterWrapperCallVA=0x221E7842u",
        "kRequiredCheatsCallVA=0x221E784Cu",
        "kFirstUnknownRegistrationVA=0x221E7861u",
        "kSecondGameEventVirtualCallVA=0x221E7924u",
        "kAutoGameSystemsCallVA=0x221E7927u",
        "kUnknownBooleanGate1VA=0x221E7930u",
        "kUnknownBooleanGate2VA=0x221E7939u",
        "exerciseLaterSyntheticStageDespiteMissingRegistrations=false",
        "UnimplementedRegistrationGap",
        "UnimplementedBooleanGates",
        "originalInitReturnedSuccess=false",
        "originalModuleRunnable=false",
        "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("Phase1824 source ABI/stop gate missing "+k)
    t=(root/"tests"/"test_original_server_init_composition_phase1824.cpp").read_text(
        encoding="utf-8")
    for test in ("PrefixFailed", "CpuProbeUnavailable",
                 "GammaApproximationFailed", "FactoryContextStoreFailed",
                 "GameEventProviderMissing", "ConvarRegisterProviderFailed",
                 "MissingRequiredCheats", "UnimplementedRegistrationGap",
                 "AutoGameSystemsFailed", "UnimplementedBooleanGates",
                 "NoRetailSuccess"):
        if test not in t:
            raise ValueError("Phase1824 test source missing negative/unknown gate "+test)
    cmake=(root/"research/tests/phase1824/CMakeLists.txt").read_text(encoding="utf-8")
    for requirement in ("original_module_init_phase658.cpp",
                        "original_server_autogamesystem_phase660.cpp",
                        "test_original_server_init_composition_phase1824.cpp"):
        if requirement not in cmake:
            raise ValueError("Phase1824 doesn't link real existing implementation "+requirement)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=ORIGINAL_SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA-256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("unexpected original server.dll image base")
    for va,n,sha in COMPLETE_FUNCTIONS:
        if hashlib.sha256(p.read(va,n)).hexdigest()!=sha:
            raise ValueError("original complete method hash mismatch: "+hex(va))
    for src,target in SELECTED_DIRECT_CALLS+UNIMPLEMENTED_REGISTRATION_CALLS:
        actual=call_target(p,src)
        if actual!=target:
            raise ValueError("original direct-call target changed at "+hex(src))
    for va,hexbytes in SOURCE_GATES:
        exact=bytes.fromhex(hexbytes)
        if p.read(va,len(exact))!=exact:
            raise ValueError("original server startup BOOL gate changed at "+hex(va))
    if p.read(0x221E783F,3)!=bytes.fromhex("ff5204") or \
       p.read(0x221E7924,3)!=bytes.fromhex("ff5204"):
        raise ValueError("original event manager native vtable slot+4 changed")
    if p.read(0x221E77E6,2)!=bytes.fromhex("ff10"):
        raise ValueError("original sound-emitter slot zero changed")
    if p.read(0x221E797F,3)!=bytes.fromhex("c21000") or \
       p.read(0x221E79A8,3)!=bytes.fromhex("c21000"):
        raise ValueError("original 4-DWORD x86 stack cleanup changed")
    if p.read(0x221E7854,2)!=bytes.fromhex("85c0"):
        raise ValueError("required sv_cheats null test changed")
    return {
        "whole_original_server_sha256":True,
        "complete_function_sha256_count":len(COMPLETE_FUNCTIONS),
        "source_direct_selected_calls":len(SELECTED_DIRECT_CALLS),
        "SOURCE_UNIMPLEMENTED_REGISTRATION_DIRECT_CALLS":len(UNIMPLEMENTED_REGISTRATION_CALLS),
        "original_virtual_event_calls":2,
        "original_source_required_bool_gates":3,
        "first_unimplemented_source_site":"0x221E7861",
        "original_init_success_claimed":False,
        "x87_gamma_bit_identity_proven":False,
        "commercial_modules_linked_or_executed":False,
    }
def self_test():
    assert host_check()
    assert len(UNIMPLEMENTED_REGISTRATION_CALLS)==17
    assert len(SELECTED_DIRECT_CALLS)==7
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1824 original-free source startup integration order, 17 unimplemented registration calls, three required BOOL gates, fake retail refused")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1824 original 875-byte Init selected source order:",audit(opt.server.read_bytes()))
