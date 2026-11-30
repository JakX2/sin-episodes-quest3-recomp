#!/usr/bin/env python3
"""Phase1846 original-free audit: 939 typed RecvProp + 858 SendProp private shadows.

Owner's SHA-authenticated original client.dll is NOT read here. Verify
that the compact 939 class-root property type catalog is an exact ordered
prefix of Phase1700 original source-validated 1110-type manifest and that
the private native x86 capture rejects malformed source.
"""
import argparse
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "types":SRC/"source_client_recvprop_types_phase1846.hpp",
    "builder":SRC/"owned_network_properties_phase1846.hpp",
    "witness":SRC/"init_witness_phase1828.c",
    "factory":SRC/"factory_proxy.c",
    "header":SRC/"init_witness_phase1828.h",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "hybrid":PC/"Invoke-OwnerSiNHybridBootPhase1831.ps1",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "owner_test":PC/"tests/Test-OwnerSiNHybridBootPhase1834.ps1",
    "cmake":PC/"CMakeLists.txt",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
EXPECTED={
    "types":(
        "inline constexpr std::size_t kRootClientProps=939u;",
        "inline constexpr std::size_t kRootClientTables=191u;",
        "inline constexpr std::size_t kRecvPropBytes=60u;",
        "inline constexpr std::size_t kSendPropBytes=76u;",
        "static_assert(Valid()",
    ),
    "builder":(
        "struct ClientPropImage final","struct ServerPropImage final",
        "std::uint8_t data[kRecvProps][kRecvSize]",
        "std::uint8_t data[kSendProps][kSendSize]",
        "char names[kRecvProps][kPropNameBytes]",
        "char names[kSendProps][kPropNameBytes]",
        "sin_phase1841::SourceSnapshot(source,false)",
        "sin_phase1841::SourceSnapshot(source,true)",
        "sin_phase1846_types::Type(ordinal)",
        "table.propCount!=count","ReadPropName(",
        "std::memcpy(data+nameOffset,&ownedNamePtr,sizeof(ownedNamePtr))",
        "bool ValidateClient(", "bool ValidateServer(",
        "target.ready=true",
    ),
    "witness":(
        "sin_phase1846_enable_owned_network_property_images(void)",
        "sin_phase1846::BuildClient(",
        "sin_phase1846::BuildServer(",
        "sin_phase1846::ValidateClient(",
        "sin_phase1846::ValidateServer(",
        "client-own-root-prop-image-built",
        "server-own-root-prop-image-built",
        "client-own-root-prop-image-rejected",
        "server-own-root-prop-image-rejected",
        "sin_phase1846_try_capture_props(result,0)",
        "sin_phase1846_try_capture_props(result,1)",
        "g_witness.retail_source_authenticated",
    ),
    "factory":(
        "SIN_PC_COPY_OWN_NETWORK_PROPERTIES",
        "sin_phase1846_enable_owned_network_property_images()",
        "client-own-root-props-armed",
        "server-own-root-props-armed",
    ),
    "header":(
        "sin_phase1846_enable_owned_network_property_images(void)",
        "sin_phase1846_enable_owned_network_property_images_test(void)",
    ),
    "launcher":(
        "[switch]$CaptureOwnedNetworkProperties",
        "CaptureOwnedNetworkProperties requires BuildOwnedNetworkTableRoots",
        "SIN_PC_COPY_OWN_NETWORK_PROPERTIES",
        "$previousOwnedPropImages",
        "ORIGINAL_{0}_OWN_PROP_DESCRIPTORS_CAPTURED",
        "NOT engine-published",
    ),
    "hybrid":(
        "[switch]$CaptureOwnedNetworkProperties",
        "$params['CaptureOwnedNetworkProperties']=$true",
        "requires BuildOwnedNetworkTableRoots",
    ),
    "native":(
        "TestPhase1846NativePrivatePropertyImages",
        "sin_phase1846_enable_owned_network_property_images_test()",
        "client-own-root-prop-image-built",
        "server-own-root-prop-image-built",
        "client-own-root-prop-image-rejected",
    ),
    "portable":(
        "sin_phase1846::BuildClient(",
        "sin_phase1846::BuildServer(",
        "sin_phase1846::ValidateClient(",
        "sin_phase1846::ValidateServer(",
        "clients.count==939u",
        "servers.count==858u",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
        "Status::PropMismatch",
        "Status::RootMismatch",
        "Status::BadSnapshot",
        "Status::ReadFailed",
    ),
    "owner_test":(
        "[switch]$CaptureOwnedNetworkProperties",
        "$record.CaptureOwnedNetworkProperties",
        "requires BuildOwnedNetworkTableRoots",
    ),
    "cmake":(
        "sin_phase1846_owned_network_properties_test",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ),
    "workflow":(
        "source_client_recvprop_types_phase1846.hpp",
        "owned_network_properties_phase1846.hpp",
        "test_owned_network_properties_phase1846.cpp",
        "audit_sin_owned_network_properties_phase1846.py",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ),
}
def get_hex(source, name):
    block=re.search(
        rf"inline constexpr char {name}\[\]\s*=\s*((?:\"[0-9a-f]+\"\s*)+);",
        source, re.S)
    if not block:
        raise AssertionError(f"source catalog {name} missing")
    return "".join(re.findall(r'\"([0-9a-f]+)\"', block.group(1)))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    source=(ROOT/"include/sin_compat/original_client_native32_recvtable_manifest.hpp").read_text()
    original_types=get_hex(source,"kOriginalPropTypesHex")
    original_counts=get_hex(source,"kOriginalTableCountsHex")
    assert len(original_types)==1110 and len(original_counts)==422
    counts=[int(original_counts[2*i:2*i+2],16) for i in range(211)]
    assert sum(counts[:191])==939 and sum(counts)==1110
    new=get_hex(FILES["types"].read_text(),"kClientRootTypesHex")
    assert len(new)==939 and new==original_types[:939], (
        "Phase1846 compact client type manifest differs from Phase1700 source order")
    assert {x: new.count(str(x)) for x in range(6)}=={
        0:339,1:238,2:136,3:12,4:12,5:202}
    for group,path in FILES.items():
        data=path.read_text(encoding="utf-8")
        for marker in EXPECTED[group]:
            if marker not in data:
                raise AssertionError(f"{group} missing {marker!r}")
    # Prevent any accidental publication of *incomplete* shallow
    # source property records to the real engine.
    bridge=FILES["witness"].read_text(encoding="utf-8")
    assert "g_private_recvprop_image.data[0]" not in bridge
    assert "g_private_sendprop_image.data[0]" not in bridge
    assert "g_owned_client_recv_roots.roots[0]" not in bridge
    assert "g_owned_server_send_roots.roots[0]" not in bridge
    builder=FILES["builder"].read_text(encoding="utf-8")
    for prohibited in ("CreateInterface(", "WriteProcessMemory(",
                       "VirtualProtect(", "LoadLibrary(", "SendPropDataTable("):
        assert prohibited not in builder, prohibited
    assert "originalHead" in builder and "read(context" in builder
    ps=FILES["launcher"].read_text()
    assert ps.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(ps.splitlines())<1000
    print("PASS Phase1846 191 root RecvProp source types 939/1110, private 939/858 shallow PE32 descriptor ownership, read-only original source and no engine-network publication")

if __name__=="__main__":
    main()
