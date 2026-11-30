#!/usr/bin/env python3
"""Phase1844 source-only 164-node native server publication integration audit."""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "builder": SRC/"published_server_classes_phase1844.hpp",
    "witness": SRC/"init_witness_phase1828.c",
    "factory": SRC/"factory_proxy.c",
    "header": SRC/"init_witness_phase1828.h",
    "launcher": PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "hybrid": PC/"Invoke-OwnerSiNHybridBootPhase1831.ps1",
    "native": PC/"tests/test_native_init_witness_phase1828.c",
    "fake": PC/"tests/test_published_server_classes_phase1844.cpp",
    "cmake": PC/"CMakeLists.txt",
    "workflow": ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
    "owner_test": PC/"tests/Test-OwnerSiNHybridBootPhase1834.ps1",
}
EXPECTED={
    "builder": (
        "struct ServerPublishedImage final",
        "sin_phase1841::ServerClass32 nodes[sin_phase1841::kServers]",
        "sin_phase1841::SourceSnapshot(source,true)",
        "dst.sendTable=old.sendTable",
        "dst.classId=old.classId",
        "dst.initialized=old.initialized",
        "cat::kSendRoots[i].declaredProps",
        "ReadName",
        "ValidateServer",
        "AssignedSequential",
        "out.ready=true",
    ),
    "witness": (
        "sin_phase1844_enable_published_server_classes(void)",
        "g_witness.retail_source_authenticated",
        "sin_phase1844::BuildServer(",
        "sin_phase1844::ValidateServer(",
        "server-published-class-list-built",
        "server-published-borrowed-sendtables",
        "server-published-class-list-returned",
        "server-published-class-list-rejected",
        "result=(void*)&g_published_server_classes.nodes[0]",
    ),
    "factory": (
        "SIN_PC_PUBLISH_SERVER_CLASSES",
        "sin_phase1844_enable_published_server_classes()",
        "server-published-class-list-armed",
    ),
    "header": (
        "sin_phase1844_enable_published_server_classes(void)",
        "sin_phase1844_enable_published_server_classes_test(void)",
    ),
    "launcher": (
        "[switch]$PublishServerClassList",
        "PublishServerClassList requires BuildOwnedNetworkTableRoots",
        "SIN_PC_PUBLISH_SERVER_CLASSES",
        "ORIGINAL_SERVER_OWN_CLASS_LIST_ENGINE_RETURNED:",
        "$previousPublishedServer",
    ),
    "hybrid": (
        "[switch]$PublishServerClassList",
        "$params['PublishServerClassList']=$true",
    ),
    "native": (
        "TestPhase1844NativeLiveServerRegistry",
        "sin_phase1844_enable_published_server_classes_test()",
        "server-published-assigned-ids-observed",
        "server-published-class-list-rejected",
    ),
    "fake": (
        "sin_phase1844::BuildServer(",
        "sin_phase1844::ValidateServer(",
        "sin_phase1844::AssignedSequential(",
        "totalProps==858u",
        "sourceClone",
        "root.propCount",
    ),
    "cmake": (
        "sin_phase1844_published_server_classes_test",
        "sin_phase1844_originalfree_active_164_server_class_publication",
    ),
    "workflow": (
        "test_published_server_classes_phase1844.cpp",
        "sin_phase1844_originalfree_active_164_server_class_publication",
        "audit_sin_published_server_classes_phase1844.py",
        "sin_phase1844_published_server_classes_test",
    ),
    "owner_test": (
        "$record.PublishServerClassList",
        "-PublishServerClassList",
    ),
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        src=path.read_text(encoding="utf-8")
        for marker in EXPECTED[group]:
            if marker not in src:
                raise AssertionError(f"{group} missing {marker!r}")
    code=FILES["witness"].read_text(encoding="utf-8")
    server_getter=code.split(
        "static void* __fastcall sin_server_get_all_classes_recompiled(",1)[1].split(
        "static void* __fastcall sin_client_get_all_classes_recompiled(",1)[0]
    client_getter=code.split(
        "static void* __fastcall sin_client_get_all_classes_recompiled(",1)[1].split(
        "static int __fastcall sin_client_get_sprite_size_recompiled(",1)[0]
    assert "g_published_server_classes.nodes[0]" in server_getter
    assert "g_published_client_classes.nodes[0]" not in server_getter
    assert "g_published_client_classes.nodes[0]" in client_getter
    assert "g_published_server_classes.nodes[0]" not in client_getter
    assert "g_owned_server_send_roots.roots[0]" not in code
    assert "g_owned_client_recv_roots.roots[0]" not in code
    script=FILES["launcher"].read_text(encoding="utf-8")
    assert script.count("ORIGINAL_SERVER_OWN_CLASS_LIST_ENGINE_RETURNED:")==1
    assert script.count("function Format-SiNOwnerExitDiagnostic {")==1
    # Phase1849 adds read-only aggregate property-link diagnostics to
    # the existing fail-closed launcher. Keep the script bounded while
    # preserving all legacy staging, engine-list and ID-mirror guards.
    assert len(script.splitlines())<1000
    print("PASS Phase1844 original-free source audit: isolated 164-node server publication, SHA gate, borrowed SendTables, own ID storage, source fallback and launcher opt-in")

if __name__=="__main__":
    main()
