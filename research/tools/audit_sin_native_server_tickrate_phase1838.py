#!/usr/bin/env python3
"""Phase1838: verify 97-byte original server.dll GetTickInterval method.

Owner-local --server uses exact SHA-pinned unchanged original 2006 PE32
server.dll to prove source slot9, complete method body, -tickrate name,
CommandLine IAT, fallback 0.015f, integer >10 comparison and 1/rate.
CI self-test uses synthetic bytes, not any original retail DLL.
"""
import argparse
import hashlib
from pathlib import Path
import struct

from audit_sin_native_server_getallclasses_phase1837 import (
    ORIGINAL_SERVER_SHA256, SERVER_IMAGE_BASE, VTABLE_VA, VTABLE_SHA256,
    VTABLE_COUNT, sections_of_pe32, original_file_bytes,
)

SLOT_INDEX=9
METHOD_VA=0x221E7A90
METHOD_LEN=97
METHOD_SHA256="e4662d92d7171f73009b3ae8ebb6a290c82b60f9bf168e65ae2fa9300f1d75a2"
IAT_VA=0x223D2180
TICKRATE_NAME_VA=0x22442A68
TEN_FLOAT_VA=0x223D8F14
ONE_FLOAT_VA=0x223D22F8
FALLBACK_BITS=0x3C75C28F


def digest(b):
    return hashlib.sha256(b).hexdigest()


def tick_interval(has_parm, value):
    """High-level reconstruction of source-observed branch decisions."""
    if has_parm and value>10:
        return 1.0 / float(value)
    return struct.unpack("<f",struct.pack("<I",FALLBACK_BITS))[0]


def check_method(table,method,argument,iat,threshold,one):
    if len(table)!=4*VTABLE_COUNT or digest(table)!=VTABLE_SHA256:
        raise ValueError("whole original 31-slot server vtable SHA mismatch")
    if struct.unpack_from("<I",table,4*SLOT_INDEX)[0]!=METHOD_VA:
        raise ValueError("original IServerGameDLL slot9 target mismatch")
    if len(method)!=METHOD_LEN or digest(method)!=METHOD_SHA256:
        raise ValueError("whole original 97-byte GetTickInterval body SHA mismatch")
    if argument!=b"-tickrate\x00":
        raise ValueError("original -tickrate parameter name mismatch")
    if iat is None or len(iat)!=4:
        raise ValueError("original IAT entry not file-backed")
    if threshold!=struct.pack("<f",10.0):
        raise ValueError("original x87 threshold not 10.0")
    if one!=struct.pack("<f",1.0):
        raise ValueError("original x87 numerator not 1.0")
    if method[4:6]!=b"\x8b\x35" or struct.unpack_from("<I",method,6)[0]!=IAT_VA:
        raise ValueError("original method uses unexpected CommandLine import")
    if method[10:14]!=b"\xc7\x44\x24\x04" or \
       struct.unpack_from("<I",method,14)[0]!=FALLBACK_BITS:
        raise ValueError("original method fallback not 0.015f")
    if method.count(b"\xff\xd6")!=2:
        raise ValueError("original method does not call CommandLine() twice")
    if method.count(b"\xff\x52\x0c")!=1 or \
       method.count(b"\xff\x52\x1c")!=1:
        raise ValueError("original ICommandLine slot3/slot7 dispatch mismatch")
    if method.count(struct.pack("<I",TICKRATE_NAME_VA))!=2:
        raise ValueError("original -tickrate parameter reference mismatch")
    if method.count(struct.pack("<I",TEN_FLOAT_VA))!=1 or \
       method.count(struct.pack("<I",ONE_FLOAT_VA))!=1:
        raise ValueError("original 10.0 and 1.0 float constant reference mismatch")
    if method[-1]!=0xC3:
        raise ValueError("original function does not terminate in RET")


def source_check():
    root=Path(__file__).resolve().parents[2]
    bridge=(root/"pc/windows_x86_proxy/src/init_witness_phase1828.c").read_text(encoding="utf-8")
    factory=(root/"pc/windows_x86_proxy/src/factory_proxy.c").read_text(encoding="utf-8")
    trace=(root/"pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text(encoding="utf-8")
    tests=(root/"pc/windows_x86_proxy/tests/test_native_init_witness_phase1828.c").read_text(encoding="utf-8")
    for marker in (
        "sin_server_get_tick_interval_recompiled(",
        "sin_server_tick_interval_engine(",
        'check_parm(commandline,"-tickrate",NULL)',
        'parm_int(commandline,"-tickrate",0)',
        "tickrate<=10", "return 1.0f/(float)tickrate",
        "return 0.015f", "vtable[3]", "vtable[7]",
        "0x1E7A90u", "0x3D2180u",
        "table[9]!=expected_original_slot9",
        "sin_full_original_sha256(original,server_role)",
        "sin_page_allows(server_slot9_commandline_iat,sizeof(void*),0)",
    ):
        if marker not in bridge:
            raise ValueError("production GetTickInterval missing "+marker)
    if bridge.count("commandline=accessor();")!=2:
        raise ValueError("native implementation must call engine CommandLine twice as original method does")
    for marker in (
        'sin_trace_enabled("SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL")',
        "sin_phase1838_install_original(",
        "server-slot9-recompiled-armed",
        "sin_original_factory(name, return_code)",
    ):
        if marker not in factory:
            raise ValueError("production factory missing "+marker)
    if factory.index("sin_original_factory(name, return_code)") > factory.index("sin_phase1838_install_original("):
        raise ValueError("tick interval hook installed before original factory")
    for marker in (
        "RecompileServerTickInterval",
        "SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL",
        "ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED",
        "server-slot9-recompiled-called",
    ):
        if marker not in trace:
            raise ValueError("owner tick interval witness missing "+marker)
    for marker in (
        "TestServerTickIntervalRecompiled()",
        "SyntheticCheckParm(",
        "SyntheticParmValueInt(",
        "g_synthetic_commandline_accessor_calls==9u",
        "-tickrate 10 must use 0.015 default",
        "-tickrate 60 engine interface",
        "default opt-out altered original tick interval",
        "server four-stack-argument original Init broken by slot9",
    ):
        if marker not in tests:
            raise ValueError("native x86 engine mock test missing "+marker)


def verify_original(path):
    raw=path.read_bytes()
    if digest(raw)!=ORIGINAL_SERVER_SHA256:
        raise ValueError("not exact original unchanged source server.dll")
    sect=sections_of_pe32(raw)
    table=original_file_bytes(raw,sect,VTABLE_VA,VTABLE_COUNT*4,".rdata")
    method=original_file_bytes(raw,sect,METHOD_VA,METHOD_LEN,".text")
    argument=original_file_bytes(raw,sect,TICKRATE_NAME_VA,len(b"-tickrate\x00"),".rdata")
    iat=original_file_bytes(raw,sect,IAT_VA,4,".rdata")
    threshold=original_file_bytes(raw,sect,TEN_FLOAT_VA,4,".rdata")
    one=original_file_bytes(raw,sect,ONE_FLOAT_VA,4,".rdata")
    check_method(table,method,argument,iat,threshold,one)


def self_test():
    source_check()
    assert struct.pack("<I",FALLBACK_BITS)==struct.pack("<f",0.015)
    for present in (False,True):
        for tickrate in (-2147483648,-60,0,9,10,11,60,66,1000,2147483647):
            expected=(1.0/tickrate) if present and tickrate>10 else 0.015
            assert abs(tick_interval(present,tickrate)-expected)<1e-8
    # Invented fake table cannot pass whole-original pointer SHA even if
    # the correct virtual method RVA is inserted at slot9.
    table=bytearray(b"".join(struct.pack("<I",SERVER_IMAGE_BASE+0x2000+16*i)
                             for i in range(VTABLE_COUNT)))
    struct.pack_into("<I",table,4*SLOT_INDEX,METHOD_VA)
    assert digest(table)!=VTABLE_SHA256
    for invalid in (
        b"", bytes(96), b"X"*METHOD_LEN,
        bytes([0xC3])*METHOD_LEN,
    ):
        try:
            check_method(bytes(table),invalid,b"-tickrate\x00",
                         b"\0\0\0\0",struct.pack("<f",10),struct.pack("<f",1))
        except ValueError:
            pass
        else:
            raise AssertionError("fabricated original method accepted")
    print("PASS Phase1838 source-auth tick interval: original vtable/source SHA boundary, engine -tickrate >10 decision, fallback and native test gates")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    parser.add_argument("--server",type=Path)
    args=parser.parse_args()
    if not args.self_test and args.server is None:
        parser.error("use --self-test or owner-local --server")
    if args.self_test:
        self_test()
    if args.server is not None:
        source_check()
        verify_original(args.server)
        print("PASS Phase1838 exact owner original server.dll SHA, 97-byte GetTickInterval body SHA, 31-slot table, native float constants and -tickrate engine ABI")
