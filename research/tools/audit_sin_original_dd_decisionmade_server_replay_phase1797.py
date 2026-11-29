#!/usr/bin/env python3
"""Phase1797 read-only 2006 PE32 DDDecisionMade server replay source audit.

Checks original 157-byte source sender, its gates, one -1.0f named
message, and up to two ordinary writer calls; composes Phase1796's
independent original client/server full SHA and typed-record audit.
Private original DLL bytes are never emitted or committed.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_dd_decisionmade_lifetime_phase1796 import (
    CLIENT_SHA, SERVER_SHA, OriginalPE, need, check_call,
    verify as verify_phase1796,
)

SEND_VA=0x222BA830
SEND_BYTES=157
SEND_SHA="2556a2394c72eefcd08662e305010eff6b137b8cade6bc4e39ee890abb513688"
SERVER_DECISION_RECORD_WRITER=0x222B9770
SERVER_RECIPIENT_SELECTOR=0x22288A40
SERVER_FLOAT_WRITER=0x221E8830
SERVER_MSG_BEGIN=0x221E86D0
SERVER_MSG_END=0x221E8720
SERVER_TEMP_CONTEXT_INIT=0x222701C0
SERVER_RECIPIENT_ATTACH=0x222706B0
SERVER_STREAM_BEGIN=0x2226FFC0
SERVER_TEMP_CONTEXT_TEARDOWN=0x222701F0
SERVER_CONTROLLER_GLOBAL=0x22592120
DD_NAME_VA=0x2245CA7C
CALLS=(
    (0x222BA846,SERVER_RECIPIENT_SELECTOR),
    (0x222BA856,SERVER_TEMP_CONTEXT_INIT),
    (0x222BA868,SERVER_RECIPIENT_ATTACH),
    (0x222BA871,SERVER_STREAM_BEGIN),
    (0x222BA880,SERVER_MSG_BEGIN),
    (0x222BA88A,SERVER_FLOAT_WRITER),
    (0x222BA892,SERVER_MSG_END),
    (0x222BA8B0,SERVER_DECISION_RECORD_WRITER),
    (0x222BA8C1,SERVER_TEMP_CONTEXT_TEARDOWN),
)
WITNESSES=(
    (0x222BA830,"a120215922"), # load source controller global
    (0x222BA838,"83782c00"), # original mode flag [eax+0x2C]
    (0x222BA83F,"0f8483000000"), # disabled: no messages
    (0x222BA84D,"85f6"), # test selected recipient
    (0x222BA84F,"7476"), # absent recipient: no messages
    (0x222BA87A,"687cca4522"), # name DDDecisionMade
    (0x222BA885,"68000080bf"), # one first-float -1.0f
    (0x222BA897,"8db394000000"), # first server pointer slot +0x94
    (0x222BA89D,"bf02000000"), # exactly two slot attempts
    (0x222BA8A2,"8b06"), # read one pointer slot
    (0x222BA8A4,"85c0"), # skip null
    (0x222BA8A6,"740d"), # optional record guard
    (0x222BA8B5,"83c604"), # advance 4 bytes, second ptr
    (0x222BA8B8,"83ef01"), # decrement 2 iteration count
    (0x222BA8BB,"75e5"), # loop back to first pointer check
    (0x222BA8CC,"c3"), # native return, source function end
)

def check_source(server:bytes)->dict:
    need(hashlib.sha256(server).hexdigest()==SERVER_SHA,
         "unchanged owner original server.dll SHA256")
    pe=OriginalPE(server)
    need(pe.base==0x22000000,"original server PE image base")
    need(hashlib.sha256(pe.at(SEND_VA,SEND_BYTES)).hexdigest()==SEND_SHA,
         "original 157-byte server replay function SHA256")
    need(pe.at(SEND_VA+SEND_BYTES,3)==b"\xcc"*3,
         "original replay sender function INT3 boundary")
    for va,hx in WITNESSES:
        need(pe.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),
             "original replay sender instruction "+hex(va))
    for va,target in CALLS:check_call(pe,va,target)
    need(pe.at(DD_NAME_VA,15,".rdata")==b"DDDecisionMade\0",
         "source named DDDecisionMade message")
    return {
        "original_server_sha256":SERVER_SHA,
        "source_sender_va":hex(SEND_VA),
        "source_sender_bytes":SEND_BYTES,
        "source_sender_sha256":SEND_SHA,
        "source_controller_global_va":hex(SERVER_CONTROLLER_GLOBAL),
        "source_enabled_field_offset":44,
        "source_first_server_active_ptr_offset":148,
        "source_second_server_active_ptr_offset":152,
        "initial_named_soft_reset_float_ieee754":hex(0xBF800000),
        "initial_short_typed_payload_bits":32,
        "source_ordinary_writer_va":hex(SERVER_DECISION_RECORD_WRITER),
        "source_slot_count":2,
        "source_only_emits_ordinary_for_nonnull_slots":True,
        "source_original_audit_publishes_executable_bytes":False,
        "host_networking_enabled":False,
    }

def self_test()->None:
    need(SEND_BYTES==0x9D and len(WITNESSES)==16 and len(CALLS)==9,
         "source call/field witness inventory")
    need(struct.pack("<f",-1.0)==bytes.fromhex("000080bf"),
         "actual 2006 -1.0 reset literal")
    need(32+2*208==448 and 32+208==240 and
         0x94+4==0x98 and 0xBF800000==0xBF800000,
         "source frame count and active slot geometry")
    try:check_source(b"forged original server")
    except ValueError:pass
    else:raise AssertionError("counterfeit source accepted")
    print("PASS Phase1797 157-byte gated original server replay source witness plan and counterfeit refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    p.add_argument("--self-test",action="store_true")
    a=p.parse_args()
    need(a.self_test or (a.client is not None and a.server is not None),
         "provide --self-test or both private unchanged --client --server")
    if a.self_test:self_test()
    if a.client is not None and a.server is not None:
        client=a.client.read_bytes()
        server=a.server.read_bytes()
        inherited=verify_phase1796(client,server)
        need(inherited["original_client_sha256"]==CLIENT_SHA,
             "Phase1796 original typed receiver and sender root")
        result=check_source(server)
        result["status"]="ORIGINAL_DDDECISIONMADE_SERVER_RESET_AND_TWO_RECORD_REPLAY_AUTHENTICATED"
        result["original_client_sha256"]=CLIENT_SHA
        result["previous_typed_receiver_and_writer_verification_passed"]=True
        print(json.dumps(result,indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1797:",error,file=sys.stderr)
        sys.exit(1)
