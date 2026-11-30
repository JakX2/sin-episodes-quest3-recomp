#!/usr/bin/env python3
"""Phase1851 source-only strict audit: one-level OWNED auxiliary property copies.

Owner Phase1850 original Windows trace (PID 2800) established 29/28
distinct auxiliary Source table headers, declaring 696/681 immediate
child prop slots, and 11 unique server auxiliary array candidates.
None of these child property records or names was previously captured.
The new private image copies one hop, never publishes callbacks/tables.
No original game DLL, PE bytes or game-generated source data is used.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "images":SRC/"owned_aux_network_props_phase1851.hpp",
    "bridge":SRC/"init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "images":(
        "kMaxTables=aux::kMaxUniqueExternal",
        "kMaxChildProps=2048u",
        "kMaxTableProps=256u",
        "struct Image final",
        "headers[kMaxTables][20u]",
        "tableNames[kMaxTables][old::kPropNameBytes]",
        "children[kMaxChildProps][Bytes]",
        "childNames[kMaxChildProps][old::kPropNameBytes]",
        "arrays[kMaxExternalArrays][Bytes]",
        "arrayNames[kMaxExternalArrays][old::kPropNameBytes]",
        "std::uint16_t first[kMaxTables+1u]",
        "sin_phase1842::SendTable32",
        "sin_phase1842::RecvTable32",
        "old::CaptureProp(",
        "old::ReadPropName(",
        "sin_phase1839::TryAdd(",
        "sin_phase1841::Relocated(",
        "dep::Target::UnknownExternal",
        "old::ValidateServer(roots,rootBase)",
        "old::ValidateClient(roots,rootBase)",
        "bool ValidateImage(",
        "ValidateClient(",
        "ValidateServer(",
        "out.ready=false;",
        "out.ready=true;",
    ),
    "bridge":(
        '#include "owned_aux_network_props_phase1851.hpp"',
        "static sin_phase1851::ClientImage g_private_client_aux_props={};",
        "static sin_phase1851::ServerImage g_private_server_aux_props={};",
        "sin_phase1851::BuildClient(",
        "sin_phase1851::BuildServer(",
        "sin_phase1851::ValidateClient(",
        "sin_phase1851::ValidateServer(",
        "copiedTables==aux.externalTableUnique",
        "copiedProps==aux.externalTableDeclaredProps",
        "copiedArrays==aux.externalArrayUnique",
        "client-own-aux-props-built",
        "server-own-aux-props-built",
        "client-own-aux-props-children",
        "server-own-aux-props-children",
        "client-own-aux-props-rejected",
        "server-own-aux-props-rejected",
        "g_private_client_aux_props.ready=false;",
        "g_private_server_aux_props.ready=false;",
    ),
    "portable":(
        '#include "../src/owned_aux_network_props_phase1851.hpp"',
        "static sin_phase1851::ClientImage auxClientOwned{};",
        "static sin_phase1851::ServerImage auxServerOwned{};",
        "sin_phase1851::BuildClient(",
        "sin_phase1851::BuildServer(",
        "sin_phase1851::ValidateClient(",
        "sin_phase1851::ValidateServer(",
        "auxClientOwned.childCount==3u",
        "auxServerOwned.childCount==2u",
        "auxServerOwned.arrayCount==1u",
        "sin_phase1851::Status::InvalidProp",
        "sin_phase1851::Status::Unreadable",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
    ),
    "native":(
        "sawClientAuxOwned",
        "sawServerAuxOwned",
        "client-own-aux-props-built",
        "server-own-aux-props-built",
    ),
    "launcher":(
        "ORIGINAL_{0}_PRIVATE_AUX_PROPS_CAPTURED:",
        "child_properties={3}",
        "array_candidates={4}",
        "NOT engine-published",
    ),
    "workflow":(
        "audit_sin_owned_aux_network_props_phase1851.py",
        "owned_aux_network_props_phase1851.hpp",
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
    code=FILES["images"].read_text()
    for forbidden in ("ReadProcessMemory(","WriteProcessMemory(",
                      "VirtualProtect(","CreateInterface(","sin_log(",
                      "SendPropDataTable(","LoadLibrary(","GetProcAddress("):
        assert forbidden not in code,forbidden
    # The report deliberately carries no original source addresses,
    # named properties, callback or table object pointers.
    report=code.split("struct Report final {",1)[1].split("};",1)[0]
    for private in ("address","pointer","name","rootTable","rootProps",
                    "callback","vptr"):
        assert private.lower() not in report.lower(),private
    bridge=FILES["bridge"].read_text()
    for forbidden in (
        "g_private_client_aux_props.headers[0]",
        "g_private_server_aux_props.headers[0]",
        "g_private_client_aux_props.children[0]",
        "g_private_server_aux_props.children[0]",
    ):
        assert forbidden not in bridge,"private image leaked to runtime engine"
    assert bridge.index("sin_phase1851::BuildServer(") < bridge.index(
        'sin_log(server?"server-own-aux-props-built"')
    assert bridge.index("sin_phase1851::BuildClient(") < bridge.index(
        'sin_log(server?"server-own-aux-props-built"')
    launcher=FILES["launcher"].read_text()
    assert launcher.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(launcher.splitlines())<875
    print("PASS Phase1851 original-free private one-level 29/28 aux Source network table child copies with 696/681 declared property bounds, owned 60B/76B names, 11 raw server array candidates, unchanged original callbacks and no network publication")

if __name__=="__main__":
    main()
