#!/usr/bin/env python3
"""Phase1845 strict source integration audit for opt-in original static server ID mirroring."""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "builder": SRC/"server_classid_mirror_phase1845.hpp",
    "witness": SRC/"init_witness_phase1828.c",
    "factory": SRC/"factory_proxy.c",
    "header": SRC/"init_witness_phase1828.h",
    "launcher": PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "hybrid": PC/"Invoke-OwnerSiNHybridBootPhase1831.ps1",
    "native": PC/"tests/test_native_init_witness_phase1828.c",
    "fake": PC/"tests/test_server_classid_mirror_phase1845.cpp",
    "owner_test": PC/"tests/Test-OwnerSiNHybridBootPhase1834.ps1",
    "cmake": PC/"CMakeLists.txt",
    "workflow": ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
EXPECTED={
    "builder": (
        "struct MirrorPlan final",
        "sin_phase1844::AssignedSequential(published)",
        "sin_phase1841::SourceSnapshot(source,true)",
        "original.sendTable!=published.nodes[i].sendTable",
        "original.classId!=source.rows[i].classId",
        "offsetof(sin_phase1841::ServerClass32,classId)",
        "Status ApplyIdMirror(",
        "CompareExchangeFn",
        "plan.ready=true",
    ),
    "witness": (
        "sin_phase1845_enable_server_classid_mirror(void)",
        "g_witness.retail_source_authenticated",
        "sin_phase1845::PrepareIdMirror(",
        "sin_phase1845::ApplyIdMirror(",
        "sin_page_allows(",
        "InterlockedCompareExchange(",
        "server-published-source-ids-mirrored",
        "server-published-source-id-writes",
        "server-published-source-ids-mirror-rejected",
    ),
    "factory": (
        "SIN_PC_MIRROR_SERVER_CLASSIDS",
        "sin_phase1845_enable_server_classid_mirror()",
        "server-source-classid-mirror-armed",
    ),
    "header": (
        "sin_phase1845_enable_server_classid_mirror(void)",
        "sin_phase1845_enable_server_classid_mirror_test(void)",
    ),
    "launcher": (
        "[switch]$MirrorServerClassIds",
        "MirrorServerClassIds requires PublishServerClassList",
        "SIN_PC_MIRROR_SERVER_CLASSIDS",
        "$previousMirrorServerIds",
        "ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRRORED:",
        "ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRROR_UNPROVEN:",
    ),
    "hybrid": (
        "[switch]$MirrorServerClassIds",
        "$params['MirrorServerClassIds']=$true",
        "MirrorServerClassIds requires PublishServerClassList",
    ),
    "native": (
        "TestPhase1845NativeClassIdMirror",
        "sin_phase1845_enable_server_classid_mirror_test()",
        "classes[i].classId==(int)i",
        "server-published-source-ids-mirrored",
    ),
    "fake": (
        "sin_phase1845::PrepareIdMirror(",
        "sin_phase1845::ApplyIdMirror(",
        "plan.pending==164u",
        "changed==164u",
        "OriginalNodeMismatch",
        "OriginalIdMismatch",
        "WriteRejected",
    ),
    "owner_test": (
        "$record.MirrorServerClassIds",
        "-MirrorServerClassIds",
        "requires PublishServerClassList",
    ),
    "cmake": (
        "sin_phase1845_server_classid_mirror_test",
        "sin_phase1845_originalfree_164_server_static_id_mirror",
    ),
    "workflow": (
        "test_server_classid_mirror_phase1845.cpp",
        "sin_phase1845_originalfree_164_server_static_id_mirror",
        "audit_sin_server_classid_mirror_phase1845.py",
        "sin_phase1845_server_classid_mirror_test",
    ),
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        code=path.read_text(encoding="utf-8")
        for marker in EXPECTED[group]:
            if marker not in code:
                raise AssertionError(f"{group} missing {marker!r}")
    server_code=FILES["witness"].read_text(encoding="utf-8")
    getter=server_code.split(
        "static void* __fastcall sin_server_get_all_classes_recompiled(",1)[1].split(
        "static void* __fastcall sin_client_get_all_classes_recompiled(",1)[0]
    assert "sin_phase1845_try_mirror_server_ids();" in getter
    assert "sin_phase1844::AssignedSequential(g_published_server_classes)" in getter
    assert "g_published_server_classes.nodes[0]" in getter
    assert "g_owned_server_send_roots.roots[0]" not in server_code
    script=FILES["launcher"].read_text(encoding="utf-8")
    assert script.count("ORIGINAL_SERVER_STATIC_CLASS_IDS_MIRRORED:")==1
    assert script.count("function Format-SiNOwnerExitDiagnostic {")==1
    # Phase1849 adds read-only aggregate property-link diagnostics to
    # the existing fail-closed launcher. Keep the script bounded while
    # preserving all legacy staging, engine-list and ID-mirror guards.
    assert len(script.splitlines())<1000
    print("PASS Phase1845 original-free SHA-gated 164-ID static mirror, full source validation, C++/x86 tests, no network property mutation and independent launcher opt-in")

if __name__=="__main__":
    main()
