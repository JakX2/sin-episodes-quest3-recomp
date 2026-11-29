#!/usr/bin/env python3
"""Phase1823: original-owner SHA-gated READ-ONLY live process ConVar auditor.

Inspects ONLY the source form of the existing native Win32 owner
factory probe extended with --observe-live-pid. The owner explicitly
chooses an already running trusted 32-bit original SiN process;
on-disk server.dll full SHA256 must match BEFORE opening for reads.
No original engine game process is used by public hosted tests.

This static audit prevents accidental remote writes, DLL injection,
debug attach, memory dumps and unpinned original game DLL usage.
"""
import argparse
import hashlib
import re
from pathlib import Path
from audit_sin_original_engine_usermessage_phase1801 import PE

SERVER_SHA="568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
EXPECTED_ROUTINES={
 0x2225BC00:(54,"ae64860fe353fa8bd122b8efa1f5127ff790fb1953ba7f98114e754aff263e63"),
 0x2225B350:(36,"50c3e598b1df6830d64182a4506af9a325a5f55036460d13661af27b2765fc79"),
 0x221E6450:(35,"93b09228e176da1f87b61fb302a3e761389c8f67a788ec1f3e382ddb22df8470"),
}
ORIGINAL_SOURCE_RVAS=(
 "0x57AC28u", "0x57AC2Cu",
 "0x5721A0u", "0x5721C4u",
 "0x571C58u", "0x575E68u", "0x572CB8u",
)
def source_check():
    root=Path(__file__).resolve().parents[2]
    text=(root/"research/tools/sin_win32_factory_probe_phase657.cpp").read_text(
        encoding="utf-8")
    if "<tlhelp32.h>" not in text or "<cerrno>" not in text:
        raise ValueError("Phase1823 native Windows readonly ToolHelp source missing")
    left="int inspect_owner_live_server_convars(DWORD pid) noexcept {"
    right="bool inspect(const char* path,const ModuleExpected& spec) noexcept {"
    if left not in text or right not in text:
        raise ValueError("owner read-only live ConVar function not in existing trusted probe")
    block=text.split(left,1)[1].split(right,1)[0]
    required=(
        "CreateToolhelp32Snapshot(",
        "TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32",
        'lstrcmpiA(module.szModule,"server.dll")',
        "retail_sha256(module.szExePath,kModules[1].sha256)",
        "PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ",
        "OpenProcess(",
        "ReadProcessMemory(",
        "CloseHandle(",
        "read_other_process_dword(",
        "read_other_process_byte(",
        "std::array<std::uint32_t,64> seen",
        "phase1823",
        "owner_live_convar_snapshot",
        "original_disk_sha256_accepted",
        "game_dll_init_return_observed",
        "remote_memory_writes",
        "remote_original_code_calls",
        "server_autogame_initialized_flag",
        "module.modBaseSize<0x57AC30u",
    )+ORIGINAL_SOURCE_RVAS
    for needle in required:
        if needle not in text:
            raise ValueError("live process observation source witness missing "+needle)
    if block.index("retail_sha256(module.szExePath,kModules[1].sha256)") > block.index(
        "OpenProcess("):
        raise ValueError("remote process was opened BEFORE original server module SHA")
    # Scan only executable source, not comments that describe forbidden
    # permissions we intentionally REFUSE to request.
    source_code=re.sub(r'//[^\\n]*', '', block)
    for prohibited in (
        "WriteProcessMemory", "VirtualAllocEx", "VirtualProtectEx",
        "CreateRemoteThread", "DebugActiveProcess", "PROCESS_VM_WRITE",
        "PROCESS_VM_OPERATION", "PROCESS_ALL_ACCESS", "MiniDumpWriteDump",
        "GetProcAddress(", "LoadLibraryExA(", "TerminateProcess(",
        "SetThreadContext(", "SuspendThread(",
    ):
        if prohibited in source_code:
            raise ValueError("Phase1823 violates strict remote-read-only contract: "+
                             prohibited)
    if 'std::strcmp(argv[1],"--observe-live-pid")' not in text:
        raise ValueError("explicit owner live PID opt-in CLI not enforced")
    if "parse_owner_decimal_pid(argv[2],requested)" not in text:
        raise ValueError("bounded owner PID parser not enforced")
    if 'std::strcmp(argv[1],"--phase1823-self-test")' not in text:
        raise ValueError("public original-free test mode absent")
    if "int main(int argc,char** argv)" not in text:
        raise ValueError("legacy owner factory probe main unexpectedly removed")
    return True
def audit(data):
    source_check()
    if hashlib.sha256(data).hexdigest()!=SERVER_SHA:
        raise ValueError("whole unchanged original retail server.dll SHA256 mismatch")
    p=PE(data)
    if p.base!=0x22000000:
        raise ValueError("unexpected original PE32 server image base")
    for addr,(size,digest) in EXPECTED_ROUTINES.items():
        if hashlib.sha256(p.read(addr,size)).hexdigest()!=digest:
            raise ValueError("original complete ConVar function SHA256 mismatch "+
                             hex(addr))
    return {
        "whole_original_server_sha256":True,
        "source_rvas":list(ORIGINAL_SOURCE_RVAS),
        "native_original_convar_methods_authenticated":3,
        "reads_running_original_server_process_memory":True,
        "on_disk_sha256_before_open":True,
        "remote_read_permission_only":True,
        "read_only_convar_node_limit":64,
        "remote_original_code_calls":0,
        "remote_memory_writes":0,
        "does_not_prove_original_Init_success":True,
    }
def self_test():
    assert source_check()
    assert len(ORIGINAL_SOURCE_RVAS)==7
    try:
        audit(b"MZ"+bytes(256))
    except ValueError as exc:
        assert "whole unchanged original retail" in str(exc)
    else:
        raise AssertionError("counterfeit original server accepted")
    print("PASS Phase1823 SHA-pinned owner-only live original ConVar snapshot source, 7 globals, no remote writes/injection/vcalls, fake-original rejection")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--self-test",action="store_true")
    p.add_argument("--server",type=Path)
    opt=p.parse_args()
    if not opt.self_test and not opt.server:
        p.error("specify --self-test or --server /private/server.dll")
    if opt.self_test:self_test()
    if opt.server:
        print("PASS Phase1823 read-only original source ABI:",audit(opt.server.read_bytes()))
