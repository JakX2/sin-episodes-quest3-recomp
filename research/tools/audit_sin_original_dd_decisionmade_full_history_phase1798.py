#!/usr/bin/env python3
"""Phase1798 original PE32 DDDecisionMade full history synchronization audit.

Read-only: authenticates original 371-byte server sender, all source
control messages, history/active two-slot split, ascending older
writer calls, descending newest inline field serialization, and
Phase1796/1797 separately SHA-verified ordinary/quick handlers.
No original binary bytes are included in GitHub or public CI.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
from audit_sin_original_dd_decisionmade_server_replay_phase1797 import (
    CLIENT_SHA, SERVER_SHA, OriginalPE, need, check_call,
    check_source as verify_quick_sender,
)
from audit_sin_original_dd_decisionmade_lifetime_phase1796 import (
    verify as verify_receiver,
)

SEND_VA=0x222BB270
SEND_BYTES=371
SEND_SHA="dc237ce06fb34c558765ec3ed7e2e616347f65f41cc4b983cbf6f1ad6a7a94d5"
DD_NAME_VA=0x2245CA7C
SIGNED16_WRITER=0x221E87A0
FLOAT_WRITER=0x221E8830
MESSAGE_BEGIN=0x221E86D0
MESSAGE_END=0x221E8720
ORDINARY_WRITER=0x222B9770
ORIGINAL_HEAP_CONTEXT_INIT=0x222701C0
ORIGINAL_HEAP_CONTEXT_FINI=0x222701F0
ORIGINAL_RECIPIENT=0x22288A40
ORIGINAL_RECIPIENT_ATTACH=0x222706B0
ORIGINAL_STREAM_INIT=0x2226FFC0
CALLS=(
    (0x222BB286,ORIGINAL_RECIPIENT),
    (0x222BB29B,ORIGINAL_HEAP_CONTEXT_INIT),
    (0x222BB2AD,ORIGINAL_RECIPIENT_ATTACH),
    (0x222BB2B6,ORIGINAL_STREAM_INIT),
    (0x222BB2C5,MESSAGE_BEGIN),
    (0x222BB2CF,FLOAT_WRITER),
    (0x222BB2D7,MESSAGE_END),
    (0x222BB31A,ORDINARY_WRITER),
    (0x222BB330,MESSAGE_BEGIN),
    (0x222BB33A,FLOAT_WRITER),
    (0x222BB342,MESSAGE_END),
    (0x222BB377,MESSAGE_BEGIN),
    (0x222BB37F,FLOAT_WRITER),
    (0x222BB388,SIGNED16_WRITER),
    (0x222BB391,SIGNED16_WRITER),
    (0x222BB39A,SIGNED16_WRITER),
    (0x222BB3A3,FLOAT_WRITER),
    (0x222BB3AC,FLOAT_WRITER),
    (0x222BB3B5,FLOAT_WRITER),
    (0x222BB3BE,FLOAT_WRITER),
    (0x222BB3C6,MESSAGE_END),
    (0x222BB3D6,ORIGINAL_HEAP_CONTEXT_FINI),
)
WITNESSES=(
    (0x222BB270,"a120215922"), # original controller ptr
    (0x222BB278,"83782c00"), # source gate enabled field +0x2C
    (0x222BB27F,"0f8459010000"), # skip disabled
    (0x222BB28D,"85f6"), # recipient nonnull
    (0x222BB28F,"0f8448010000"), # skip no recipient
    (0x222BB2BF,"687cca4522"), # DDDecisionMade name literal
    (0x222BB2CA,"68000000c0"), # -2.0f destructive reset
    (0x222BB2DE,"39bb94000000"), # source active ptr #1 +0x94
    (0x222BB2EB,"83bb9800000000"), # source active ptr #2 +0x98
    (0x222BB2F7,"8baba8000000"), # source history count +0xA8
    (0x222BB2FD,"2bef"), # olderCount = total-activeCount
    (0x222BB301,"85ed"), # test positive olderCount
    (0x222BB303,"7e21"), # skip older loop if <=0
    (0x222BB305,"8b939c000000"), # source array pointer +0x9C
    (0x222BB30B,"8b04b2"), # history[i] pointer
    (0x222BB310,"740d"), # skip null history pointer
    (0x222BB322,"3bf5"), # ascending older index
    (0x222BB324,"7cdf"), # back to older array loop
    (0x222BB32A,"687cca4522"), # second named DDDecisionMade
    (0x222BB335,"68000080bf"), # soft reset -1.0f
    (0x222BB347,"8bb3a8000000"), # total count for newest
    (0x222BB34D,"83ee01"), # reverse index count-1
    (0x222BB352,"2bef"), # EBP = (count-1)-activeCount
    (0x222BB354,"3bf5"), # compare descending bound
    (0x222BB356,"7e7a"), # if no actives, no newest loop
    (0x222BB360,"8b939c000000"), # history ptr for newest
    (0x222BB366,"8b3cb2"), # list[index] pointer in DESC order
    (0x222BB369,"85ff"), # skip null
    (0x222BB36B,"745e"), # null branch
    (0x222BB371,"687cca4522"), # third named DDDecisionMade
    (0x222BB3CB,"83ee01"), # reverse index decrement
    (0x222BB3CE,"3bf5"), # compare reverse lower bound
    (0x222BB3D0,"7f8e"), # descend until bound
    (0x222BB3E2,"c3"), # source return
)

def check_source(server:bytes)->dict:
    need(hashlib.sha256(server).hexdigest()==SERVER_SHA,
         "unchanged owner original server.dll SHA256")
    pe=OriginalPE(server)
    need(pe.base==0x22000000,"server PE image base")
    need(hashlib.sha256(pe.at(SEND_VA,SEND_BYTES)).hexdigest()==SEND_SHA,
         "complete 371-byte original full history sender SHA")
    need(pe.at(SEND_VA+SEND_BYTES,8)==b"\xcc"*8,
         "native source INT3 function boundary")
    for va,hx in WITNESSES:
        need(pe.at(va,len(bytes.fromhex(hx)))==bytes.fromhex(hx),
             "original full history branch/member opcode "+hex(va))
    for va,target in CALLS:check_call(pe,va,target)
    need(pe.at(DD_NAME_VA,15,".rdata")==b"DDDecisionMade\0",
         "original named user message")
    return {
        "status":"ORIGINAL_SERVER_DDDECISIONMADE_FULL_HISTORY_REPLAY_AUTHENTICATED",
        "source_full_replay_va":hex(SEND_VA),
        "source_full_replay_bytes":SEND_BYTES,
        "source_full_replay_sha256":SEND_SHA,
        "source_gate_controller_offset":44,
        "source_server_active_ptr_offsets":[148,152],
        "source_server_history_array_offset":156,
        "source_server_history_count_offset":168,
        "source_first_hard_reset":"-2.0 float32",
        "source_after_older_soft_reset":"-1.0 float32",
        "older_history_order":"ascending 0..(count-activeSlots-1)",
        "newest_history_order":"descending (count-1)..(count-activeSlots)",
        "source_null_history_pointers_skipped":True,
        "source_inline_newest_typed_writer_order":"f32,s16,s16,s16,f32,f32,f32,f32",
        "source_receiver_actual_bitstream_decoder_recreated":False,
        "retail_networking_enabled":False,
    }

def self_test()->None:
    need(SEND_BYTES==0x173 and len(WITNESSES)>=30 and len(CALLS)==22,
         "source original 371-byte audit witness geometry")
    need(struct.pack("<f",-2.0)==bytes.fromhex("000000c0") and
         struct.pack("<f",-1.0)==bytes.fromhex("000080bf"),
         "both original IEEE754 full/soft reset literals")
    need(64+4*208==896 and 64+0*208==64 and 0x94+4==0x98,
         "two-reset and source active/history size geometry")
    try:check_source(b"fake original server")
    except ValueError:pass
    else:raise AssertionError("counterfeit source accepted")
    print("PASS Phase1798 original-free 371-byte -2/older/-1/reverse-newest full-history source witness plan and counterfeit refusal")

def main()->None:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--client",type=Path)
    p.add_argument("--server",type=Path)
    p.add_argument("--self-test",action="store_true")
    a=p.parse_args()
    need(a.self_test or (a.client is not None and a.server is not None),
         "provide --self-test or unchanged private --client and --server")
    if a.self_test:self_test()
    if a.client is not None and a.server is not None:
        client=a.client.read_bytes()
        server=a.server.read_bytes()
        prior=verify_receiver(client,server)
        quick=verify_quick_sender(server)
        need(prior["original_client_sha256"]==CLIENT_SHA and
             quick["source_sender_sha256"],"prior source roots")
        report=check_source(server)
        report["original_client_sha256"]=CLIENT_SHA
        report["original_server_sha256"]=SERVER_SHA
        report["phase1796_typed_receiver_and_writer_verified"]=True
        report["phase1797_quick_replay_verified"]=True
        print(json.dumps(report,indent=2,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,UnicodeError,struct.error) as error:
        print("FAIL Phase1798:",error,file=sys.stderr)
        sys.exit(1)
