#!/usr/bin/env python3
"""Phase1840 original-free source audit: external read-only server class-ID lifecycle.

Existing original SHA-pinned research Phase1782 establishes that the Source
2006 engine assigns ServerClass+0x0C IDs *after* obtaining server class head.
Phase1839 owner real game first-call saw 164 exact names but nonsequential
IDs. The Phase1840 Win32 observer reads them independently *later* and
requires two stable complete snapshots to declare post-assignment.
"""
import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "pc/windows_x86_proxy/src"
TESTS = ROOT / "pc/windows_x86_proxy/tests"
WORKFLOW = ROOT / ".github/workflows/sin-owner-windows-boot-state-phase1831.yml"


def require(content, markers, desc):
    for marker in markers:
        if marker not in content:
            raise AssertionError(f"{desc} missing {marker!r}")


def self_test():
    header = (SRC / "server_class_id_lifecycle_phase1840.hpp").read_text()
    observer = (SRC / "owner_server_class_id_observer_phase1840.cpp").read_text()
    script = (ROOT / "pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text()
    hybrid = (ROOT / "pc/windows_x86_proxy/Invoke-OwnerSiNHybridBootPhase1831.ps1").read_text()
    native = (TESTS / "test_server_class_id_lifecycle_phase1840.cpp").read_text()
    mock = (TESTS / "Test-OwnerSiNHybridBootPhase1834.ps1").read_text()
    cmake = (ROOT / "pc/windows_x86_proxy/CMakeLists.txt").read_text()
    workflow = WORKFLOW.read_text()

    require(header, (
        "Stage::SequentialAfterAssignment",
        "Stage::NotYetSequentialOrUnknown",
        "Stage::CatalogMismatch",
        "snapshot.count==sin_phase1839::kSourceServerCount",
        "snapshot.orderedNameHash==sin_phase1839::kSourceServerNameHash",
        "id==static_cast<std::int32_t>(i)",
        "a.mismatchedIds==0u",
    ), "pure postassignment verdict")
    require(observer, (
        "PROCESS_VM_READ | PROCESS_QUERY_INFORMATION",
        "CreateToolhelp32Snapshot(",
        "TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32",
        'L"sin_original_server.dll"',
        'actual!=expected',
        "0x589050u",
        "ReadProcessMemory(",
        "sin_phase1839::Capture(",
        "sin_phase1840::Examine(",
        "consecutiveComplete>=2u",
        "SERVER_CLASSID_POST_ASSIGNMENT_CONFIRMED:",
        "SERVER_CLASSID_POST_ASSIGNMENT_UNPROVEN:",
        "SERVER_CLASSID_OBSERVER_REFUSED:",
    ), "external class-ID observer")
    # These are absolutely forbidden in the external read-only observer.
    for forbidden in (
        "WriteProcessMemory(", "PROCESS_ALL_ACCESS", "PROCESS_VM_WRITE",
        "PROCESS_CREATE_THREAD", "CreateRemoteThread(", "VirtualAllocEx(",
        "VirtualProtectEx(", "SuspendThread(", "TerminateProcess(",
        "SetThreadContext(", "DebugActiveProcess(", "LoadLibraryW(",
        "ReadFile(", "fopen(", "ofstream", "CreateFileW("
    ):
        if forbidden in observer:
            raise AssertionError("owner metadata observer has forbidden mutating/file IO API: " + forbidden)
    require(script, (
        "ObservePostAssignmentServerClassIds",
        "CaptureClassRegistry",
        "ObserveEngineModules",
        "sin_phase1840_server_classid_observer.exe",
        "PHASE1840_SERVER_CLASSID_MONITOR:",
        "SERVER_CLASSID",  # invoked as source executable output
        "originalServer = Join-Path $bin 'sin_original_server.dll'",
    ), "owner startup monitor")
    require(hybrid, (
        "ObservePostAssignmentServerClassIds",
        "params['ObservePostAssignmentServerClassIds']=$true",
        "requires CaptureClassRegistry",
    ), "hybrid launcher propagation")
    require(mock, (
        "ObservePostAssignmentServerClassIds",
        "observation bypassed pre-staging prerequisites",
        "observation accepted missing module observation",
    ), "owner no-staging mock")
    require(native, (
        "Stage::NotYetSequentialOrUnknown", "Stage::SequentialAfterAssignment",
        "Stage::CatalogMismatch", "92u", "163u", "164u",
        "s->sourceManifestMatches=false",
        "s->orderedNameHash^=1",
    ), "synthetic staged ID regression")
    require(cmake, (
        "sin_phase1840_server_classid_observer",
        "src/owner_server_class_id_observer_phase1840.cpp",
        "sin_phase1840_server_classid_lifecycle_test",
        "sin_phase1840_postassignment_server_classids_originalfree",
    ), "MSVC Win32 production observer")
    require(workflow, (
        "audit_sin_owner_postassign_classids_phase1840.py",
        "test_server_class_id_lifecycle_phase1840.cpp",
        "sin_phase1840_server_classid_observer",
        "sin_phase1840_server_classid_lifecycle_test",
        "sin_phase1840_server_classid_observer.exe",
    ), "CI and owner-only package")
    # Our own "sequential" condition is intentionally stronger than the
    # original source's early registration-list existence.
    assert "a.exactSequentialIds=a.sourceNamesMatch && a.mismatchedIds==0u;" in header
    print("PASS Phase1840 source audit: private 164 source registrations, exact postassignment IDs, 2 stable read-only process samples, no write/injection, safe owner opt-in and Win32 original-free tests")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--self-test", action="store_true")
    args = p.parse_args()
    if not args.self_test:
        p.error("use --self-test")
    self_test()
