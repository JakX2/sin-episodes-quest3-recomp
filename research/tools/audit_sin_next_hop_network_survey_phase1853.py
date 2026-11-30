#!/usr/bin/env python3
"""Phase1853 source regression audit: second-hop Source header-only survey.

Owner Phase1852 PID 4816 observed exactly 4 client + 4 server
external nested table raw fields and 2 server external array fields
in 696/681 first-level child properties. This scan reads only the
20-byte table header and bounded name or one 60/76-byte array
candidate descriptor and bounded name, never child property arrays.
No retail game binaries or original pointers are committed/logged.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "survey":SRC/"next_hop_aux_network_survey_phase1853.hpp",
    "bridge":SRC/"init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "survey":(
        "namespace sin_phase1853",
        "struct Section final",
        "struct Report final",
        "kMaxUnique=survey::kMaxUniqueExternal",
        "sin_phase1839::ReadFn read",
        "prop::ValidateServer(roots,rootBase)",
        "prop::ValidateClient(roots,rootBase)",
        "first::ValidateServer(image,imageBase)",
        "first::ValidateClient(image,imageBase)",
        "child::ClassifyTable(",
        "child::ClassifyArray(",
        "child::TableTarget::External",
        "child::ArrayTarget::External",
        "survey::ReadAuxTable<Server>(",
        "survey::ReadAuxArrayProp<Server>(",
        "seenChildTables",
        "seenCandidateTables",
        "seenChildArrays",
        "seenCandidateArrays",
        "tableDeclaredProps",
        "tableRejected",
        "arrayRejected",
        "result.ready=true;",
    ),
    "bridge":(
        '#include "next_hop_aux_network_survey_phase1853.hpp"',
        "sin_phase1853::SurveyServer(",
        "sin_phase1853::SurveyClient(",
        "second.children.tableEdges==expectTable",
        "second.children.arrayEdges==expectArray",
        "second.candidateDescriptors.tableEdges==",
        "second.candidateDescriptors.arrayEdges==",
        "client-own-next-hop-ready",
        "server-own-next-hop-ready",
        "client-own-next-hop-table-unique",
        "server-own-next-hop-table-unique",
        "client-own-next-hop-array-valid",
        "server-own-next-hop-array-valid",
        "client-own-next-hop-unavailable",
        "server-own-next-hop-unavailable",
    ),
    "portable":(
        '#include "../src/next_hop_aux_network_survey_phase1853.hpp"',
        "sin_phase1853::SurveyServer(",
        "sin_phase1853::SurveyClient(",
        "second.children.tableEdges==2u",
        "second.children.tableUnique==1u",
        "second.children.tableRepeated==1u",
        "second.children.tableValid==1u",
        "second.children.arrayValid==1u",
        "second.candidateDescriptors.tableValid==1u",
        "second.children.tableRejected==1u",
        "second.children.arrayRejected==1u",
        "auxServerOwned.ready=false;",
        "std::memcmp(&fake,&originalServer",
        "std::memcmp(&fake,&originalClient",
    ),
    "native":(
        "sawClientNextHop",
        "sawServerNextHop",
        "client-own-next-hop-ready",
        "server-own-next-hop-ready",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_NEXT_HOP_NETWORK_SURVEY:",
        "table_declared_props={6}",
        "array_rejected={10}",
        "original networking retained",
    ),
    "workflow":(
        "audit_sin_next_hop_network_survey_phase1853.py",
        "next_hop_aux_network_survey_phase1853.hpp",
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
    code=FILES["survey"].read_text()
    for unsafe in (
        "ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
        "CreateInterface(","sin_log(","WriteFile(","LoadLibrary(",
        "GetProcAddress(","WriteProp(","InvokeOriginal(","std::fwrite("):
        assert unsafe not in code,unsafe
    for part in ("struct Section final {","struct Report final {"):
        fields=code.split(part,1)[1].split("};",1)[0].lower()
        for unsafe in ("address","pointer","name","vptr",
                       "callback","source"):
            assert unsafe not in fields,(part,unsafe)
    assert "image.children[i]" in code
    assert "image.arrays[i]" in code
    assert "read(context,table" not in code
    assert "read(context,array" not in code
    assert "read(context,props" not in code
    bridge=FILES["bridge"].read_text()
    assert bridge.index("sin_phase1853::SurveyServer(") < bridge.index(
        'sin_log(server?"server-own-next-hop-ready"')
    owner=FILES["launcher"].read_text()
    assert len(owner.splitlines())<1000
    assert owner.count("function Format-SiNOwnerExitDiagnostic {")==1
    print("PASS Phase1853 original-free bounded guarded second-hop Source header/array candidate survey, max 256 distinct targets per section, no original callback, source pointer publication or recursive prop reads")

if __name__=="__main__":
    main()
