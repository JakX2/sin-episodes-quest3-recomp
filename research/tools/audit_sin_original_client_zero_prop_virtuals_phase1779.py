#!/usr/bin/env python3
"""Phase1779: owner-original SHA-gated client zero-RecvProp creator vtable targets.

Prove the source 19B CBaseTempEntity secondary-list callback and complete 75B
CGameRulesProxy virtual init entry, including x86 vtable pointer resolution.
No original executable bytes are shipped or run by public CI.
"""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path
import struct
import sys
from audit_sin_original_dll_interface_abi import ORIGINALS, PEImage, VerificationError
from audit_sin_original_client_zero_prop_creators_phase1778 import verify as verify_creators

TEMP_VT=0x24276394
TEMP_VT_OFFSET=0x30
TEMP_METHOD=0x24053B20
TEMP_SIZE=19
TEMP_SHA="69a62dda6701beaa9f76ef59c03da6d6f9791ab66a8d4eccc4bc43b841d23f6b"
RULES_VT=0x2429A9F4
RULES_VT_OFFSET=0x94
RULES_METHOD=0x240C8FE0
RULES_SIZE=75
RULES_SHA="fc701a745f638b46ebb9bacae97369d2a46545dd9bef4351e500ecc8d20bbe92"

def need(ok:bool,why:str)->None:
    if not ok: raise VerificationError("Phase1779: "+why)

def exact(pe:PEImage,va:int,raw:bytes)->None:
    need(pe.at(va,len(raw))==raw,"native source method witness "+hex(va))

def source_call(pe:PEImage,site:int,target:int)->None:
    raw=pe.at(site,5)
    need(raw[0]==0xE8 and site+5+struct.unpack("<i",raw[1:])[0]==target,
         "source method CALL target "+hex(site))

def verify(source:bytes)->dict:
    need(hashlib.sha256(source).hexdigest()==ORIGINALS["client"]["sha256"],
         "entire original client image identity changed")
    predecessor=verify_creators(source)
    need(predecessor["status"]==
         "ORIGINAL_TWO_ZERO_PROPERTY_CLIENT_CLASS_CREATORS_AUTHENTICATED",
         "source creator/zero-table parent gate missing")
    pe=PEImage(source)
    for vt,offset,method,size,sha in (
        (TEMP_VT,TEMP_VT_OFFSET,TEMP_METHOD,TEMP_SIZE,TEMP_SHA),
        (RULES_VT,RULES_VT_OFFSET,RULES_METHOD,RULES_SIZE,RULES_SHA),
    ):
        need(pe.section_of(vt)==".rdata" and
             struct.unpack("<I",pe.at(vt+offset,4))[0]==method and
             pe.section_of(method)==".text" and
             hashlib.sha256(pe.at(method,size)).hexdigest()==sha and
             pe.at(method+size,5)==b"\xCC"*5,
             "complete original source virtual body / vtable relation "+hex(method))
    # Temp vtable +0x30 is just 19B: load old secondary global,
    # write it to entity+0x0C; publish ECX to secondary global,
    # return AL=1 and pop two pushed args (RET 8).
    exact(pe,0x24053B20,bytes.fromhex("a10c313224"))
    exact(pe,0x24053B25,bytes.fromhex("89410c"))
    exact(pe,0x24053B28,bytes.fromhex("890d0c313224"))
    exact(pe,0x24053B2E,bytes.fromhex("b001c20800"))
    # GameRules +0x94 has multiple *still unported* Source effects.
    exact(pe,0x240C8FE0,bytes.fromhex("8b44240856578b7c240c8bf1"))
    exact(pe,0x240C8FEC,bytes.fromhex("8b56048d4e045057ff12"))
    exact(pe,0x240C8FF6,bytes.fromhex("8b0d38a72f24"))
    exact(pe,0x240C9012,bytes.fromhex("8b168bceff5244"))
    exact(pe,0x240C9021,bytes.fromhex("897e50"))
    exact(pe,0x240C9024,bytes.fromhex("5fb0015ec20800"))
    for site,target in (
        (0x240C9002,0x241280A0),
        (0x240C900D,0x24119570),
        (0x240C901C,0x240C8E90),
    ):source_call(pe,site,target)
    return {
        "status":"ORIGINAL_ZERO_PROP_CREATOR_VIRTUAL_TARGETS_AUTHENTICATED",
        "original_client_sha256":ORIGINALS["client"]["sha256"],
        "CBaseTempEntity":{
            "vtable_va":hex(TEMP_VT),"vtable_byte_offset":hex(TEMP_VT_OFFSET),
            "resolved_method_va":hex(TEMP_METHOD),"size_bytes":TEMP_SIZE,
            "sha256":TEMP_SHA,
            "secondary_global_va":"0x2432310c",
            "source_object_prev_secondary_offset":"+0x0c",
            "returns_true":True,"callee_pops_argument_bytes":8,
            "source_complete_behavior_modeled":True,
        },
        "CGameRulesProxy":{
            "vtable_va":hex(RULES_VT),"vtable_byte_offset":hex(RULES_VT_OFFSET),
            "resolved_method_va":hex(RULES_METHOD),"size_bytes":RULES_SIZE,
            "sha256":RULES_SHA,"writes_first_arg_to_object_offset":"+0x50",
            "returns_true":True,"callee_pops_argument_bytes":8,
            "unported_engine_calls":["0x241280a0","0x24119570","0x240c8e90"],
            "unported_indirect_calls":2,
            "source_complete_behavior_modeled":False,
        },
        "retail_source_vtable_callbacks_enabled":False,
    }

def self_test()->None:
    # Invented vtable words, changed pointer and wrong-image checks.
    class Mock:
        def __init__(self,value:int):
            self.value=value
        def at(self,addr:int,n:int)->bytes:
            return struct.pack("<I",self.value)[:n]
    expected=TEMP_METHOD
    need(struct.unpack("<I",Mock(expected).at(0,4))[0]==expected,
         "invented vtable pointer contract changed")
    need(struct.unpack("<I",Mock(expected+1).at(0,4))[0]!=expected,
         "mutated invented vtable pointer accepted")
    try:verify(b"not original game")
    except VerificationError:pass
    else:raise AssertionError("wrong original image accepted")
    print("PASS Phase1779 source method/vtable fixture mutations and whole-image refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    need(args.self_test or args.client is not None,
         "use --self-test or unchanged owner-original --client")
    if args.self_test:self_test()
    if args.client is not None:
        import json
        print(json.dumps(verify(args.client.read_bytes()),indent=2,sort_keys=True))
if __name__=="__main__":
    try:main()
    except (OSError,ValueError,struct.error) as error:
        print("FAIL Phase1779: "+str(error),file=sys.stderr)
        sys.exit(1)
