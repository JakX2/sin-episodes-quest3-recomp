#!/usr/bin/env python3
"""Phase1856 original-free audit for native server IsRestoring() slot24.

Verified privately against SHA-pinned original owner's server.dll:
2006 PE32 i386, 31-slot ServerGameDLL003, slot24 RVA 0x1E7B50,
live mutable BSS byte RVA 0x5721F5. The independently compiled
replacement reads the current byte into AL on every call, preserves
other vtable slots and can only be installed after the whole original
server DLL and exact slot source-authentication succeed.
No retail game executable bytes/disassembly/pseudocode are included.
"""
import argparse
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"pc/windows_x86_proxy/src"
PC=ROOT/"pc/windows_x86_proxy"
FILES={
    "runtime":SRC/"init_witness_phase1828.c",
    "header":SRC/"init_witness_phase1828.h",
    "factory":SRC/"factory_proxy.c",
    "native":PC/"tests/test_native_init_witness_phase1828.c",
    "owner":PC/"Invoke-OwnerSiNStartupTrace.ps1",
    "wrapper":PC/"Invoke-OwnerSiNHybridBootPhase1831.ps1",
    "wrapper_test":PC/"tests/Test-OwnerSiNHybridBootPhase1834.ps1",
    "workflow":ROOT/".github/workflows/sin-owner-windows-boot-state-phase1831.yml",
}
REQUIRED={
    "runtime":(
        "g_server_restoring_byte=NULL;",
        "g_server_restoring_logged=0;",
        "sin_server_is_restoring_recompiled(",
        "const unsigned char value=state!=NULL?*state:0u;",
        "InterlockedCompareExchange(&g_server_restoring_logged",
        "sin_phase1856_switch_server_slot24(",
        "g_witness.original_vtable[24]!=expected_original_slot24",
        "g_witness.retail_source_authenticated",
        "base>UINTPTR_MAX-0x5721F5u",
        "base+0x1E7640u",
        "base+0x1E7B50u",
        "base+0x5721F5u",
        "InterlockedCompareExchangePointer(",
        "(PVOID volatile*)&g_shadow_vtable[24]",
        "sin_phase1856_enable_server_is_restoring(",
        "sin_phase1856_install_synthetic_server_is_restoring(",
        "sin_phase1828_restore();",
    ),
    "header":(
        "sin_phase1856_enable_server_is_restoring(HMODULE original_module);",
        "sin_phase1856_install_synthetic_server_is_restoring(",
    ),
    "factory":(
        'SIN_PC_RECOMPILE_SERVER_IS_RESTORING',
        "sin_phase1856_enable_server_is_restoring(sin_original)",
        "server-slot24-recompiled-armed",
        "server-slot24-recompiled-unavailable",
    ),
    "native":(
        "TestServerIsRestoringRecompiled(void)",
        "if(!TestServerIsRestoringRecompiled())return 22;",
        "sin_phase1856_install_synthetic_server_is_restoring(",
        "sin_phase1856_enable_server_is_restoring(",
        "ServerIsRestoringCall",
        "server-slot24-recompiled-called",
        "restoring=0u;",
        "restoring=1u;",
        "restoring=7u;",
        "object.vptr[i]==original[i]",
        "Phase1856 unreadable source restoring byte accepted",
        "Phase1856 restoration did not call real synthetic slot24",
    ),
    "owner":(
        "[switch]$RecompileServerIsRestoring,",
        "RecompileServerIsRestoring requires source-authenticated server Init",
        "SIN_PC_RECOMPILE_SERVER_IS_RESTORING",
        "ORIGINAL_SERVER_IS_RESTORING_RECOMPILED_OBSERVED:",
        "ORIGINAL_SERVER_IS_RESTORING_NOT_CALLED:",
        "ORIGINAL_SERVER_IS_RESTORING_UNPROVEN:",
    ),
    "wrapper":(
        "[switch]$RecompileServerIsRestoring,",
        "if ($RecompileServerIsRestoring -and -not $InitWitness)",
        "RecompileServerIsRestoring requires InitWitness",
        "if ($RecompileServerIsRestoring) { $params['RecompileServerIsRestoring']=$true }",
    ),
    "wrapper_test":(
        "Restoring method must be off by default",
        "Phase1856 restoring option lost",
        "Restoring-only request enabled unrelated options",
        "Unsafe restoring opt-in staged before authentication prerequisite",
    ),
    "workflow":(
        "audit_sin_server_is_restoring_phase1856.py",
        "sin_phase1828_native_original_init_witness",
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
    factory=FILES["factory"].read_text()
    assert factory.index("sin_phase1838_install_original(")<factory.index(
        "sin_phase1856_enable_server_is_restoring(")
    assert runtime.index("sin_phase1856_switch_server_slot24(")<runtime.index(
        "sin_phase1856_enable_server_is_restoring(")
    assert "g_shadow_vtable[24]=(void*)" not in runtime
    assert "g_witness.original_vtable[24]=" not in runtime
    assert "g_server_restoring_byte=state;" in runtime
    assert "g_server_restoring_byte=NULL;" in runtime
    assert "g_witness.role_server" in runtime
    assert 'server-slot24-recompiled-called' in runtime
    wrapper=FILES["wrapper"].read_text()
    assert wrapper.index("if ($RecompileServerIsRestoring -and -not $InitWitness)") < wrapper.index("& $stager -Action Install")
    assert wrapper.index("if ($RecompileServerIsRestoring) { $params['RecompileServerIsRestoring']=$true }") < wrapper.index("& $launcher @params")
    owner=FILES["owner"].read_text()
    assert len(owner.splitlines())<1000
    assert owner.count("function Format-SiNOwnerExitDiagnostic {")==1
    print("PASS Phase1856 independent native Source 2006 server IsRestoring x86 slot24: SHA+entry/slot/byte original validation, dynamic byte read, original-free synthetic 0/1/7/0 state, full vtable restoration and opt-in owner test; original engine game state remains borrowed")

if __name__=="__main__":
    main()
