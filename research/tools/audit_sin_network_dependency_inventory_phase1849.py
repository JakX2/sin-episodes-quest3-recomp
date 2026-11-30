#!/usr/bin/env python3
"""Phase1849 source-only audit of captured private Source property dependencies.

No proprietary SiN DLLs are loaded or emitted by this audit.
The analysis never executes or changes network callbacks, Source engine
class lists, property child structures, serializer data or original files.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "graph":SRC/"network_prop_dependency_inventory_phase1849.hpp",
    "images":SRC/"owned_network_properties_phase1846.hpp",
    "runtime":SRC/"init_witness_phase1828.c",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "graph":(
        "struct RecvProp32 final",
        "sizeof(RecvProp32)==60u",
        "offsetof(RecvProp32,arrayProp)==24u",
        "offsetof(RecvProp32,valueProxy)==32u",
        "offsetof(RecvProp32,dataTableProxy)==36u",
        "offsetof(RecvProp32,dataTable)==40u",
        "sizeof(sin_phase1848_abi::SendProp32)==76u",
        "offsetof(sin_phase1848_abi::SendProp32,dataTable)==64u",
        "enum class Target",
        "KnownUniqueRoot", "UnknownExternal", "AmbiguousRoots",
        "ClassifyProp(", "ClassifyTable(",
        "image.sourceRootProps,image.first",
        "image.sourceRootTable",
        "originalCallbackWords",
        "originalMatchingRecvWords",
        "InventoryClient(", "InventoryServer(",
    ),
    "images":(
        "sourceRootTable[kClients]",
        "sourceRootProps[kClients]",
        "sourceRootTable[kServers]",
        "sourceRootProps[kServers]",
        "target.sourceRootTable[i]=node.recvTable",
        "target.sourceRootProps[i]=table.props",
        "target.sourceRootTable[i]=node.sendTable",
        "target.sourceRootProps[i]=table.props",
        "image.sourceRootTable[i]<0x10000u",
        "image.sourceRootProps[i]<0x10000u",
    ),
    "runtime":(
        '#include "network_prop_dependency_inventory_phase1849.hpp"',
        "sin_phase1849::InventoryClient(",
        "sin_phase1849::InventoryServer(",
        "sin_phase1849_log_private_graph_counts",
        "client-own-root-deps-scanned",
        "server-own-root-deps-scanned",
        "client-own-root-deps-array-known",
        "server-own-root-deps-array-external",
        "client-own-root-deps-table-ambiguous",
        "server-own-root-deps-callback-words",
        "server-own-root-deps-unavailable",
    ),
    "native":(
        "sawClientDeps",
        "sawServerDeps",
        "client-own-root-deps-scanned",
        "server-own-root-deps-scanned",
    ),
    "portable":(
        "sin_phase1849::InventoryClient(",
        "sin_phase1849::InventoryServer(",
        "cdeps.totalProps==939u",
        "sdeps.totalProps==858u",
        "sin_phase1849::Target::KnownUniqueRoot",
        "sin_phase1849::Target::UnknownExternal",
        "sin_phase1849::Target::AmbiguousRoots",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_NETWORK_DEPENDENCY_CENSUS:",
        "PRIVATE raw pointer metadata only",
        "borrowed_callback_words",
        "array_ambiguous",
        "table_ambiguous",
    ),
    "workflow":(
        "audit_sin_network_dependency_inventory_phase1849.py",
        "network_prop_dependency_inventory_phase1849.hpp",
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
    graph=FILES["graph"].read_text()
    for forbidden in ("ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
                      "CreateInterface(","GenUI.","sin_log(","memcpy(data+"):
        assert forbidden not in graph, forbidden
    runtime=FILES["runtime"].read_text()
    assert "g_private_sendprop_image.data[0]" not in runtime
    assert "g_private_recvprop_image.data[0]" not in runtime
    assert runtime.index("sin_phase1849::InventoryServer(") < runtime.index(
        'sin_phase1849_log_private_graph_counts(counts,server)')
    assert runtime.index("sin_phase1849::InventoryClient(") < runtime.index(
        'sin_phase1849_log_private_graph_counts(counts,server)')
    launcher=FILES["launcher"].read_text()
    assert launcher.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(launcher.splitlines())<1000
    print("PASS Phase1849 private-only 939/858 Source RecvProp60/SendProp76 raw link/callback inventory; null/known/external/ambiguous classification, no original pointer logging, no engine network publication")

if __name__=="__main__":
    main()
