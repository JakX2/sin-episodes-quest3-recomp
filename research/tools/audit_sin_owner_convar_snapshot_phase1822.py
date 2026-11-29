#!/usr/bin/env python3
"""Phase1822: verify owner-only source-authenticated server ConVar runtime snapshot.

Public CI self-test checks the owner's existing SHA-gated factory probe
has a new *read-only* original-server ConVar snapshot and refuses fake
retail DLL bytes. The PRIVATE --server option verifies whole original
server.dll SHA256 and three complete original x86 ConVar functions.

The Windows probe prints ONLY post-DllMain boolean/count metadata.
It never calls the original ConVar name, Register, sv_cheats lookup,
Init, or any unverified interface virtual method.
"""
import argparse
import hashlib
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
FUNCTIONS=(
    (0x2225BC00,54,"ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63"),
    (0x2225B350,36,"50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79"),
    (0x221E6450,35,"93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470"),
)
RVAS={
    "pending_convars_head":"0x57AC28u",
    "registration_accessor":"0x57AC2Cu",
    "engine_cvar_provider":"0x5721A0u",
    "game_event_manager":"0x5721C4u",
    "developer_cached_result":"0x571C58u",
    "sv_cheats_cached_result":"0x575E68u",
}
def probe_check():
    root=Path(__file__).resolve().parents[2]
    path=root/"research/tools/sin_win32_factory_probe_phase657.cpp"
    source=path.read_text(encoding="utf-8")
    head="bool inspect_server_convar_runtime_snapshot(HMODULE original_server)"
    end="// Phase664: owner-only read-only snapshot"
    if head not in source or end not in source:
        raise ValueError("Phase1822 original ConVar snapshot function missing")
    body=source.split(head,1)[1].split(end,1)[0]
    for label,addr in RVAS.items():
        if addr not in body:
            raise ValueError("missing original ConVar snapshot RVA "+label)
    keys=[
        'phase1822_convar_runtime_snapshot',
        '"read_ok"',
        '"list_truncated"',
        '"cycle_detected"',
        '"invalid_node_address"',
        '"node_next_unreadable"',
        "read_current_process_dword(",
        "called_original_convar_methods",
        "post_dllmain",
        "std::array<std::uint32_t,64> seen",
    ]
    for key in keys:
        if key not in body:
            raise ValueError("missing bounded read-only source snapshot key "+key)
    for prohibited in ("GetProcAddress(","CreateInterfaceFn(","LoadLibraryExA(",
                       "reinterpret_cast<GetNameFn>","VirtualCall(","__asm "):
        if prohibited in body:
            raise ValueError("owner read-only ConVar observer invokes unknown original code: "+prohibited)
    callsite='!inspect_server_convar_runtime_snapshot(module)'
    if source.count(callsite)!=1:
        raise ValueError("owner server snapshot must be invoked once only")
    if 'std::strcmp(spec.side,"server")==0 &&' not in source:
        raise ValueError("snapshot not restricted to owner server module")
    if "if(!retail_sha256(absolute.data(),spec.sha256))" not in source:
        raise ValueError("existing owner SHA256 load gate missing")
    if "LoadLibraryExA(absolute.data(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH)" not in source:
        raise ValueError("existing owner original Windows load path changed")
    if source.index("if(!retail_sha256(absolute.data(),spec.sha256))") > source.index(
        "LoadLibraryExA(absolute.data(),nullptr,LOAD_WITH_ALTERED_SEARCH_PATH)"):
        raise ValueError("owner original DLL loaded before SHA gate")
    return True
def audit(data):
    probe_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole original owner 2006 PE32 server SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("unexpected original server.dll image base")
    for addr,length,digest in FUNCTIONS:
        if hashlib.sha256(p.read(addr,length)).hexdigest()!=digest:
            raise ValueError("original complete ConVar method SHA256 mismatch "+hex(addr))
    return {
        "whole_original_server_sha256":True,
        "complete_original_convar_methods":3,
        "original_convar_global_rvas":list(RVAS.values()),
        "original_window_after_dllmain_not_after_init":True,
        "original_virtual_convar_invocations":0,
        "original_source_values_emitted":False,
    }
def self_test():
    assert probe_check()
    assert len(RVAS)==6
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1822 source SHA-pinned Windows owner probe ConVar snapshot, six original globals, 64-node bounded list and fake-retail refusal")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1822 original private ConVar runtime source metadata:",audit(opt.server.read_bytes()))
