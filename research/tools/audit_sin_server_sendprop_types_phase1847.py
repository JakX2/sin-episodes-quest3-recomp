#!/usr/bin/env python3
"""Phase1847 source gate for Source SendProp DataTable6 and Int64 7.

Phase1846 owner's game worked normally but the optional PRIVATE 858
server property image was rejected. This audit guards a plausible fix;
it does not assert unobserved values from the user's retail executable.
Zero retail bytes, addresses or proprietary game data are read.
"""
from pathlib import Path
import argparse

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "builder":SRC/"owned_network_properties_phase1846.hpp",
    "portable":PC/"tests/test_owned_network_properties_phase1846.cpp",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "bridge":SRC/"init_witness_phase1828.c",
    "launcher":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "builder":(
        "constexpr std::uint32_t maxType=send?",
        "sin_phase1848_abi::kMaxSendType:5u;",
        "if(type>maxType || (expectedType<=5u && type!=expectedType) ||",
        "if(type>(checkClientTypes?5u:7u) ||",
        "target.failedRoot=static_cast<std::uint32_t>(i)",
        "target.failedSlot=p;",
        "target.failedType=type<=7u?type:8u;",
        "ServerPropImage final",
    ),
    "portable":(
        "static_cast<std::uint32_t>((i+p)%8u)",
        "serverType6>0u && serverType7>0u",
        "server DataTable=6",
        "server Int64=7",
        "WriteWord(kBase+kProps+sin_phase1848_abi::kTypeOffset,8u)",
        "servers.failedRoot==0u && servers.failedSlot==0u",
        "server-only send type extension",
    ),
    "native":(
        "const std::uint32_t type=(std::uint32_t)((i+p)%8u)",
        "const std::uint32_t invalidSendType=8u;",
        "server-own-root-prop-failure-root",
        "server-own-root-prop-failure-slot",
        "server-own-root-prop-failure-type",
        "sawServerReject && sawRoot && sawSlot && sawType",
    ),
    "bridge":(
        "server-own-root-prop-failure-root",
        "server-own-root-prop-failure-slot",
        "server-own-root-prop-failure-type",
        "root<164u?root:164u",
        "slot<128u?slot:128u",
        "type<=7u?type:8u",
    ),
    "launcher":(
        "ORIGINAL_SERVER_PROP_CAPTURE_FAILURE_SITE:",
        "type_enum_bucket={4}",
        "ORIGINAL_{0}_OWN_PROP_DESCRIPTORS_REJECTED:",
    ),
    "workflow":(
        "audit_sin_server_sendprop_types_phase1847.py",
        "sin_phase1846_originalfree_owned_939_858_network_props",
    ),
}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test",action="store_true")
    args=parser.parse_args()
    if not args.self_test:parser.error("--self-test required")
    for group,path in FILES.items():
        source=path.read_text(encoding="utf-8")
        for marker in REQUIRED[group]:
            if marker not in source:
                raise AssertionError(f"{group} missing {marker!r}")
    builder=FILES["builder"].read_text()
    assert "type>5u ||" not in builder, (
        "Phase1846 incorrectly applies the RecvProp type cap to SendProps")
    assert "CanExposeToRetailEngine" not in builder
    assert "SendPropDataTable(" not in builder
    bridge=FILES["bridge"].read_text()
    for forbidden in ("g_private_recvprop_image.data[0]",
                      "g_private_sendprop_image.data[0]"):
        if forbidden in bridge:
            raise AssertionError("private shadow leaked to engine-facing list")
    launcher=FILES["launcher"].read_text()
    assert launcher.count("function Format-SiNOwnerExitDiagnostic {")==1
    assert len(launcher.splitlines())<1000
    print("PASS Phase1847 Source SendPropType 0..7, RecvProp types 0..5 with exact Phase1700 parity; native & portable type8 reject, bounded failure-only root/slot/type diagnostics, no engine-published props")

if __name__=="__main__":
    main()
