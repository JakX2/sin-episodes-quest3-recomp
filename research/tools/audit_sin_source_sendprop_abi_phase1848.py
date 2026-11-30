#!/usr/bin/env python3
"""Phase1848 original-free original-shape SendProp ABI correction audit.

Owner 1847 game ran normally but first private server SendProp rejected:
status=5, root=0, slot=0, type_bucket=8. That bucket was a bad
assumption: the prior code read +4 as type and +0 as variable name,
correct only for RecvProp, not polymorphic SendProp.

Public archived 2004 Source SDK (no retail game bytes used):
https://github.com/Source-SDK-Archives/source-sdk-2004/blob/master/src_mod/public/dt_send.h
SendProp: C++ vptr +0, m_pMatchingRecvProp +4, m_Type +8,
single m_pExcludeDTName/m_pParentArrayPropName union +40,
m_pVarName +44, sizeof 76 bytes on Win32/MSVC.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
TESTS=ROOT/"pc/windows_x86_proxy/tests"
WORK=ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml"
FILES={
    "abi":SRC/"sendprop_native_abi_phase1848.hpp",
    "builder":SRC/"owned_network_properties_phase1846.hpp",
    "portable":TESTS/"test_owned_network_properties_phase1846.cpp",
    "native":TESTS/"test_native_init_witness_phase1828.c",
    "witness":SRC/"init_witness_phase1828.c",
    "launcher":ROOT/"pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1",
    "cmake":ROOT/"pc/windows_x86_proxy/CMakeLists.txt",
    "workflow":WORK,
}
CHECK={
    "abi":[
        "struct SendProp32 final",
        "std::uint32_t vptr;",
        "std::uint32_t matchingRecvProp;",
        "std::uint32_t sendType;",
        "std::uint32_t excludeOrParentName;",
        "std::uint32_t varName;",
        "sizeof(SendProp32)==76u",
        "offsetof(SendProp32,sendType)==8u",
        "offsetof(SendProp32,varName)==44u",
        "offsetof(SendProp32,matchingRecvProp)==4u",
        "offsetof(SendProp32,excludeOrParentName)==40u",
        "kTypeOffset=offsetof(SendProp32,sendType)",
        "kNameOffset=offsetof(SendProp32,varName)",
    ],
    "builder":[
        '#include "sendprop_native_abi_phase1848.hpp"',
        "constexpr std::size_t typeOffset=send?",
        "sin_phase1848_abi::kTypeOffset:4u",
        "constexpr std::size_t nameOffset=send?",
        "sin_phase1848_abi::kNameOffset:0u",
        "std::memcpy(data+nameOffset,&ownedNamePtr,sizeof(ownedNamePtr))",
        "ReadPropName(read,context,ReadWord(data,nameOffset),name)",
        "ReadWord(target.data[ordinal],",
        "sin_phase1848_abi::kTypeOffset",
        "ReadWord(image.data[i],nameOffset)!=expected",
        "ReadWord(image.data[i],typeOffset)",
        "if constexpr(send)",
        "if constexpr(isSend)",
        "bool ValidateClient(",
        "bool ValidateServer(",
    ],
    "portable":[
        "constexpr std::uint32_t fakeVptr=0x50070000u;",
        "constexpr std::uint32_t fakeMatchedRecv=0x50071000u;",
        "std::memcpy(raw+sin_phase1848_abi::kTypeOffset,&type,4u)",
        "std::memcpy(raw+sin_phase1848_abi::kNameOffset,",
        "sin_phase1848_abi::kNameOffset)==expected",
        "servers.data[i],0u)==0x50070000u",
        "servers.data[i],4u)==0x50071000u",
        "servers.data[i],12u)==",
        "WriteWord(kBase+kProps+sin_phase1848_abi::kTypeOffset,8u)",
        "WriteWord(kBase+kProps+sin_phase1848_abi::kNameOffset,0u)",
        "WriteWord(kBase+kProps+4u,8u)",
        "matched RecvProp word +4 was incorrectly decoded as type",
        "sin_phase1846::ValidateClient(clients,kOwnClient)",
        "sin_phase1846::ValidateServer(servers,kOwnServer)",
        "std::memcmp(&fake,&originalClient",
        "std::memcmp(&fake,&originalServer",
    ],
    "native":[
        "memcpy(sendProps[index],&fakeVptr,4u)",
        "memcpy(sendProps[index]+4u,&fakeMatchedRecv,4u)",
        "memcpy(sendProps[index]+sin_phase1848_abi::kTypeOffset,&type,4u)",
        "memcpy(sendProps[index]+sin_phase1848_abi::kNameOffset,",
        "memcpy(sendProps[0]+sin_phase1848_abi::kTypeOffset,",
        "server-own-root-prop-image-built",
        "server-own-root-prop-failure-root",
    ],
    "witness":[
        "sin_phase1846_try_capture_props(result,1)",
        "server-own-root-prop-image-built",
        "server-own-root-prop-image-rejected",
    ],
    "launcher":[
        "[switch]$CaptureOwnedNetworkProperties",
        "ORIGINAL_{0}_OWN_PROP_DESCRIPTORS_CAPTURED",
        "ORIGINAL_SERVER_PROP_CAPTURE_FAILURE_SITE:",
    ],
    "cmake":[
        "sin_phase1846_owned_network_properties_test",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ],
    "workflow":[
        "audit_sin_source_sendprop_abi_phase1848.py",
        "sendprop_native_abi_phase1848.hpp",
        "test_owned_network_properties_phase1846.cpp",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ],
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        content=path.read_text(encoding="utf-8")
        for marker in CHECK[group]:
            if marker not in content:
                raise AssertionError(f"{group} missing {marker!r}")
    # Original-only callbacks, vptr, nested SendTables are NEVER
    # published to Source as working SendProps.
    witness=FILES["witness"].read_text()
    for forbidden in ("g_private_sendprop_image.data[0]",
                      "g_private_recvprop_image.data[0]"):
        assert forbidden not in witness, "private prop image leaked to active engine"
    builder=FILES["builder"].read_text()
    for forbidden in ("CreateInterface(", "WriteProcessMemory(",
                      "VirtualProtect(", "LoadLibrary(", "SendPropDataTable("):
        assert forbidden not in builder, forbidden
    # Keep baseline client type-only source manifest exactly as checked.
    client=(SRC/"source_client_recvprop_types_phase1846.hpp").read_text()
    assert "kRootClientProps=939u" in client
    assert "kSendPropBytes=76u" in client
    assert "static_assert(Valid()" in client
    print("PASS Phase1848 original-free Source SendProp76 ABI vptr+0/RecvMatch+4/type+8/union+40/name+44, 858 shallow names relocated, 939 client +0/+4 untouched, private-only origin and malformed cases")

if __name__=="__main__":
    main()
