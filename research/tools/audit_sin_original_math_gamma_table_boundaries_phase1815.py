#!/usr/bin/env python3
"""Read-only original 2006 PE32 833B gamma helper loop-boundary audit.

Phase1817 correction: the fifth loop writes BOTH 4096 float32 and
4096 uint8 entries. The corrected original source has EIGHT tables.

Original server.dll entire SHA256 and complete 833B function hash are
required before interpreting source loop table VAs, sizes, original
x87 store opcodes and 7 downstream rel32 calls. No proprietary
game executable bytes or original code are published.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

CATALOG=(Path(__file__).resolve().parents[1]/
         "catalog/original_math_gamma_table_boundaries_phase1815.json")
def va(value):
    if not isinstance(value,str) or not value.startswith("0x"):
        raise ValueError("invalid original VA")
    return int(value,16)
def direct_call(p,address):
    encoded=p.read(address,5)
    if encoded[0]!=0xe8:raise ValueError("not original x86 CALL rel32")
    return (address+5+struct.unpack("<i",encoded[1:])[0])&0xffffffff
def load_manifest():
    data=json.loads(CATALOG.read_text(encoding="utf-8"))
    if data["provenance"]["source_function_bytes"]!=833 or len(data["loops"])!=5:
        raise ValueError("original gamma helper length/loop count mismatch")
    expected_bounds=[256,1024,256,1024,4096]
    intervals=[]
    for i,loop in enumerate(data["loops"]):
        if loop["bound"]!=expected_bounds[i]:
            raise ValueError("original gamma loop count mismatch")
        if "stores" in loop:
            stores=loop["stores"]
            if not ((i==2 and len(stores)==3) or (i==4 and len(stores)==2)):
                raise ValueError("expected three 256-float or two 4096 float/byte tables")
        else:
            stores=[loop]
        for table in stores:
            width=table["width_bytes"]
            base=va(table["base_va"])
            first=loop["first_index"]
            last=loop["last_index"]
            expected_first=base+first*width
            expected_last=base+last*width
            if (va(table["first_written_va"])!=expected_first or
                va(table["last_written_va"])!=expected_last or
                last-first+1!=loop["bound"] or width not in (1,4)):
                raise ValueError("invalid original table source label or width")
            intervals.append((expected_first,expected_last+width))
    intervals.sort()
    for previous,next_one in zip(intervals,intervals[1:]):
        if previous[1]>next_one[0]:
            raise ValueError("original research table intervals unexpectedly overlap")
    if len(intervals)!=8:
        raise ValueError("expected 8 distinct original source gamma tables")
    if data["loops"][3]["first_index"]!=1 or data["loops"][3]["last_index"]!=1024:
        raise ValueError("source 1-based DWORD gamma table indexing lost")
    return data

def expected_store_opcode(table):
    address=va(table["base_va"])
    width=table["width_bytes"]
    if width==1:
        return bytes.fromhex("8886")+struct.pack("<I",address)
    if table["store_va"]=="0x2226D07D":
        return bytes.fromhex("d914b5")+struct.pack("<I",address)
    if table["store_va"] in ("0x2226CF77","0x2226CF8D","0x2226CFA3"):
        return bytes.fromhex("d91cb5")+struct.pack("<I",address)
    return bytes.fromhex("8904b5")+struct.pack("<I",address)

def audit(raw):
    data=load_manifest()
    if hashlib.sha256(raw).hexdigest()!=data["provenance"]["server_sha256"]:
        raise ValueError("whole original server.dll SHA-256 mismatch")
    pe=PE(raw)
    if pe.base!=va(data["provenance"]["image_base"]):
        raise ValueError("unexpected original PE32 server image base")
    source=va(data["provenance"]["source_gamma_function_va"])
    n=data["provenance"]["source_function_bytes"]
    if hashlib.sha256(pe.read(source,n)).hexdigest()!=data["provenance"]["source_function_sha256"]:
        raise ValueError("original 833-byte gamma Init method SHA256 mismatch")
    parent_va=va(data["provenance"]["parent_math_helper_va"])
    parent_sha=data["provenance"]["parent_math_helper_sha256"]
    if hashlib.sha256(pe.read(parent_va,391)).hexdigest()!=parent_sha:
        raise ValueError("original 391-byte parent source SHA256 mismatch")
    if direct_call(pe,va(data["provenance"]["caller_va"]))!=source:
        raise ValueError("original parent Math gamma call target changed")
    for loop in data["loops"]:
        count=loop["bound"]
        comparison=va(loop["compare_va"])
        assert pe.read(comparison,2)==bytes.fromhex("81fe")
        assert struct.unpack("<I",pe.read(comparison+2,4))[0]==count
        stores=loop.get("stores",[loop])
        for table in stores:
            callsite=va(table["store_va"])
            op=expected_store_opcode(table)
            assert pe.read(callsite,len(op))==op,(
                "original x87 gamma table store instruction mismatch: "+
                hex(callsite))
    # Phase1817: this FIRST gamma float FST has a subsequent source
    # clamp overwrite when the calculated intensity exceeds 1.0.
    # The second output of the SAME loop is a 4096-byte color LUT.
    assert pe.read(0x2226D07D,7)==bytes.fromhex("d914b5a8445822")
    assert pe.read(0x2226D08B,11)==bytes.fromhex("c704b5a84458220000803f")
    assert pe.read(0x2226D0C7,6)==bytes.fromhex("8886a8045822")
    # One original gamma DWORD table increments the pointer INDEX
    # before the output store, as in Phase1814's sine x87 loop.
    assert pe.read(0x2226CFED,3)==bytes.fromhex("83c601")
    assert pe.read(0x2226D012,7)==bytes.fromhex("8904b5a41c5822")
    # Original x87 control-word rounding is explicitly modified
    # before integer conversion. It cannot be replaced with plain
    # host std::pow without auditing rounding and clamp behavior.
    for address in (0x2226CE43,0x2226CF03,0x2226CFE9):
        assert pe.read(address,4) in (
            bytes.fromhex("d97c2428"),bytes.fromhex("d97c2430"))
    for link in data["dependencies"]:
        target=va(link["target_va"])
        calls=list(link.get("callsites",[]))
        if "callsite_va" in link:calls.append(link["callsite_va"])
        for call in calls:
            if direct_call(pe,va(call))!=target:
                raise ValueError("original downstream x87 function call changed")
        if "source_function_sha256" in link:
            fn=pe.read(target,link["source_function_bytes"])
            if hashlib.sha256(fn).hexdigest()!=link["source_function_sha256"]:
                raise ValueError("original 103-byte gamma finalizer method hash mismatch")
    assert pe.read(va(data["boundaries"]["original_ret_va"]),2)==b"\xc3\xcc"
    return {
        "whole_original_server_sha256":True,
        "complete_original_gamma_helper_bytes":n,
        "exact_original_loops":5,
        "distinct_original_lookup_tables":8,
        "source_table_lengths":[x["bound"] for x in data["loops"]],
        "one_based_1024_dword_table":True,
        "phase1817_final_loop_has_two_outputs":True,
        "final_4096_float_source_range":"0x225844A8..0x225884A7",
        "original_pow_like_edges":7,
        "original_additional_gamma_helper_edges":1,
        "numerically_reconstructed":False,
        "game_engine_booted":False,
    }

def self_test():
    data=load_manifest()
    assert data["loops"][3]["first_index"]==1
    assert len(data["dependencies"][0]["callsites"])==7
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1817 corrected 833B gamma helper 5 loops/8 tables and fake-original rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1815 original server 833B gamma table loop audit:",audit(opt.server.read_bytes()))
