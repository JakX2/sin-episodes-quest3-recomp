#!/usr/bin/env python3
"""Phase1854 source audit: original-free private second-hop Source property images.

The Phase1852 owner Windows trace measured 4 client + 4 server raw second-hop
nested table links and 2 server raw array-candidate links, NOT original
network execution edges. The Phase1853 bounded header survey is CI-proven
but is awaiting its own original-game owner test. Phase1854 is a portable
private image-builder library and synthetic test only: no game-facing
code path, original code, or provenance pointers are emitted.
"""
import argparse
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "builder":SRC/"owned_next_hop_network_props_phase1854.hpp",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "production":SRC/"init_witness_phase1828.c",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "builder":(
        "namespace sin_phase1854",
        "sin_phase1839::ReadFn read",
        "root::ValidateServer(roots,rootBase)",
        "root::ValidateClient(roots,rootBase)",
        "aux::ValidateServer(first,firstBase)",
        "aux::ValidateClient(first,firstBase)",
        "first.childCount",
        "first.arrayCount",
        "dep::ClassifyTable(",
        "dep::ClassifyArray(",
        "dep::TableTarget::External",
        "dep::ArrayTarget::External",
        "std::uint32_t seenTables[aux::kMaxTables]",
        "std::uint32_t seenArrays[aux::kMaxExternalArrays]",
        "tables>=aux::kMaxTables",
        "arrays>=aux::kMaxExternalArrays",
        "count>aux::kMaxTableProps",
        "children+count>aux::kMaxChildProps",
        "guard::GoodPointer(table)",
        "!read(context,table,out.headers[tables]",
        "root::ReadPropName(",
        "root::CaptureProp(",
        "sin_phase1839::TryAdd(",
        "sin_phase1841::Relocated(",
        "out.sourceAuxTables[tables]=table",
        "out.sourceAuxProps[tables]=props",
        "out.sourceAuxArrays[arrays]=array",
        "out.ready=false;",
        "out.ready=true;",
        "inline Status BuildClient(",
        "inline Status BuildServer(",
    ),
    "portable":(
        '#include "../src/owned_next_hop_network_props_phase1854.hpp"',
        "static sin_phase1851::ClientImage nextClientOwned{};",
        "static sin_phase1851::ServerImage nextServerOwned{};",
        "sin_phase1854::BuildClient(",
        "sin_phase1854::BuildServer(",
        "nextClientOwned.childCount==2u",
        "nextServerOwned.childCount==2u",
        "nextServerOwned.arrayCount==1u",
        "sin_phase1851::ValidateClient(nextClientOwned",
        "sin_phase1851::ValidateServer(nextServerOwned",
        "sin_phase1854::Status::InvalidProp",
        "sin_phase1854::Status::InvalidHeader",
        "sin_phase1854::Status::Unreadable",
        "sin_phase1854::Status::BadSnapshot",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
        "no Source game publication",
    ),
    "workflow":(
        "audit_sin_owned_next_hop_network_props_phase1854.py",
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
    code=FILES["builder"].read_text()
    for forbidden in (
        "ReadProcessMemory(","WriteProcessMemory(","VirtualProtect(",
        "CreateInterface(","sin_log(","WriteFile(","LoadLibrary(",
        "GetProcAddress(","WriteProp(","InvokeOriginal(","std::fwrite(",
        "PublishClient","PublishServer","GetAllClasses("):
        assert forbidden not in code,forbidden
    # Deliberately keep this untrusted original-memory reader OFF
    # the real Windows-game path until Phase1853's owner header
    # survey determines the actual Source table fan-outs.
    assert "owned_next_hop_network_props_phase1854.hpp" not in FILES[
        "production"].read_text()
    print("PASS Phase1854 original-free source-only private second-hop RecvProp60/SendProp76 image builder; separate test-only untrusted Source reader, bounded source names/children, invalid/unreadable/overflow rejection, no game engine publication")

if __name__=="__main__":
    main()
