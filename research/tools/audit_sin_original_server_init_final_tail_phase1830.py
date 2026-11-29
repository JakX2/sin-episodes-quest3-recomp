#!/usr/bin/env python3
"""Phase1830: original 2006 PE32 875B server GameDLL Init FINAL success tail.

Original after all three earlier required AL gates:
 optional engine Factory("VDebugOverlay003",NULL), result store
 to source global 0x225721CC; allocation of 0x510 through
 0x2226E790; optionally native constructor 0x220CB5D0
 then store object EAX at 0x2254B888 (or zero on null alloc);
 ALWAYS invoke earlier REQUIRED ServerUploadGameStats001
 original global 0x22572194 virtual byte offset+0x04;
 both alloc-null and nonnull paths return AL=1, RET 0x10.
 Owner original PE32 method whole hash and instruction windows.
 Public fake-original self-test only, no commercial bytes bundled.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
INIT_SHA="abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"
ORIGINAL_INIT_VA=0x221E7640
ORIGINAL_INIT_BYTES=875
ORIGINAL_SOURCE_LITERAL=0x224428B8
ORIGINAL_ENTRY_SEQUENCE=(
 (0x221E793E,"84c0745f"),
 (0x221E7942,"6a0068b8284422ffd6"),    # optional +0,debug literal
 (0x221E794B,"6810050000a3cc215722"), # alloc0x510 and store factory ptr
 (0x221E795A,"83c40c85c07421"),         # stack cleanup, branch malloc NULL
 (0x221E7961,"8bc8"),
 (0x221E7968,"8b0d94215722a388b85422"),
 (0x221E7973,"8b01ff5004"),
 (0x221E7978,"5fb0015e83c40cc21000"),
 (0x221E7982,"8b0d94215722"),
 (0x221E7988,"c70588b8542200000000"),
 (0x221E7992,"8b01ff5004"),
 (0x221E7997,"5fb0015e83c40cc21000"),
 (0x221E79A1,"5f32c05e83c40cc21000"),
)
ORIGINAL_DIRECT_CALLS=(
 (0x221E7955,0x2226E790),
 (0x221E7963,0x220CB5D0),
)
def call_target(p,source):
    raw=p.read(source,5)
    if raw[0]!=0xe8:raise ValueError("not native original CALL rel32")
    return (source+5+struct.unpack("<i",raw[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_server_init_final_tail_phase1830.hpp").read_text(
        encoding="utf-8")
    keys=(
      "kOriginalFullServerInitVA=0x221E7640u",
      "kOriginalFullServerInitBytes=875u",
      "kOriginalLastMandatoryGateBranchVA=0x221E7940u",
      "kOriginalDebugFactoryCallVA=0x221E7949u",
      "kOriginalDebugFactoryNameVA=0x224428B8u",
      'kOptionalDebugInterface[]="VDebugOverlay003"',
      "kOriginalDebugInterfaceGlobalVA=0x225721CCu",
      "kOriginalAllocationCallVA=0x221E7955u",
      "kOriginalAllocationBytes=0x510u",
      "kOriginalConstructorCallVA=0x221E7963u",
      "kOriginalConstructorFunctionVA=0x220CB5D0u",
      "kOriginalAllocatedObjectGlobalVA=0x2254B888u",
      "kOriginalGameStatsInterfaceGlobalVA=0x22572194u",
      "kOriginalGameStatsVirtualByteOffset=0x04u",
      "kOriginalGameStatsSuccessBranchCallVA=0x221E7975u",
      "kOriginalGameStatsNoAllocBranchCallVA=0x221E7994u",
      "kOriginalAllocSuccessExitVA=0x221E7978u",
      "kOriginalAllocFailedExitVA=0x221E7997u",
      "kOriginalCommonFalseExitVA=0x221E79A1u",
      "OriginalGameStatsVirtualSlotOne(",
      "kOriginalAllocationBytes",
      "SourceSuccessfulTrue",
      "originalEngineBootProven=false",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("Phase1830 source/ABI header drift "+k)
    test=(root/"tests/test_original_server_init_final_tail_phase1830.cpp").read_text(
        encoding="utf-8")
    for needle in (
        "CheckSuccess(false,false)",
        "CheckSuccess(true,false)",
        "CheckSuccess(false,true)",
        "CheckSuccess(true,true)",
        "GameStatsVirtualHostFailure",
        "originalSourceReturnedAL",
        "OriginalConstruct_220CB5D0",
        "stats-vtable+0x04"
    ):
        if needle not in test:
            raise ValueError("Phase1830 source tail regression missing "+needle)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("original PE32 server image base mismatch")
    if hashlib.sha256(p.read(ORIGINAL_INIT_VA,ORIGINAL_INIT_BYTES)).hexdigest()!=INIT_SHA:
        raise ValueError("whole original 875B GameDLL Init changed")
    if p.read(ORIGINAL_SOURCE_LITERAL,17)!=b"VDebugOverlay003\x00":
        raise ValueError("original optional debug factory version string changed")
    for va,code in ORIGINAL_ENTRY_SEQUENCE:
        expected=bytes.fromhex(code)
        if p.read(va,len(expected))!=expected:
            raise ValueError("original server Init final tail opcode sequence changed "+hex(va))
    for src,expected_target in ORIGINAL_DIRECT_CALLS:
        if call_target(p,src)!=expected_target:
            raise ValueError("original native 0x510 allocate/constructor direct call changed "+hex(src))
    return {
        "whole_original_2006_PE32":True,
        "entire_original_875B_Init_sha256":True,
        "original_optional_interface":"VDebugOverlay003",
        "original_optional_interface_result_stored":"0x225721CC",
        "original_allocation_bytes":0x510,
        "original_constructor_function":"0x220CB5D0",
        "original_constructed_global":"0x2254B888",
        "original_required_stats_interface":"ServerUploadGameStats001",
        "original_stats_vtable_byte_offset":4,
        "native_allocation_nonnull_return_AL1":True,
        "native_allocation_null_return_AL1":True,
        "native_original_stack_cleanup_dwords":4,
        "source_tail_is_true_on_both_branches":True,
        "complete_independent_GameDLL_init":False,
        "original_engine_boot_observed":False,
    }
def self_test():
    assert host_check()
    assert len(ORIGINAL_ENTRY_SEQUENCE)==13
    try:audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "whole original" in str(exc)
    else:raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1830 final 875B original server Init source tail, optional VDebugOverlay/0x510 allocation/constructor and stats slot+4, both native AL1 exits; fake retail refused")

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("--self-test",action="store_true")
    ap.add_argument("--server",type=Path)
    opt=ap.parse_args()
    if not opt.self_test and not opt.server:
        ap.error("specify --self-test or --server private original 2006 DLL")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1830 original owner server final Init tail:",audit(opt.server.read_bytes()))
