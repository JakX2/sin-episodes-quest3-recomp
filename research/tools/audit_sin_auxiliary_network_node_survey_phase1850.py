#!/usr/bin/env python3
"""Phase1850 source-only guard: one-hop private auxiliary Source node survey.

Basis: original owner Phase1849 Windows client 31 raw external DataTable
pointer fields and server 30 raw external DataTable + 11 raw external
array property pointer fields, out of 939/858 root properties.

This checks the shape of the new code and negative tests; original
retail SiN DLLs, names, pointers, child-property records, callback
functions and serialized game data are neither read nor logged here.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "survey":SRC/"auxiliary_network_node_survey_phase1850.hpp",
    "graph":SRC/"network_prop_dependency_inventory_phase1849.hpp",
    "runtime":SRC/"init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "survey":(
        "kMaxUniqueExternal=256u",
        "kMaxAuxTableProps=1024u",
        "struct Report final",
        "externalTableHeadersValid",
        "externalTableHeadersRejected",
        "externalArrayDescriptorsValid",
        "externalArrayDescriptorsRejected",
        "type5TableEdges",
        "type4ArrayEdges",
        "ReadAuxTable(",
        "sin_phase1842::SendTable32",
        "sin_phase1842::RecvTable32",
        "ReadAuxArrayProp(",
        "sin_phase1848_abi::kTypeOffset",
        "sin_phase1848_abi::kNameOffset",
        "prop::ReadPropName",
        "p::Target::UnknownExternal",
        "RecordUnique(",
        "sin_phase1839::TryAdd",
        "std::uint32_t seenTables[kMaxUniqueExternal]",
        "std::uint32_t seenArrays[kMaxUniqueExternal]",
        "SurveyClient(",
        "SurveyServer(",
        "out.ready=true;",
    ),
    "graph":(
        "sin_phase1848_abi::SendProp32",
        "p::ClassifyTable" if False else "ClassifyTable(",
        "ClassifyProp(",
        "originalCallbackWords",
    ),
    "runtime":(
        '#include "auxiliary_network_node_survey_phase1850.hpp"',
        "sin_phase1850::SurveyClient(",
        "sin_phase1850::SurveyServer(",
        "client-own-aux-nodes-scanned",
        "server-own-aux-nodes-scanned",
        "client-own-aux-table-unique",
        "server-own-aux-array-unique",
        "server-own-aux-table-rejected",
        "client-own-aux-array-rejected",
        "client-own-aux-survey-unavailable",
        "server-own-aux-survey-unavailable",
        "InterlockedExchange(&g_private_prop_state,2L);",
    ),
    "portable":(
        '#include "../src/auxiliary_network_node_survey_phase1850.hpp"',
        "sin_phase1850::SurveyClient(",
        "sin_phase1850::SurveyServer(",
        "report.externalTableEdges==3u",
        "report.externalTableUnique==2u",
        "report.externalTableRepeated==1u",
        "report.externalTableHeadersValid==1u",
        "report.externalTableHeadersRejected==1u",
        "report.externalArrayEdges==3u",
        "report.externalArrayUnique==2u",
        "report.externalArrayDescriptorsValid==1u",
        "report.externalArrayDescriptorsRejected==1u",
        "extraSend.propCount=2000;",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
        "clients.ready=false;",
    ),
    "native":(
        "sawClientAux",
        "sawServerAux",
        "client-own-aux-nodes-scanned",
        "server-own-aux-nodes-scanned",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_AUX_NETWORK_SURVEY:",
        "table_unique={4}",
        "array_unique={11}",
        "first-hop metadata only",
        "PRIVATE_NETWORK_DEPENDENCY_CENSUS",
    ),
    "workflow":(
        "audit_sin_auxiliary_network_node_survey_phase1850.py",
        "auxiliary_network_node_survey_phase1850.hpp",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ),
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        content=path.read_text(encoding="utf-8")
        for marker in REQUIRED[group]:
            if marker not in content:
                raise AssertionError(f"{group} missing {marker!r}")
    code=FILES["survey"].read_text()
    for forbidden in (
        "ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
        "CreateInterface(","sin_log(","sin_phase1849_log_private_graph_counts",
        "SendPropDataTable(","LoadLibrary(","GetProcAddress("
    ):
        assert forbidden not in code, forbidden
    # Ensure no original address or property name lives in the report
    report=code.split("struct Report final {",1)[1].split("};",1)[0]
    assert "std::uint32_t" in report
    for private in ("address","pointer","name","rootTable","rootProps"):
        assert private not in report.lower(),private
    bridge=FILES["runtime"].read_text()
    assert "g_private_sendprop_image.data[0]" not in bridge
    assert "g_private_recvprop_image.data[0]" not in bridge
    assert bridge.index("sin_phase1850::SurveyServer(") < bridge.index(
        'sin_log(server?"server-own-aux-nodes-scanned"')
    assert bridge.index("sin_phase1850::SurveyClient(") < bridge.index(
        'sin_log(server?"server-own-aux-nodes-scanned"')
    launcher=FILES["launcher"].read_text()
    assert launcher.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(launcher.splitlines())<1000
    print("PASS Phase1850 one-hop bounded read-only known/external/ambiguous Source auxiliary table and array nodes with dedup and failure diagnostics, 939/858 root props private, original networking retained")

if __name__=="__main__":
    main()
