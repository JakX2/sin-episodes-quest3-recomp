#!/usr/bin/env python3
"""Phase1843 source-only active class-list publication integration audit."""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "builder": SRC/"published_client_classes_phase1843.hpp",
    "witness": SRC/"init_witness_phase1828.c",
    "factory": SRC/"factory_proxy.c",
    "header": SRC/"init_witness_phase1828.h",
    "launcher": PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "hybrid": PC/"Invoke-OwnerSiNHybridBootPhase1831.ps1",
    "native": PC/"tests/test_native_init_witness_phase1828.c",
    "fake": PC/"tests/test_published_client_classes_phase1843.cpp",
    "cmake": PC/"CMakeLists.txt",
    "workflow": ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
EXPECTED={
    "builder": (
        "struct ClientPublishedImage final",
        "sin_phase1841::ClientClass32 nodes[sin_phase1841::kClients]",
        "dst.creator=old.creator",
        "dst.eventCreator=old.eventCreator",
        "dst.recvTable=old.recvTable",
        "old.recvTable",
        "cat::kRecvRoots[i].declaredProps",
        "ReadName",
        "ValidateClient",
        "out.ready=true",
    ),
    "witness": (
        "sin_phase1843_enable_published_client_classes(void)",
        "g_witness.retail_source_authenticated",
        "sin_phase1843::BuildClient(",
        "sin_phase1843::ValidateClient(",
        "client-published-class-list-built",
        "client-published-class-list-returned",
        "client-published-class-list-rejected",
        "result=(void*)&g_published_client_classes.nodes[0]",
    ),
    "factory": (
        "SIN_PC_PUBLISH_CLIENT_CLASSES",
        "sin_phase1843_enable_published_client_classes()",
        "client-published-class-list-armed",
    ),
    "header": (
        "sin_phase1843_enable_published_client_classes(void)",
        "sin_phase1843_enable_published_client_classes_test(void)",
    ),
    "launcher": (
        "[switch]$PublishClientClassList",
        "PublishClientClassList requires BuildOwnedNetworkTableRoots",
        "SIN_PC_PUBLISH_CLIENT_CLASSES",
        "ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED:",
        "OWNER_PROCESS_EXIT_STATUS:",
    ),
    "hybrid": (
        "[switch]$PublishClientClassList",
        "$params['PublishClientClassList']=$true",
    ),
    "native": (
        "TestPhase1843NativeLiveClientRegistry",
        "sin_phase1843_enable_published_client_classes_test()",
        "head[0].classId=77",
        "client-published-class-list-rejected",
    ),
    "fake": (
        "sin_phase1843::BuildClient(",
        "sin_phase1843::ValidateClient(",
        "sourceClone",
        "root.propCount",
        "node.eventCreator",
    ),
    "cmake": (
        "sin_phase1843_published_client_classes_test",
        "sin_phase1843_originalfree_active_191_class_publication",
    ),
    "workflow": (
        "test_published_client_classes_phase1843.cpp",
        "sin_phase1843_originalfree_active_191_class_publication",
        "audit_sin_published_client_classes_phase1843.py",
        "sin_phase1843_published_client_classes_test",
    ),
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        data=path.read_text(encoding="utf-8")
        for marker in EXPECTED[group]:
            if marker not in data:
                raise AssertionError(f"{group} missing {marker!r}")
    # Original server class getter must never be replaced with this
    # client's published metadata. The 1842 private roots stay private.
    src=FILES["witness"].read_text(encoding="utf-8")
    # Phase1844 may add a separately opted-in server registry; the
    # Phase1843 CLIENT getter must still return only client-owned nodes.
    client_getter=src.split("static void* __fastcall sin_client_get_all_classes_recompiled(",1)[1].split("static int __fastcall sin_client_get_sprite_size_recompiled(",1)[0]
    assert "g_published_server_classes.nodes[0]" not in client_getter
    assert "g_published_client_classes.nodes[0]" in client_getter
    # Phase1842 private roots may be built, but must never become engine pointers.
    assert "g_owned_client_recv_roots.roots[0]" not in src
    script=FILES["launcher"].read_text(encoding="utf-8")
    assert script.count("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED:")==1
    assert script.count("function Format-SiNOwnerExitDiagnostic {")==1
    # Phase1849 adds read-only aggregate property-link diagnostics to
    # the existing fail-closed launcher. Keep the script bounded while
    # preserving all legacy staging, engine-list and ID-mirror guards.
    assert len(script.splitlines())<1000
    print("PASS Phase1843 native source-only active 191-client-class publication gates, borrowed real network/creator pointers and owner diagnostics")

if __name__=="__main__":
    main()
