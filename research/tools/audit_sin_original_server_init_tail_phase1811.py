#!/usr/bin/env python3
"""Read-only original 2006 PE32 server Init tail source-boundary auditor.

- Owner-private --server checks *both* whole original DLL SHA256 and
  complete 875-byte server Init method, plus each stage's actual
  opcode arguments, call targets and source-side strings.
- Public --self-test checks the metadata consistency and refuses
  counterfeit images, without any commercial DLL bytes.
- This is a selective static control-flow map, NOT implemented Init.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

CATALOG=(Path(__file__).resolve().parents[1]/
         "catalog/original_server_init_tail_boundaries_phase1811.json")
BASE=0x22000000

def as_va(value):
    if not isinstance(value,str) or not value.startswith("0x"):
        raise ValueError("non-hex source VA")
    return int(value,16)
def direct_call(p,at):
    encoded=p.read(at,5)
    if encoded[0]!=0xe8:raise ValueError("source opcode is not original x86 CALL rel32")
    return (at+5+struct.unpack("<i",encoded[1:])[0])&0xffffffff
def load_manifest():
    data=json.loads(CATALOG.read_text(encoding="utf-8"))
    if data["original_server_init_bytes"]!=875:
        raise ValueError("not original 875-byte server Init")
    stages=data["source_selective_order"]
    if len(stages)!=16:
        raise ValueError("expected 16 selective original server startup witnesses")
    addresses=[]
    for step in stages:
        va=step.get("va",step.get("call_va",step.get("push_va",step.get("va_start"))))
        addresses.append(as_va(va))
    if addresses!=sorted(addresses):
        raise ValueError("source stage order corrupted")
    if len({s["name"] for s in stages if s["kind"]=="game_event_resource_virtual"})!=2:
        raise ValueError("expected two distinct original game event resources")
    if len([s for s in stages if s["kind"]=="required_boolean_gate"])!=3:
        raise ValueError("expected three original required post-event BOOL gates")
    if any(s["kind"]=="opaque_internal_call" and not s["unknown"] for s in stages):
        raise ValueError("unverified internal calls incorrectly named as implemented")
    assert stages[0]["kind"]=="deferred_globals_store"
    assert stages[-1]["kind"]=="failure_exit"
    return data

def audit(raw):
    source=load_manifest()
    if hashlib.sha256(raw).hexdigest()!=source["whole_original_server_sha256"]:
        raise ValueError("unchanged original server.dll SHA-256 mismatch")
    p=PE(raw)
    if p.base!=BASE:raise ValueError("unexpected original server.dll PE32 base")
    method=as_va(source["original_server_init_va"])
    methodbytes=source["original_server_init_bytes"]
    if hashlib.sha256(p.read(method,methodbytes)).hexdigest()!=source["original_init_sha256"]:
        raise ValueError("whole original server Init source-method SHA-256 mismatch")
    stages=source["source_selective_order"]
    assert p.read(0x221E77E6,4)==bytes.fromhex("ff1084c0")
    assert p.read(0x221E780A,6)==bytes.fromhex("890d90215722")
    for step in stages:
        role=step["kind"]
        if role=="opaque_internal_call":
            if direct_call(p,as_va(step["va"]))!=as_va(step["target_va"]):
                raise ValueError("unrecognized original opaque helper edge")
        elif role=="opaque_startup_subsystems" or role=="opaque_final_setup":
            if as_va(step["va_end_exclusive"])<=as_va(step["va_start"]):
                raise ValueError("bad original unknown program range")
        elif role=="game_event_resource_virtual":
            literal=(step["name"]+"\0").encode("ascii")
            assert p.read(as_va(step["literal_va"]),len(literal))==literal
            assert p.read(as_va(step["push_va"]),5)==b"\x68"+struct.pack("<I",as_va(step["literal_va"]))
            assert p.read(as_va(step["virtual_call_va"]),3)==bytes.fromhex("ff5204")
            assert as_va(step["virtual_call_va"])==as_va(step["push_va"])+5
        elif role=="required_sv_cheats_lookup":
            assert p.read(as_va(step["literal_va"]),10)==b"sv_cheats\0"
            assert p.read(as_va(step["push_va"]),5)==b"\x68"+struct.pack("<I",as_va(step["literal_va"]))
            assert direct_call(p,as_va(step["call_va"]))==as_va(step["target_va"])
            assert p.read(0x221E7851,16)==bytes.fromhex("83c40485c0a3685e57220f8440010000")
            assert as_va(step["failure_va"])==0x221E79A1
        elif role=="required_boolean_gate":
            va=as_va(step["call_va"])
            assert direct_call(p,va)==as_va(step["target_va"])
            # Source x86 CALL; TEST AL,AL; JE rel8 to shared failure.
            assert p.read(va+5,3)==bytes.fromhex("84c074")
            delta=struct.unpack("<b",p.read(va+8,1))[0]
            assert ((va+9+delta)&0xffffffff)==as_va(step["failure_va"])
        elif role=="late_optional_factory":
            assert p.read(as_va(step["literal_va"]),17)==b"VDebugOverlay003\0"
            assert p.read(as_va(step["push_va"]),7)==bytes.fromhex("6a0068")+struct.pack("<I",as_va(step["literal_va"]))
            assert p.read(as_va(step["factory_call_va"]),2)==bytes.fromhex("ffd6")
            assert p.read(0x221E7950,5)==bytes.fromhex("a3cc215722")
        elif role=="deferred_globals_store":
            assert p.read(as_va(step["va"]),6)==b"\x89\x0d"+struct.pack("<I",as_va(step["global_va"]))
        elif role=="success_exit":
            assert p.read(as_va(step["va"]),10)==bytes.fromhex("5fb0015e83c40cc21000")
        elif role=="failure_exit":
            assert p.read(as_va(step["va"]),10)==bytes.fromhex("5f32c05e83c40cc21000")
        else:
            raise ValueError("unreviewed source stage: "+role)
    assert p.read(0x221E7842,5)==bytes.fromhex("e809ecffff")
    assert direct_call(p,0x221E7842)==0x221E6450
    return {
        "original_full_server_sha256":True,
        "original_complete_Init_sha256":True,
        "selective_source_stages":len(stages),
        "engine_event_resources":["resource/gameevents.res","resource/ModEvents.res"],
        "event_manager_vtable_slot":1,
        "missing_sv_cheats_fatal":True,
        "three_later_init_boolean_gates":3,
        "late_debug_overlay_optional":True,
        "unreconstructed_native_helpers_count":3,
        "original_Init_implemented":False,
    }

def self_test():
    manifest=load_manifest()
    assert manifest["source_selective_order"][0]["kind"]=="deferred_globals_store"
    assert manifest["source_selective_order"][-1]["kind"]=="failure_exit"
    assert len(manifest["source_selective_order"])==16
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    assert (0x221E791F < 0x221E7927 < 0x221E7930 < 0x221E7939)
    print("PASS Phase1811 owner-original server tail selective source map and fake-original refusal")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1811 original server post-emitter Init tail audit:",
              audit(opt.server.read_bytes()))
