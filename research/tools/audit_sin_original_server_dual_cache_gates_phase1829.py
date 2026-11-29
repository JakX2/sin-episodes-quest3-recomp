#!/usr/bin/env python3
"""Phase1829: verify BOTH original server required 576B cache Init gates.

Original 2006 PE32 source:
- original 875B ServerGameDLL003 Init requires AL success at
  0x221E7930 -> wrapper 0x221AD8A0 -> 576B method 0x221AD3E0,
  object 0x22503EE0 scene.cache static version3;
- original other AL gate at 0x221E7939 -> wrapper0x22149B60
  -> 576B method0x221498C0, object0x224F0388
  modelsounds.cache static version2.
- full readers do FIRST:
  if initialized byte[this+0x3D] return AL1;
  mark byte[this+0x3D]=1;
  if filename is null/empty return AL0;
  check optional callback[this+0x40], store value [this+0x44];
  call VFileSystem012 +0x08 Open(name,"rb","MOD");
  if returned handle NULL: set needsRebuild +0x3C=1, AL1.
  if real handle: complex parser, modeled as UNKNOWN/FAIL CLOSED.

All original method code hashes and exact early/exit instruction
windows and initial original static source values authenticated.
Public synthetic tests have NO original game DLL/asset bytes.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL_SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
COMPLETE_METHODS={
 0x221E7640:(875,"abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680"),
 0x221AD8A0:(10,"83762183370ab5370d0c099c4350b20768c57043ed99066edb8e1b1804da49e0"),
 0x22149B60:(10,"47793d5818d074eb9ad8526102a131bb60fd50ab5fcaaa52aa5afe6e940852d9"),
 0x221AD3E0:(576,"7b9db352473a8fc2d5343473b673ac52c89a8c98320847b0b4dd451dcf8e4e69"),
 0x221498C0:(576,"94b55dbf7e21d7b45362d277505a8a7c02537667c3c4c4afbeeded9c40ec2218")
}
ORIGINAL_GATES=(
  dict(label="scene.cache",owner=0x22503EE0,wrapper=0x221AD8A0,
       reader=0x221AD3E0,call=0x221E7930,version=3,
       openCall=0x221AD43B,emptyReturn=0x221AD607,
       missingReturn=0x221AD5F7),
  dict(label="modelsounds.cache",owner=0x224F0388,wrapper=0x22149B60,
       reader=0x221498C0,call=0x221E7939,version=2,
       openCall=0x2214991B,emptyReturn=0x22149AE7,
       missingReturn=0x22149AD7)
)
def rel32(p,site,opcode):
    b=p.read(site,5)
    if b[0]!=opcode:
        raise ValueError("unexpected x86 CALL/JMP opcode at "+hex(site))
    return (site+5+struct.unpack("<i",b[1:])[0])&0xffffffff
def host_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"include/sin_compat/original_server_dual_cache_gates_phase1829.hpp").read_text(
        encoding="utf-8")
    keys=(
      "kOriginalFirstBoolGateCallVA=0x221E7930u",
      "kOriginalSecondBoolGateCallVA=0x221E7939u",
      "kOriginalFirstGateWrapperVA=0x221AD8A0u",
      "kOriginalSecondGateWrapperVA=0x22149B60u",
      "kOriginalFirstReaderVA=0x221AD3E0u",
      "kOriginalSecondReaderVA=0x221498C0u",
      "kOriginalWrapperBytes=10u",
      "kOriginalReaderBytes=576u",
      "kOriginalFirstObjectVA=0x22503EE0u",
      "kOriginalSecondObjectVA=0x224F0388u",
      "kOriginalNameOffset=0x34u",
      "kOriginalVersionOffset=0x38u",
      "kOriginalNeedsRebuildOffset=0x3Cu",
      "kOriginalInitializedOffset=0x3Du",
      "kOriginalCallbackOffset=0x40u",
      "kOriginalCallbackResultOffset=0x44u",
      "kOriginalOpenVirtualByteOffset=0x08u",
      'kSourceFileMode[]="rb"',
      'kSourcePathId[]="MOD"',
      'kSceneCacheName[]="scene.cache"',
      'kModelSoundsCacheName[]="modelsounds.cache"',
      "PresentCacheNeedsUnimplementedParser",
      "MissingFileIsOriginalSuccess",
      "completeOriginalGameDLLInit=false",
      "CanPublishRetailModules() noexcept {return false;}",
    )
    for k in keys:
        if k not in h:raise ValueError("Phase1829 native original source fastpath mismatch "+k)
    test=(root/"tests/test_original_server_dual_cache_gates_phase1829.cpp").read_text(
        encoding="utf-8")
    for term in (
         "TestBothSourceFastPaths()", "PresentCacheNeedsUnimplementedParser",
         "OriginalInvalidRepositoryName",
         "PreviouslyInitializedIsOriginalSuccess",
         "HostFilesystemUnavailable",
         "HostOptionalCallbackRejected",
         'scene.cache', 'modelsounds.cache'):
        if term not in test:
            raise ValueError("Phase1829 host regression missing "+term)
    return True
def audit(data):
    host_check()
    if hashlib.sha256(data).hexdigest()!=ORIGINAL_SERVER_SHA:
        raise ValueError("whole original owner 2006 server PE32 SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:raise ValueError("source server original image base mismatch")
    for va,(size,sha) in COMPLETE_METHODS.items():
        if hashlib.sha256(p.read(va,size)).hexdigest()!=sha:
            raise ValueError("complete original cache/Init method hash mismatch "+hex(va))
    assert p.read(0x223F0B4C,3)==b"rb\x00"
    assert p.read(0x223F0C20,4)==b"MOD\x00"
    for x in ORIGINAL_GATES:
        if rel32(p,x["call"],0xE8)!=x["wrapper"]:
            raise ValueError("original game init required cache BOOL gate target mismatch "+x["label"])
        if rel32(p,x["wrapper"]+5,0xE9)!=x["reader"]:
            raise ValueError("original ten-byte cache wrapper native JMP mismatch "+x["label"])
        source=p.read(x["owner"]+0x34,8)
        string_va,version=struct.unpack("<II",source)
        if p.read(string_va,len(x["label"])+1)!=x["label"].encode()+b"\x00":
            raise ValueError("original static repository filename changed "+x["label"])
        if version!=x["version"]:
            raise ValueError("original static repository file version changed "+x["label"])
        if p.read(x["owner"]+0x3C,2)!=b"\x00\x00":
            raise ValueError("original file-backed initialized/rebuild flags not zero")
        if p.dword(x["owner"]+0x40)!=0:
            raise ValueError("original optional callback static file-back field no longer zero")
        if p.read(x["reader"],15)!=bytes.fromhex(
            "81ec30020000568bf1807e3d00740a"):
            raise ValueError("reader initialized +0x3D early success guard changed")
        if p.read(x["reader"]+0x21,4)!=bytes.fromhex("c6463d01"):
            raise ValueError("reader original initialized flag timing changed")
        if p.read(x["openCall"],3)!=bytes.fromhex("ff5008"):
            raise ValueError("original VFileSystem012 vtable+0x08 Open invocation changed")
        if p.read(x["missingReturn"],16)!=bytes.fromhex(
            "c6463c015f5db0015e81c430020000c3"):
            raise ValueError("native original missing-cache success exit changed")
        if p.read(x["emptyReturn"]+15,2)!=bytes.fromhex("32c0"):
            raise ValueError("original invalid repository name false return changed")
    return {
        "whole_original_PE32":True,
        "entire_original_server_Init_sha256":True,
        "entire_original_cache_methods_authenticated":5,
        "cache_names":[x["label"] for x in ORIGINAL_GATES],
        "cache_versions":[x["version"] for x in ORIGINAL_GATES],
        "native_cache_initialized_flag_offset":"0x3D",
        "native_cache_needs_rebuild_flag_offset":"0x3C",
        "source_Open_method":"VFileSystem012 vtable+0x08 Open(name,rb,MOD)",
        "no_file_original_returns_true":True,
        "nonempty_file_original_parser_reconstructed":False,
        "retail_game_DLL_init_success":False,
    }
def self_test():
    assert host_check()
    assert len(ORIGINAL_GATES)==2 and len(COMPLETE_METHODS)==5
    assert ORIGINAL_GATES[0]["version"]==3 and ORIGINAL_GATES[1]["version"]==2
    try:audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "whole original" in str(exc)
    else:raise AssertionError("counterfeit 2006 server accepted")
    print("PASS Phase1829 source-genuine two 576B scene.cache/modelsounds.cache native BOOL fastpaths and +0x3D/+0x3C flags, fake original refused")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("--self-test or --server private original 2006 PE32 DLL")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1829 original owner two required source cache Bool gates:",
              audit(opt.server.read_bytes()))
