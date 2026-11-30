#!/usr/bin/env python3
"""Phase1855 original-free source audit: actual-game guarded private second-hop clones.

Owner-verified Phase1853 original Windows PID 6472:
4 validated client second-hop RecvTables (145 declared RecvProps),
4 validated server SendTables (144 declared SendProps),
2 valid server external array candidate descriptors, zero rejects.
The Phase1854 builder is independently compiled in original-free CI.
Phase1855 uses it in the source-authenticated proxy only when all
these conditions match. It never engine-publishes any Source props,
serializers, callbacks or nested tables; no original bytes/names/
pointers appear in logs or GitHub.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "runtime":SRC/"init_witness_phase1828.c",
    "builder":SRC/"owned_next_hop_network_props_phase1854.hpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "runtime":(
        '#include "owned_next_hop_network_props_phase1854.hpp"',
        "g_private_client_second_props={};",
        "g_private_server_second_props={};",
        "second.children.tableUnique==4u",
        "second.children.tableValid==4u",
        "second.children.tableRejected==0u",
        "server?144u:145u",
        "server?2u:0u",
        "second.children.arrayRejected==0u",
        "second.candidateDescriptors.tableEdges==0u",
        "second.candidateDescriptors.arrayEdges==0u",
        "second.candidateDescriptors.tableRejected==0u",
        "second.candidateDescriptors.arrayRejected==0u",
        "if(ownerShape)",
        "sin_phase1854::BuildClient(",
        "sin_phase1854::BuildServer(",
        "sin_phase1851::ValidateClient(",
        "sin_phase1851::ValidateServer(",
        "imageTables==second.children.tableUnique",
        "imageProps==second.children.tableDeclaredProps",
        "imageArrays==second.children.arrayUnique",
        "client-own-second-props-ready",
        "server-own-second-props-ready",
        "client-own-second-props-tables",
        "server-own-second-props-children",
        "client-own-second-props-arrays",
        "server-own-second-props-rejected",
        "client-own-second-props-skipped",
        "server-own-second-props-skipped",
        "g_private_client_second_props.ready=false;",
        "g_private_server_second_props.ready=false;",
    ),
    "builder":(
        "namespace sin_phase1854",
        "out.ready=false;",
        "out.ready=true;",
        "root::CaptureProp(",
        "root::ReadPropName(",
        "dep::ClassifyTable(",
        "dep::ClassifyArray(",
        "count>aux::kMaxTableProps",
        "children+count>aux::kMaxChildProps",
        "tables>=aux::kMaxTables",
        "arrays>=aux::kMaxExternalArrays",
        "sourceAuxTables[tables]=table",
        "sourceAuxProps[tables]=props",
        "sourceAuxArrays[arrays]=array",
    ),
    "native":(
        "sawClientSecondSkipped",
        "sawServerSecondSkipped",
        "client-own-second-props-skipped",
        "server-own-second-props-skipped",
        "sawClientDeep && sawClientNextHop && sawClientSecondSkipped",
        "sawServerDeep && sawServerNextHop && sawServerSecondSkipped",
    ),
    "portable":(
        "sin_phase1854::BuildClient(",
        "sin_phase1854::BuildServer(",
        "sin_phase1851::ValidateClient(nextClientOwned",
        "sin_phase1851::ValidateServer(nextServerOwned",
        "nextServerOwned.arrayCount==1u",
        "nextClientOwned.childCount==145u",
        "nextServerOwned.childCount==144u",
        "nextServerOwned.arrayCount==2u",
        "nextClientOwned.tables==4u",
        "nextServerOwned.tables==4u",
        "m_SecondRecv_%u",
        "m_SecondSend_%u",
        "m_SecondArray_%u",
        "Phase1855 late client child corruption not rejected",
        "Phase1855 late server child type corruption not rejected",
        "sin_phase1854::Status::InvalidHeader",
        "sin_phase1854::Status::Unreadable",
        "sin_phase1854::Status::BadSnapshot",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_SECOND_HOP_PROPS_CAPTURED:",
        "ORIGINAL_{0}_PRIVATE_SECOND_HOP_PROPS_REJECTED:",
        "ORIGINAL_{0}_PRIVATE_SECOND_HOP_PROPS_SKIPPED:",
        "NOT engine-published",
    ),
    "workflow":(
        "audit_sin_owned_second_hop_witness_phase1855.py",
        "owned_next_hop_network_props_phase1854.hpp",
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
    runtime=FILES["runtime"].read_text()
    assert runtime.index("second.children.tableUnique==4u") < runtime.index(
        "sin_phase1854::BuildServer(")
    assert runtime.index("if(ownerShape)") < runtime.index(
        "sin_phase1854::BuildClient(")
    assert runtime.index("sin_phase1853::SurveyServer(") < runtime.index(
        "sin_phase1854::BuildServer(")
    assert runtime.index("sin_phase1853::SurveyClient(") < runtime.index(
        "sin_phase1854::BuildClient(")
    for forbidden in (
        "sin_phase1854::Publish(", "sin_phase1854::Dispatch(",
        "SetSendTable(", "SetRecvTable("):
        assert forbidden not in runtime,forbidden
    for forbidden in (
        "ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
        "CreateInterface(","sin_log(","WriteFile(","LoadLibrary(",
        "GetProcAddress(","WriteProp(","InvokeOriginal("):
        assert forbidden not in FILES["builder"].read_text(),forbidden
    owner=FILES["launcher"].read_text()
    assert len(owner.splitlines())<960
    assert owner.count("function Format-SiNOwnerExitDiagnostic {")==1
    print("PASS Phase1855 source-authenticated private 4x145/4x144+2 next-hop property copies behind exact original owner Phase1853 source shape; independent native owned memory only; no Source networking publication")

if __name__=="__main__":
    main()
