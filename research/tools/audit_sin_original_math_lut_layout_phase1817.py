#!/usr/bin/env python3
"""Phase1817 exact original 34,048-byte math table layout source audit.

Uses the corrected Phase1815 833B gamma loop/8 table original-source
auditor, Phase1814 49B sine source auditor and Phase1816 103B
exponent source auditor. Verifies their TEN original table intervals
cover 0x225800A8..0x225885A7 CONTIGUOUSLY with no overlap/hole.

--self-test never needs retail binaries; --server only reads owner's
unchanged original 2006 PE32 and never publishes bytes.
"""
import argparse
import hashlib
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE
import audit_sin_original_math_gamma_table_boundaries_phase1815 as gamma
import audit_sin_original_mathlib_sine_table_phase1814 as sine
import audit_sin_original_math_exponent_table_phase1816 as exponent

FIRST=0x225800A8
LAST_EXCLUSIVE=0x225885A8
IMAGE_BYTES=34048
ENTRIES=11776
SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
def source_layout():
    original=gamma.load_manifest()
    ranges=[]
    for loop in original["loops"]:
        for table in loop.get("stores",[loop]):
            start=gamma.va(table["first_written_va"])
            end=gamma.va(table["last_written_va"])+table["width_bytes"]
            assert end-start==loop["bound"]*table["width_bytes"]
            ranges.append((start,end,loop["bound"],"gamma",table["store_va"]))
    if len(ranges)!=8:
        raise ValueError("Phase1817 requires EIGHT original gamma arrays")
    ranges.append((0x225818A8,0x22581CA8,256,"sine","0x22268936"))
    ranges.append((0x22583CA8,0x225840A8,256,"exponent","0x2226CD8F"))
    ranges.sort()
    if len(ranges)!=10 or ranges[0][0]!=FIRST or ranges[-1][1]!=LAST_EXCLUSIVE:
        raise ValueError("10 original global arrays expected over exact 34KiB-ish span")
    for previous,current in zip(ranges,ranges[1:]):
        if previous[1]!=current[0]:
            raise ValueError("original math LUT gap or overlap at "+hex(current[0]))
    if sum(end-start for start,end,_,_,_ in ranges)!=IMAGE_BYTES:
        raise ValueError("original math LUT byte count mismatch")
    if sum(count for _,_,count,_,_ in ranges)!=ENTRIES:
        raise ValueError("original math LUT element count mismatch")
    root=Path(__file__).resolve().parents[2]
    h=(root/"include"/"sin_compat"/"original_math_lut_layout_phase1817.hpp").read_text(encoding="utf-8")
    keys=[
        "kFirstOriginalVA=0x225800A8u",
        "kLastExclusiveOriginalVA=0x225885A8u",
        "kTotalByteCount=0x8500u",
        "kExpectedWriteCount=11776u",
        "kGammaTableCount=8u",
        "kMathTableCount=10u",
        "CanPublishRetailModules() noexcept {return false;}",
    ]
    for key in keys:
        if key not in h:raise ValueError("Phase1817 host layout ABI key mismatch: "+key)
    for begin,end,_,_,_ in ranges:
        if f"0x{begin:08X}u" not in h or f"0x{end:08X}u" not in h:
            raise ValueError("host source interval missing "+hex(begin))
    return ranges

def audit(raw):
    ranges=source_layout()
    if hashlib.sha256(raw).hexdigest()!=SERVER_SHA:
        raise ValueError("unchanged original 2006 server PE32 SHA-256 mismatch")
    # Each subsidiary auditor independently authenticates its own
    # whole original function, source instruction operands, and caller.
    gamma_report=gamma.audit(raw)
    sine_report=sine.audit(raw)
    exponent_report=exponent.audit(raw)
    p=PE(raw)
    assert p.base==0x22000000
    assert p.read(0x2226D07D,7)==bytes.fromhex("d914b5a8445822")
    assert p.read(0x2226D08B,11)==bytes.fromhex("c704b5a84458220000803f")
    assert p.read(0x2226D0C7,6)==bytes.fromhex("8886a8045822")
    assert p.read(0x2226D0D0,6)==bytes.fromhex("81fe00100000")
    return {
        "whole_original_PE32":True,
        "gamma_833B_source":gamma_report["complete_original_gamma_helper_bytes"],
        "sine_49B_original_SHA256":sine_report["full_49B_sine_function_SHA256"],
        "exponent_103B_original_SHA256":exponent_report["full_103B_exponent_helper_sha256"],
        "gamma_tables":8,
        "sine_tables":1,
        "exponent_tables":1,
        "total_tables":len(ranges),
        "memory_first":hex(FIRST),
        "memory_last_inclusive":hex(LAST_EXCLUSIVE-1),
        "memory_bytes":IMAGE_BYTES,
        "source_element_writes":ENTRIES,
        "last_gamma_loop_dual_float_byte_output":True,
        "numeric_gamma_tables_implemented":False,
        "retail_modules_enabled":False,
    }

def self_test():
    ranges=source_layout()
    assert len([r for r in ranges if r[3]=="gamma"])==8
    assert ranges[-2][0]==0x225844A8
    assert ranges[-2][1]==0x225884A8
    assert ranges[-1][0]==0x225884A8
    assert len(ranges)==10
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "SHA-256 mismatch" in str(exc)
    else:
        raise AssertionError("counterfeit accepted")
    print("PASS Phase1817 corrected 8 gamma arrays + sine + exponent = 10 original global tables, 34,048 contiguous bytes, 11,776 writes and fake original rejection")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1817 exact original math LUT layout:",
              audit(opt.server.read_bytes()))
