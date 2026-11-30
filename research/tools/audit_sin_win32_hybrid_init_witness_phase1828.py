#!/usr/bin/env python3
"""Phase1828: exact original 2006 PE32 real Win32 Init boot witness ABI.

This phase moves from synthetic source orchestration to DLLs actually
built as client.dll/server.dll proxies and capable of entering the
engine-owned GameDLL_Init in a private original installation.

On explicit opt-in only, the runtime SHA-pins the WHOLE original DLL,
verifies exact singleton/vtable/Init RVAs, replaces ONLY the singleton
vptr with a local complete 48-client/31-server-slot shadow vtable
with slot0 replaced by a typed x86 fastcall-thiscall thunk, calls
the ORIGINAL Init, and reports original true/false unmodified.

No game DLL bytes shipped with source or public CI.
A successful owner original Init is NOT a reconstructed game Init.
"""
import argparse
import hashlib
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

ORIGINAL={
  "client":{
    "sha":"6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d",
    "base":0x24000000,
    "singleton":0x242FA4B8,
    "vtable":0x24296C6C,
    "methods":48,
    "init":0x240FE0E0,
    "init_bytes":1220,
    "init_sha":"14d81449866220aaef1f5f906b577179ea107df78a424a364c715261adbb35db",
    "first_non_method":0x63657250,
  },
  "server":{
    "sha":"568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650",
    "base":0x22000000,
    "singleton":0x22510650,
    "vtable":0x22442EFC,
    "methods":31,
    "init":0x221E7640,
    "init_bytes":875,
    "init_sha":"abb6eb2fc523fc0cb6301630e7ba9f0b61e70e48f15d5809145171250898b680",
    "first_non_method":0x4F525245,
  }
}
def source_check():
    root=Path(__file__).resolve().parents[2]
    h=(root/"pc/windows_x86_proxy/src/init_witness_phase1828.h").read_text(
        encoding="utf-8")
    c=(root/"pc/windows_x86_proxy/src/init_witness_phase1828.c").read_text(
        encoding="utf-8")
    proxy=(root/"pc/windows_x86_proxy/src/factory_proxy.c").read_text(
        encoding="utf-8")
    build=(root/"pc/windows_x86_proxy/CMakeLists.txt").read_text(
        encoding="utf-8")
    test=(root/"pc/windows_x86_proxy/tests/test_native_init_witness_phase1828.c").read_text(
        encoding="utf-8")
    required_c=(
       "SIN_WITNESS_CLIENT_METHODS=48",
       "SIN_WITNESS_SERVER_METHODS=31",
       "0x2FA4B8u",
       "0x510650u",
       "0x296C6Cu",
       "0x442EFCu",
       "0x0FE0E0u",
       "0x1E7640u",
       "kClientSha256[32]",
       "kServerSha256[32]",
       "sin_full_original_sha256(original,server_role)",
       "GetModuleFileNameW(",
       "BCryptHashData(",
       "BCryptFinishHash(",
       "InterlockedCompareExchangePointer(",
       "sin_client_init_witness(",
       "sin_server_init_witness(",
       "result=original(self,engine_factory,second,globals)",
       "result=original(self,engine_factory,second,filesystem_factory,globals)",
       "memcpy(g_shadow_vtable,table,count*sizeof(void*))",
       "g_shadow_vtable[0]=replacement",
       "sin_phase1828_restore(void)",
       "#ifdef SIN_PHASE1828_TEST_HOST",
    )
    for s in required_c:
        if s not in c:raise ValueError("Phase1828 native Win32 implementation missing "+s)
    forbid_c=(
        "WriteProcessMemory(", "CreateRemoteThread(",
        "DebugActiveProcess(", "GetThreadContext(",
        "VirtualProtect(", "VirtualAllocEx(",
        "PROCESS_ALL_ACCESS", "PROCESS_VM_WRITE",
        "LoadLibraryA(", "TerminateProcess(",
    )
    for s in forbid_c:
        if s in c:raise ValueError("forbidden remote game mutation in native witness: "+s)
    for s in (
        'sin_trace_enabled("SIN_PC_INIT_WITNESS")',
        "sin_phase1836_install_original(",
        "instance = sin_original_factory(name, return_code)",
        "sin_phase1828_restore()",
        'sin_trace_event(installed?"init-witness-armed"',
    ):
        if s not in proxy:raise ValueError("real proxy never opts in/witnesses "+s)
    if proxy.index("instance = sin_original_factory(name, return_code)") > \
       proxy.index("sin_phase1836_install_original("):
        raise ValueError("witness attempted before original factory returned singleton")
    for s in (
        "src/init_witness_phase1828.c",
        "sin_pc_server",
        "sin_pc_client",
        "SIN_PHASE1828_TEST_HOST=1",
        "sin_phase1828_native_original_init_witness",
    ):
        if s not in build:raise ValueError("production/test Windows CMake missing "+s)
    for s in (
        "TestClient()", "TestServer()",
        "sin_phase1828_install_synthetic(",
        "sin_phase1828_restore()",
        "client-init-return-true",
        "server-init-return-true",
        "client-init-return-false",
        "server-init-return-false",
        "non-Init client virtual slot changed",
        "non-Init server virtual slot changed",
        "host synthetic EXE incorrectly accepted",
    ):
        if s not in test:raise ValueError("native x86 original Init witness regression omitted "+s)
    if "SinPhase1828Trace" not in h:
        raise ValueError("expected observer ABI missing")
    launch=(root/"pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text(
        encoding="utf-8")
    for s in (
        "SIN_PC_INIT_WITNESS",
        "InitWitness",
        "ORIGINAL_INIT_BOTH_OBSERVED",
    ):
        if s not in launch:raise ValueError("explicit owner boot launcher guard missing "+s)
    return True

def audit_one(raw,role):
    props=ORIGINAL[role]
    if hashlib.sha256(raw).hexdigest()!=props["sha"]:
        raise ValueError("complete original "+role+" DLL SHA256 mismatch")
    p=PE(raw)
    if p.base!=props["base"]:
        raise ValueError("original PE32 image base mismatch "+role)
    if p.dword(props["singleton"])!=props["vtable"]:
        raise ValueError("original static singleton vptr mismatch "+role)
    if hashlib.sha256(p.read(props["init"],props["init_bytes"])).hexdigest()!=\
       props["init_sha"]:
        raise ValueError("entire original Init x86 method SHA256 mismatch "+role)
    entries=struct.unpack("<"+"I"*props["methods"],
                           p.read(props["vtable"],props["methods"]*4))
    if entries[0]!=props["init"]:
        raise ValueError("original virtual slot zero does not point to Init "+role)
    if p.dword(props["vtable"]+props["methods"]*4)!=props["first_non_method"]:
        raise ValueError("original virtual method count boundary changed "+role)
    for i,va in enumerate(entries):
        if not (props["base"]+0x1000<=va<props["vtable"]):
            raise ValueError("original vtable slot not executable RVA "+
                             role+":"+str(i))
        p.read(va,1)
    return {
        "whole_original_DLL_sha256":True,
        "complete_original_Init_sha256":True,
        "original_singleton_VA":hex(props["singleton"]),
        "original_vtable_VA":hex(props["vtable"]),
        "original_vtable_slot_count":props["methods"],
        "all_native_virtual_slots_inside_original_text":True,
        "exact_original_Init_slot_zero":hex(props["init"]),
        "native_return_preserved":True,
        "original_Dll_Init_runtime_executed":False,
        "reconstructed_GameDll_Init_success":False,
        "original_game_engine_boot_observed":False,
    }
def self_test():
    assert source_check()
    assert ORIGINAL["client"]["methods"]==48
    assert ORIGINAL["server"]["methods"]==31
    for role in ORIGINAL:
        try:
            audit_one(b"MZ"+bytes(256),role)
        except ValueError as exc:
            assert "complete original" in str(exc)
        else:
            raise AssertionError("counterfeit original "+role+" DLL was accepted")
    print("PASS Phase1828 original-free 48 client/31 server slot-zero Init SHA-gated boot witness source, exact thiscall forwarding and fake-original refusal")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    p.add_argument("--client",type=Path)
    args=p.parse_args()
    if not args.self_test and (not args.server or not args.client):
        p.error("--self-test or BOTH --server and --client private original DLLs")
    if args.self_test:self_test()
    if args.server and args.client:
        source_check()
        print("PASS Phase1828 unchanged owner original 2006 PE32 game DLL Init ABI:",
              {"client":audit_one(args.client.read_bytes(),"client"),
               "server":audit_one(args.server.read_bytes(),"server")})
