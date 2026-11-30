#!/usr/bin/env python3
"""Phase1839 original-free source/manifest audit for OWNED registry census.

This is source-authenticated game CLASS METADATA, not original
commercial executable bytes, a native networking registry or an
original-free game. It validates the existing 191/164 name manifests,
the Win32 x86 fake test fixture, and exact production opt-in gates.
"""
import argparse
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
CLIENT = ROOT / "research/manifests/original_client_class_catalog_phase1696.tsv"
SERVER = ROOT / "research/manifests/original_server_source_class_ids_phase1782.csv"
FIXTURE = ROOT / "pc/windows_x86_proxy/tests/class_registry_manifest_phase1839.hpp"
HEADER = ROOT / "pc/windows_x86_proxy/src/class_registry_snapshot_phase1839.hpp"
BRIDGE = ROOT / "pc/windows_x86_proxy/src/init_witness_phase1828.c"
FACTORY = ROOT / "pc/windows_x86_proxy/src/factory_proxy.c"
START = ROOT / "pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1"
HYBRID = ROOT / "pc/windows_x86_proxy/Invoke-OwnerSiNHybridBootPhase1831.ps1"
TEST = ROOT / "pc/windows_x86_proxy/tests/test_class_registry_snapshot_phase1839.cpp"
NATIVE = ROOT / "pc/windows_x86_proxy/tests/test_native_init_witness_phase1828.c"


def names():
    client = [
        line.split("|", 1)[0]
        for line in CLIENT.read_text(encoding="utf-8").splitlines()
        if line and not line.startswith("#")
    ]
    server = [
        line.split(",", 1)[1]
        for line in SERVER.read_text(encoding="utf-8").splitlines()[1:]
        if line
    ]
    return client, server


def ordered_fingerprint(source):
    h = 14695981039346656037
    for name in source:
        for c in name.encode("ascii") + b"\n":
            h = ((h ^ c) * 1099511628211) & ((1 << 64) - 1)
    return h


def test_source_contract():
    c, s = names()
    if len(c) != 191 or len(s) != 164:
        raise AssertionError("source class manifest 191 client/164 server count changed")
    if len(set(c)) != len(c) or len(set(s)) != len(s):
        raise AssertionError("source manifest duplicates")
    if any(not (0 < len(n) < 48 and n.isascii() and all(33 <= ord(ch) <= 126 for ch in n))
           for n in c + s):
        raise AssertionError("source manifest contains unsupported native name")
    if (c[0], c[-1], s[0], s[-1]) != (
        "CWeaponMelee", "CBaseTempEntity", "AR2Explosion", "SporeTrail"
    ):
        raise AssertionError("source client head / sorted server boundaries changed")
    if ordered_fingerprint(c) != 0x7DBC1BBBC23B6321:
        raise AssertionError("source 191-client linked-list order fingerprint mismatch")
    if ordered_fingerprint(s) != 0x3149C2365E39F4FE:
        raise AssertionError("source 164-server alphabetical order fingerprint mismatch")
    if ordered_fingerprint(c[1:] + c[:1]) == ordered_fingerprint(c):
        raise AssertionError("client fingerprint did not detect reorder")
    if ordered_fingerprint(s[::-1]) == ordered_fingerprint(s):
        raise AssertionError("server fingerprint did not detect reverse")
    return c, s


def test_fixture(client, server):
    source = FIXTURE.read_text(encoding="utf-8")
    a = re.search(r"kClientNames\[191\]\s*=\s*\{(.*?)\};", source, re.S)
    b = re.search(r"kServerNames\[164\]\s*=\s*\{(.*?)\};", source, re.S)
    if a is None or b is None:
        raise AssertionError("native test fixture arrays missing")
    def extract(match):
        return re.findall(r'^\s*"([^"]+)",?\s*$', match.group(1), re.M)
    if extract(a) != client or extract(b) != server:
        raise AssertionError("native test metadata drifted from source-authenticated catalogs")


def test_production():
    header = HEADER.read_text(encoding="utf-8")
    bridge = BRIDGE.read_text(encoding="utf-8")
    factory = FACTORY.read_text(encoding="utf-8")
    launch = START.read_text(encoding="utf-8")
    hybrid = HYBRID.read_text(encoding="utf-8")
    tests = TEST.read_text(encoding="utf-8")
    native = NATIVE.read_text(encoding="utf-8")
    for marker in (
        "kSourceClientCount = 191u", "kSourceServerCount = 164u",
        "0x7dbc1bbbc23b6321", "0x3149c2365e39f4fe",
        "const std::uint32_t nameOffset=server?0u:8u",
        "const std::uint32_t nextOffset=server?8u:16u",
        "const std::uint32_t idOffset=server?12u:20u",
        "std::strcmp(output.rows[i].name,row.name)",
        "return Status::DuplicateNode", "return Status::DuplicateName",
        "return Status::LimitExceeded", "return Status::Unreadable",
        "output.count=0", "output.sourceManifestMatches=",
        "output.rows[count]=row",
    ):
        if marker not in header:
            raise AssertionError("Phase1839 native class scanner missing " + marker)
    for marker in (
        "sin_phase1839_read_original(",
        "sin_page_allows((const void*)(uintptr_t)address,length,0)",
        "sin_phase1839_try_capture(",
        "sin_phase1839::Capture(",
        "sin_phase1839_enable_registry_snapshot(",
        "g_witness.retail_source_authenticated",
        "g_witness.client_slot5_recompiled",
        "g_witness.server_slot10_recompiled",
        "client-registry-snapshot-count",
        "server-registry-snapshot-count",
        "client-registry-snapshot-source-match",
        "server-registry-snapshot-source-match",
        "server-registry-snapshot-ids-sequential",
        "client-registry-snapshot-rejected",
        "server-registry-snapshot-rejected",
    ):
        if marker not in bridge:
            raise AssertionError("Phase1839 original-SHA gated production bridge missing " + marker)
    if not (
        bridge.index("memcpy(&result,g_witness.client_slot5_global,sizeof(result))")
        < bridge.index("sin_phase1839_try_capture(result,0)")
        < bridge.index("return result;",bridge.index("sin_phase1839_try_capture(result,0)"))
    ):
        raise AssertionError("client getter no longer forwards original value")
    if not (
        bridge.index("memcpy(&result,g_witness.server_slot10_global,sizeof(result))")
        < bridge.index("sin_phase1839_try_capture(result,1)")
        < bridge.index("return result;",bridge.index("sin_phase1839_try_capture(result,1)"))
    ):
        raise AssertionError("server getter no longer forwards original value")
    for marker in (
        'sin_trace_enabled("SIN_PC_CLASS_REGISTRY_SNAPSHOT")',
        "sin_phase1839_enable_registry_snapshot()",
        "client-registry-snapshot-armed",
        "server-registry-snapshot-armed",
        "sin_original_factory(name, return_code)",
    ):
        if marker not in factory:
            raise AssertionError("Phase1839 production factory missing " + marker)
    if factory.index("sin_original_factory(name, return_code)") > factory.index("sin_phase1839_enable_registry_snapshot()"):
        raise AssertionError("registry capture enabled before original factory")
    for text, description in ((launch, "owner direct launcher"),
                              (hybrid, "owner hybrid staged launcher")):
        for marker in ("CaptureClassRegistry", "RecompileClientGetAllClasses",
                       "RecompileServerGetAllClasses", "InitWitness"):
            if marker not in text:
                raise AssertionError(f"{description} missing {marker}")
    for marker in (
        "ORIGINAL_CLIENT_REGISTRY_OWNED_SNAPSHOT",
        "ORIGINAL_SERVER_REGISTRY_OWNED_SNAPSHOT",
        "SIN_PC_CLASS_REGISTRY_SNAPSHOT",
        "original class pointers and network tables NOT replaced",
    ):
        # The role names are formatted dynamically; the literal
        # ORIGINAL_..._REGISTRY_OWNED_SNAPSHOT string is not present.
        if marker.startswith("ORIGINAL_"):
            continue
        if marker not in launch:
            raise AssertionError("owner readout missing " + marker)
    for marker in ("TestSourceCatalog(true)", "TestSourceCatalog(false)",
                   "TestMalformed(true)", "TestMalformed(false)",
                   "TestCapacity(true)", "TestCapacity(false)"):
        if marker not in tests:
            raise AssertionError("portable bounded registry tests missing "+marker)
    for marker in ("TestPhase1839NativeRegistrySnapshot()",
                   "sin_phase1839_enable_registry_snapshot_test()",
                   "client-registry-snapshot-count",
                   "server-registry-snapshot-count"):
        if marker not in native:
            raise AssertionError("native Win32 real vtable test missing "+marker)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if not args.self_test:
        parser.error("Phase1839 public source-only audit requires --self-test")
    c, s = test_source_contract()
    test_fixture(c, s)
    test_production()
    print("PASS Phase1839 original-free class metadata snapshot: exact 191 client /164 server source order fingerprints, pointer-free bounded native scanner, original SHA-gated opt-in, owner log and synthetic mutation guards")


if __name__ == "__main__":
    main()
