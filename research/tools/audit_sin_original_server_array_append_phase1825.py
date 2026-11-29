#!/usr/bin/env python3
"""Phase1825: complete 23B original array append wrapper source audit.

Unchanged 2006 PE32 original server.dll SHA256 and entire helper
0x221F56E0, 23B SHA256. It reads array count global, passes the
address of the ORIGINAL caller's object stack argument, forwards
to existing Phase660 native insert helper 0x221F54F0, plain RET.

Authenticate SIX object producers, their SIX pushes and SIX direct
calls to the exact same 23B source wrapper, and original ONE 24-byte
stack cleanup after the sixth. No original code bytes in public CI.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
WRAPPER_SHA="76cce08b11d37afa67eeda003f01b78d06106290ed4205c165cb6704622534d5"
WRAPPER_VA=0x221F56E0
NATIVE_INSERT=0x221F54F0
SIX_SOURCE_OBJECT_PRODUCERS=(
 (0x221E78D2,0x221F3DB0),(0x221E78DD,0x2220D900),
 (0x221E78E8,0x222F0FA0),(0x221E78F3,0x222B67D0),
 (0x221E78FE,0x2225F8E0),(0x221E7909,0x221B4E50))
SIX_SOURCE_INSERTS=(
 0x221E78D8,0x221E78E3,0x221E78EE,
 0x221E78F9,0x221E7904,0x221E790F)
def rel32(p,va):
    code=p.read(va,5)
    if code[0]!=0xe8:raise ValueError("not original rel32 call")
    return (va+5+struct.unpack("<i",code[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_array_append_phase1825.hpp").read_text(
       encoding="utf-8")
    keys=(
      "kOriginalAppendVA=0x221F56E0u",
      "kOriginalAppendBytes=23u",
      "kOriginalNativeInsertVA=0x221F54F0u",
      "kOriginalCountGlobalVA=0x22510A64u",
      "kOriginalArrayOwnerVA=0x22510A58u",
      "kOriginalCallerCleanupVA=0x221E791Cu",
      "kOriginalCallerCleanupByteCount=24u",
      "kSourceCalls=6u",
      "insert_original_221f54f0(",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("original array append source drift "+k)
    for site in SIX_SOURCE_INSERTS:
        if f"0x{site:08X}u" not in h:
            raise ValueError("original repeated 23B append callsite omitted")
    test=(root/"tests/test_original_server_array_append_phase1825.cpp").read_text(
        encoding="utf-8")
    for term in ("AppendSix(", "initialize_all(", "failInsertAt",
                 "failCountReadAt","kOriginalCallerCleanupByteCount"):
        if term not in test:
            raise ValueError("Phase1825 integration regression missing "+term)
    return True
def audit(raw):
    host_check()
    if hashlib.sha256(raw).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA256 mismatch")
    p=PE(raw)
    if p.base!=0x22000000:
        raise ValueError("original server DLL image base mismatch")
    if hashlib.sha256(p.read(0x221E7640,875)).hexdigest()!=INIT_SHA:
        raise ValueError("complete original 875B Init method changed")
    if hashlib.sha256(p.read(WRAPPER_VA,23)).hexdigest()!=WRAPPER_SHA:
        raise ValueError("complete original 23B array append helper changed")
    exact={
      0x221F56E0:"8b0d640a5122",
      0x221F56E6:"8d442404",
      0x221F56EA:"50",
      0x221F56EB:"51",
      0x221F56EC:"b9580a5122",
      0x221F56F6:"c3",
      0x221E791C:"83c418",
    }
    for va,hexbytes in exact.items():
        expected=bytes.fromhex(hexbytes)
        if p.read(va,len(expected))!=expected:
            raise ValueError("original 23B helper or six-caller cleanup changed "+hex(va))
    if rel32(p,0x221F56F1)!=NATIVE_INSERT:
        raise ValueError("original 23B helper target is not Phase660 array insert")
    for i,((factory_va,expected_factory),insert_va) in enumerate(
            zip(SIX_SOURCE_OBJECT_PRODUCERS,SIX_SOURCE_INSERTS)):
        if rel32(p,factory_va)!=expected_factory:
            raise ValueError("source six-object factory edge mismatch "+hex(factory_va))
        if p.read(insert_va-1,1)!=b"\x50":
            raise ValueError("source original EAX object push missing "+hex(insert_va))
        if rel32(p,insert_va)!=WRAPPER_VA:
            raise ValueError("source 23-byte shared helper call mismatch "+hex(insert_va))
        if i and SIX_SOURCE_INSERTS[i]-SIX_SOURCE_INSERTS[i-1]!=11:
            raise ValueError("source six-object call layout spacing changed")
    return {
       "whole_original_server_sha256":True,
       "full_original_875B_Init_sha256":True,
       "full_original_23B_wrapper_sha256":True,
       "wrapper_original_insert_target":"0x221F54F0",
       "six_source_object_producers":6,
       "six_source_wrapper_calls":6,
       "original_cdecl_plain_RET":True,
       "single_original_caller_stack_cleanup_bytes":24,
       "host_reuses_existing_Phase660_insert_callback":True,
       "original_object_factory_behaviors_implemented":False,
       "original_module_init_success_claimed":False,
    }
def self_test():
    assert host_check()
    assert len(SIX_SOURCE_INSERTS)==len(SIX_SOURCE_OBJECT_PRODUCERS)==6
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit retail server accepted")
    print("PASS Phase1825 original-free full 23B array append helper, six original callsites and one 24B caller cleanup, fake-retail refusal")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1825 original owner 23B array append wrapper:",audit(opt.server.read_bytes()))
