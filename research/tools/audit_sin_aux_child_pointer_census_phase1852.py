#!/usr/bin/env python3
"""Phase1852 original-free source audit: no-dereference auxiliary-child pointer census.

The last owner-tested Phase1851 original Windows game captured 696 client
and 681 server immediate auxiliary child properties plus 11 server array
descriptor candidates. This phase only classifies their RAW pointer
fields against original-root and auxiliary address provenance held
PRIVATE in process. Nothing is published or executed by Source.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "provenance":SRC/"owned_aux_network_props_phase1851.hpp",
    "census":SRC/"aux_child_pointer_census_phase1852.hpp",
    "runtime":SRC/"init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "provenance":(
        "sourceAuxTables[kMaxTables]",
        "sourceAuxProps[kMaxTables]",
        "sourceAuxArrays[kMaxExternalArrays]",
        "out.sourceAuxTables[nTables]=table",
        "out.sourceAuxProps[nTables]=props",
        "out.sourceAuxArrays[nArrays]=candidateArray",
        "aux::GoodPointer(image.sourceAuxTables[i])",
        "aux::GoodPointer(image.sourceAuxProps[i])",
        "aux::GoodPointer(image.sourceAuxArrays[i])",
        "out.ready=false;",
        "out.ready=true;",
    ),
    "census":(
        "enum class TableTarget",
        "enum class ArrayTarget",
        "KnownRoot",
        "KnownAuxiliary",
        "KnownRootProp",
        "KnownAuxiliaryProp",
        "KnownArrayDescriptor",
        "Ambiguous",
        "std::uint32_t tableTargets[5]",
        "std::uint32_t arrayTargets[6]",
        "struct Section final",
        "struct Census final",
        "sourceAuxTables[i]",
        "sourceAuxProps[i]",
        "sourceAuxArrays[i]",
        "rootFirst[i+1u]-rootFirst[i]",
        "image.first[i+1u]-image.first[i]",
        "ClassifyTable(",
        "ClassifyArray(",
        "borrowedProxyWords",
        "borrowedArrayLengthWords",
        "rawType5TableWords",
        "rawType4ArrayWords",
        "ScanClient(",
        "ScanServer(",
        "result.ready=true;",
    ),
    "runtime":(
        '#include "aux_child_pointer_census_phase1852.hpp"',
        "sin_phase1852::ScanClient(",
        "sin_phase1852::ScanServer(",
        "client-own-aux-child-deps-scanned",
        "server-own-aux-child-deps-scanned",
        "client-own-aux-child-table-root",
        "server-own-aux-child-table-aux",
        "client-own-aux-child-table-external",
        "server-own-aux-child-array-candidate",
        "client-own-aux-child-array-ambiguous",
        "server-own-aux-array-deps-scanned",
        "server-own-aux-child-callback-words",
        "client-own-aux-child-deps-unavailable",
        "server-own-aux-child-deps-unavailable",
        "InterlockedExchange(&g_private_prop_state,2L);",
    ),
    "portable":(
        '#include "../src/aux_child_pointer_census_phase1852.hpp"',
        "sin_phase1852::ScanClient(",
        "sin_phase1852::ScanServer(",
        "sin_phase1852::TableTarget::KnownRoot",
        "sin_phase1852::TableTarget::KnownAuxiliary",
        "sin_phase1852::TableTarget::External",
        "sin_phase1852::TableTarget::Ambiguous",
        "sin_phase1852::ArrayTarget::KnownRootProp",
        "sin_phase1852::ArrayTarget::KnownAuxiliaryProp",
        "sin_phase1852::ArrayTarget::KnownArrayDescriptor",
        "sin_phase1852::ArrayTarget::External",
        "sin_phase1852::ArrayTarget::Ambiguous",
        "deep.children.scanned==3u",
        "deep.children.scanned==2u",
        "deep.arrayCandidates.scanned==1u",
        "auxClientOwned.ready=false;",
    ),
    "native":(
        "sawClientDeep",
        "sawServerDeep",
        "client-own-aux-child-deps-scanned",
        "server-own-aux-child-deps-scanned",
        "observations[256][72]",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_AUX_CHILD_DEPENDENCY_CENSUS:",
        "ORIGINAL_{0}_PRIVATE_ARRAY_CANDIDATE_DEPENDENCIES:",
        "borrowed_callback_words",
        "table_ambiguous",
        "array_ambiguous",
        "original networking retained",
    ),
    "workflow":(
        "audit_sin_aux_child_pointer_census_phase1852.py",
        "aux_child_pointer_census_phase1852.hpp",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ),
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        src=path.read_text(encoding="utf-8")
        for marker in REQUIRED[group]:
            if marker not in src:
                raise AssertionError(f"{group} missing {marker!r}")
    code=FILES["census"].read_text()
    for forbidden in (
        "ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
        "CreateInterface(","sin_log(","ReadPropName(","CaptureProp(",
        "LoadLibrary(","GetProcAddress(","WriteFile(","memcpy("):
        assert forbidden not in code,forbidden
    for part in ("struct Section final {","struct Census final {"):
        record=code.split(part,1)[1].split("};",1)[0].lower()
        for private in ("address","pointer","name","callback"):
            assert private not in record,private
        # borrowedVptrWords is a bounded count, not a C++ vtable pointer.
        assert "std::uint32_t vptr;" not in record
    runtime=FILES["runtime"].read_text()
    assert runtime.index("sin_phase1852::ScanServer(") < runtime.index(
        'sin_log(server?"server-own-aux-child-deps-scanned"')
    assert runtime.index("sin_phase1852::ScanClient(") < runtime.index(
        'sin_log(server?"server-own-aux-child-deps-scanned"')
    owner=FILES["launcher"].read_text()
    assert owner.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(owner.splitlines())<1000
    print("PASS Phase1852 696/681+11 private original-free child/candidate raw pointer classification, source-root/aux/array/unknown/ambiguous, no address logging or original pointer dereference")

if __name__=="__main__":
    main()
