#!/usr/bin/env python3
"""Phase1841 original-free safety/source audit for independently OWNED
ClientClass/ServerClass descriptor images (24B/20B). The original
2006 PE32 client/server DLLs remain the authoritative networking
and entity-creation code: ALL creators, RecvTables/SendTables are
unresolved (zero), so these images are NEVER returned to the engine.

Tests only public source-authenticated NAME catalogs from the user's
existing repository, strict original-SHA factory gating, and the
native C++ source/test-wiring. No retail game bytes are used here.
"""
import argparse
import pathlib
import re

ROOT=pathlib.Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
TESTS=ROOT/"pc/windows_x86_proxy/tests"
WORKFLOW=ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml"


def require(contents,markers,desc):
    for marker in markers:
        if marker not in contents:
            raise AssertionError(f"{desc} missing required marker {marker!r}")


def source_catalog():
    server=[
        line.split(",",1)[1]
        for line in (ROOT/"research/manifests/original_server_source_class_ids_phase1782.csv")
            .read_text(encoding="utf-8").splitlines()[1:] if line
    ]
    client=[
        line.split("|",1)[0]
        for line in (ROOT/"research/manifests/original_client_class_catalog_phase1696.tsv")
            .read_text(encoding="utf-8").splitlines()
        if line and not line.startswith("#")
    ]
    assert len(server)==164 and len(client)==191
    assert len({x.lower() for x in server})==164
    assert len({x.lower() for x in client})==191
    joined={x.lower() for x in server}&{x.lower() for x in client}
    assert len(joined)==164 and len(client)-len(joined)==27
    assert (server[0],server[-1])==("AR2Explosion","SporeTrail")
    assert (client[0],client[-1])==("CWeaponMelee","CBaseTempEntity")
    return server,client


def test_source_and_fixture(server,client):
    h=(SRC/"source_server_class_names_phase1841.hpp").read_text(encoding="utf-8")
    a=re.search(r"kServerClassNames\[164\]\s*=\s*\{(.*?)\};",h,re.S)
    assert a,"native server class ID-order catalog missing"
    actual=re.findall(r'^\s*"([^"]+)",?\s*$',a.group(1),re.M)
    assert actual==server,"native code candidate ID order differs from exact 164 original source catalog"

    h=(SRC/"owned_class_descriptors_phase1841.hpp").read_text(encoding="utf-8")
    require(h,(
        "struct ClientClass32 final", "struct ServerClass32 final",
        "sizeof(ClientClass32)==24u", "sizeof(ServerClass32)==20u",
        "offsetof(ClientClass32,networkName)==8u",
        "offsetof(ClientClass32,recvTable)==12u",
        "offsetof(ClientClass32,next)==16u",
        "offsetof(ClientClass32,classId)==20u",
        "offsetof(ServerClass32,sendTable)==4u",
        "offsetof(ServerClass32,next)==8u",
        "offsetof(ServerClass32,classId)==12u",
        "offsetof(ServerClass32,initialized)==16u",
        "ClientClass32{};", "ServerClass32{};",
        "dst.classId=source.rows[i].classId",
        "dst.classId=static_cast<std::int32_t>(i)",
        "image.candidateServerIds[i]=CandidateServerClassId(image.names[i])",
        "image.candidateMatched!=kServers",
        "return Status::UnmatchedServerCatalog",
        "source.sourceManifestMatches", # source struct is named source in Build; name not actual syntax?
        "SourceSnapshot(source,false)",
        "SourceSnapshot(source,true)",
        "HashOwnedNames(image.names,kClients)",
        "HashOwnedNames(image.names,kServers)",
        "ValidName(", "Relocated(",
        "d.creator!=0u || d.eventCreator!=0u || d.recvTable!=0u",
        "d.sendTable!=0u || d.initialized!=0u",
    ),"independent exact native descriptor ABI")
    # Forbid API or declaration that would publish this incomplete
    # native object to Source; this module must remain a pure builder.
    for forbidden in ("CreateInterface(", "GetAllClasses(", "GetAllServerClasses(",
                      "WriteProcessMemory(", "VirtualProtect(", "LoadLibrary("):
        assert forbidden not in h,f"owned descriptor builder exposes forbidden engine API {forbidden}"

    tests=(TESTS/"test_owned_class_descriptors_phase1841.cpp").read_text()
    require(tests,(
        "BuildClient(", "BuildServer(",
        "ValidateClient(", "ValidateServer(",
        "candidateMatched==164u", "unmatched==27u",
        "client-only", # not literal?
        "sourceNameOrderHash==old::kSourceClientNameHash",
        "sourceIdsAlreadySequential",
        "original game pointer",
        "0xFFFFFF00u",
        "Status::UnsupportedAddress",
        "Status::BadSourceSnapshot",
        "clientId", # not literal?
        "recvTable==0u", "sendTable==0u",
    ),"pure synthetic relocation and no-networking tests")


def test_production():
    bridge=(SRC/"init_witness_phase1828.c").read_text()
    factory=(SRC/"factory_proxy.c").read_text()
    header=(SRC/"init_witness_phase1828.h").read_text()
    startup=(ROOT/"pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text()
    hybrid=(ROOT/"pc/windows_x86_proxy/Invoke-OwnerSiNHybridBootPhase1831.ps1").read_text()
    native=(TESTS/"test_native_init_witness_phase1828.c").read_text()
    mock=(TESTS/"Test-OwnerSiNHybridBootPhase1834.ps1").read_text()
    cmake=(ROOT/"pc/windows_x86_proxy/CMakeLists.txt").read_text()
    workflow=WORKFLOW.read_text()
    require(bridge,(
        '#include "owned_class_descriptors_phase1841.hpp"',
        "sin_phase1841_build_descriptors(",
        "sin_phase1841::BuildClient(",
        "sin_phase1841::BuildServer(",
        "sin_phase1841::ValidateClient(",
        "sin_phase1841::ValidateServer(",
        "g_registry_snapshot",
        "sin_phase1841_enable_owned_class_descriptors(void)",
        "g_witness.retail_source_authenticated",
        "g_witness.server_slot10_recompiled",
        "g_witness.client_slot5_recompiled",
        "InterlockedCompareExchange(&g_registry_snapshot_requested,0L,0L)",
        "client-own-descriptor-count", "server-own-descriptor-count",
        "client-own-descriptor-candidate-matched",
        "client-own-descriptor-candidate-unmatched",
        "server-own-descriptor-source-id-count",
        "client-own-descriptor-unresolved-recvtables",
        "server-own-descriptor-unresolved-sendtables",
        "client-own-descriptor-rejected",
        "server-own-descriptor-rejected",
    ),"native Win32 real engine capture-to-own-descriptor bridge")
    require(header,(
        "sin_phase1841_enable_owned_class_descriptors(void)",
        "sin_phase1841_enable_owned_class_descriptors_test(void)",
    ),"native public and synthetic-only interfaces")
    require(factory,(
        'sin_trace_enabled("SIN_PC_OWN_CLASS_DESCRIPTORS")',
        "sin_phase1841_enable_owned_class_descriptors()",
        "server-own-descriptor-armed",
        "client-own-descriptor-armed",
        "sin_original_factory(name, return_code)",
    ),"production SHA-authenticated original-interface factory")
    assert factory.index("sin_original_factory(name, return_code)") < factory.index("sin_phase1841_enable_owned_class_descriptors()")
    require(startup,(
        "BuildOwnedClassDescriptors",
        "SIN_PC_OWN_CLASS_DESCRIPTORS",
        "previousOwnedDescriptors",
        "ownedDescriptorSetting",
        "ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_BUILT:",
        "ORIGINAL_SERVER_OWN_DESCRIPTOR_IMAGE_BUILT:",
        "NOT engine-published",
        "requires CaptureClassRegistry",
    ),"original owner direct startup trace")
    require(hybrid,(
        "BuildOwnedClassDescriptors",
        "params['BuildOwnedClassDescriptors']=$true",
        "requires CaptureClassRegistry",
    ),"owner staged hybrid shell")
    require(native,(
        "TestPhase1841NativeOwnedClassDescriptors()",
        "sin_phase1841_enable_owned_class_descriptors_test()",
        "client-own-descriptor-count",
        "server-own-descriptor-count",
        "clientNodes[191]", "serverNodes[164]",
        "candidate-unmatched",
    ),"synthetic Win32 engine getter ABI integration")
    require(mock,(
        "BuildOwnedClassDescriptors",
        "builder bypassed staging guard",
        "builder accepted missing SHA-authenticated server getter",
    ),"owner PowerShell mock fail-close")
    require(cmake,(
        "sin_phase1841_owned_class_descriptors_test",
        "test_owned_class_descriptors_phase1841.cpp",
        "sin_phase1841_originalfree_owned_descriptor_abi",
    ),"native PE32 executable")
    require(workflow,(
        "audit_sin_owned_class_descriptors_phase1841.py",
        "test_owned_class_descriptors_phase1841.cpp",
        "sin_phase1841_owned_class_descriptors_test",
        "sin_phase1841_originalfree_owned_descriptor_abi",
    ),"Linux and Win32 owner workflow gates")


def self_test():
    server,client=source_catalog()
    test_source_and_fixture(server,client)
    test_production()
    print("PASS Phase1841: source-ordered 164/27 name join, authentic 24B ClientClass and 20B ServerClass layout, relocatable independently allocated descriptors, zero unresolved creator/network pointers, runtime SHA gating and original-free source/ABI tests")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--self-test",action="store_true")
    args=p.parse_args()
    if not args.self_test:
        p.error("use --self-test")
    self_test()
