#!/usr/bin/env python3
"""Phase1837: 2006 PE32 original ServerGameDLL003::GetAllServerClasses.

Owner-local --server validates the *entire* unmodified original binary
SHA256, complete 31-pointer source vtable SHA256, exact vtable slot10,
the entire x86 getter body, absolute BSS operand and writable
zero-filled (.data virtual > raw) pointer storage.

Public --self-test uses synthetic bytes and synthetic table/section
metadata; no commercial binary, original code or pointer is uploaded.
"""
import argparse
import hashlib
from pathlib import Path
import struct

ORIGINAL_SERVER_SHA256 = "568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650"
SERVER_IMAGE_BASE = 0x22000000
VTABLE_VA = 0x22442EFC
VTABLE_SHA256 = "97e42f1905b28e6aad0e3de21473d12725c49b25980be4a5db285333774a8299"
VTABLE_COUNT = 31
GETTER_SLOT = 10
GETTER_VA = 0x221E7C30
GETTER_SHA256 = "1c1399619145a7557c82a9eaff844cfce9843307dfbcf92861c94fbd757494ac"
GETTER_LENGTH = 6
GLOBAL_VA = 0x22589050
GLOBAL_RVA = GLOBAL_VA - SERVER_IMAGE_BASE


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def decode_absolute_getter(data: bytes) -> int:
    if len(data) != GETTER_LENGTH or data[0] != 0xA1 or data[5] != 0xC3:
        raise ValueError("not a complete six-byte MOV EAX,[disp32]; RET")
    return struct.unpack_from("<I", data, 1)[0]


def sections_of_pe32(raw: bytes):
    if len(raw) < 0x200 or raw[:2] != b"MZ":
        raise ValueError("missing MZ signature")
    peoff = struct.unpack_from("<I", raw, 0x3C)[0]
    if peoff < 0x40 or peoff + 24 > len(raw) or raw[peoff:peoff + 4] != b"PE\0\0":
        raise ValueError("invalid PE offset/signature")
    machine, count, _, _, _, optsize = struct.unpack_from("<HHIIIH", raw, peoff + 4)
    if machine != 0x14C or count < 2:
        raise ValueError("not original Win32 x86 PE")
    opt = peoff + 24
    if optsize < 0x60 or opt + optsize > len(raw):
        raise ValueError("invalid PE32 optional header")
    if struct.unpack_from("<H", raw, opt)[0] != 0x10B:
        raise ValueError("not PE32")
    if struct.unpack_from("<I", raw, opt + 28)[0] != SERVER_IMAGE_BASE:
        raise ValueError("unexpected source image base")
    hdr = opt + optsize
    sections = []
    for i in range(count):
        off = hdr + i * 40
        if off + 40 > len(raw):
            raise ValueError("truncated section header")
        name = raw[off:off + 8].split(b"\0", 1)[0].decode("ascii")
        vsize, rva, rawsize, rawoff = struct.unpack_from("<IIII", raw, off + 8)
        sections.append((name, rva, vsize, rawsize, rawoff))
    return sections


def original_file_bytes(raw: bytes, sections, va: int, length: int, required: str) -> bytes:
    rva = va - SERVER_IMAGE_BASE
    if rva < 0 or length < 1:
        raise ValueError("invalid original VA/length")
    for name, srva, vsize, rawsize, rawoff in sections:
        if name != required:
            continue
        rel = rva - srva
        if rel >= 0 and rel + length <= min(vsize, rawsize):
            pos = rawoff + rel
            if pos + length <= len(raw):
                return raw[pos:pos + length]
    raise ValueError("original method/vtable not file-backed in expected section")


def validate_server_bss(sections) -> None:
    for name, rva, vsize, rawsize, rawoff in sections:
        if name != ".data":
            continue
        rel = GLOBAL_RVA - rva
        if rel < 0 or rel + 4 > vsize:
            raise ValueError("original class list global outside virtual .data")
        if rel < rawsize:
            raise ValueError("class list global unexpectedly file-backed")
        return
    raise ValueError("server .data section not present")


def verify_metadata(vtable: bytes, body: bytes, sections) -> None:
    if len(vtable) != VTABLE_COUNT * 4 or sha(vtable) != VTABLE_SHA256:
        raise ValueError("complete original server 31-entry vtable digest mismatch")
    pointer, = struct.unpack_from("<I", vtable, GETTER_SLOT * 4)
    if pointer != GETTER_VA:
        raise ValueError("original ServerGameDLL003 slot10 method mismatch")
    if sha(body) != GETTER_SHA256:
        raise ValueError("entire original six-byte getter digest mismatch")
    if decode_absolute_getter(body) != GLOBAL_VA:
        raise ValueError("original slot10 references wrong BSS global")
    validate_server_bss(sections)


def verify_original(path: Path) -> None:
    raw = path.read_bytes()
    if sha(raw) != ORIGINAL_SERVER_SHA256:
        raise ValueError("whole unmodified owner-original server SHA mismatch")
    sections = sections_of_pe32(raw)
    vtable = original_file_bytes(raw, sections, VTABLE_VA, VTABLE_COUNT * 4, ".rdata")
    body = original_file_bytes(raw, sections, GETTER_VA, GETTER_LENGTH, ".text")
    verify_metadata(vtable, body, sections)


def source_check() -> None:
    root = Path(__file__).resolve().parents[2]
    bridge = (root / "pc/windows_x86_proxy/src/init_witness_phase1828.c").read_text(encoding="utf-8")
    proxy = (root / "pc/windows_x86_proxy/src/factory_proxy.c").read_text(encoding="utf-8")
    launch = (root / "pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text(encoding="utf-8")
    tests = (root / "pc/windows_x86_proxy/tests/test_native_init_witness_phase1828.c").read_text(encoding="utf-8")
    for marker in (
        "sin_server_get_all_classes_recompiled(",
        "memcpy(&result,g_witness.server_slot10_global,sizeof(result))",
        "sin_full_original_sha256(original,server_role)",
        "server_slot10_opt_in",
        "server_slot10_global",
        "table[10]!=expected_original_slot10",
        "sin_page_allows(server_slot10_global,sizeof(void*),0)",
        "base+0x1E7C30u",
        "base+0x589050u",
        "sin_phase1837_install_original(",
    ):
        if marker not in bridge:
            raise ValueError("Phase1837 native source missing " + marker)
    for marker in (
        'sin_trace_enabled("SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES")',
        "sin_phase1837_install_original(",
        "server-slot10-recompiled-armed",
        "sin_original_factory(name, return_code)",
    ):
        if marker not in proxy:
            raise ValueError("Phase1837 factory source missing " + marker)
    if proxy.index("sin_original_factory(name, return_code)") > proxy.index("sin_phase1837_install_original("):
        raise ValueError("server replacement attempted before original factory")
    for marker in (
        "RecompileServerGetAllClasses",
        "SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES",
        "ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED",
        "server-slot10-recompiled-called",
    ):
        if marker not in launch:
            raise ValueError("Phase1837 owner trace missing " + marker)
    for marker in (
        "TestServerGetAllClassesRecompiled()",
        "sin_phase1837_install_synthetic_server_slot10(",
        "unreadable original server source global accepted",
        "server original Init ABI altered by slot10",
    ):
        if marker not in tests:
            raise ValueError("Phase1837 native x86 test omitted " + marker)


def self_test():
    source_check()
    synthetic = b"\xA1" + struct.pack("<I", GLOBAL_VA) + b"\xC3"
    assert sha(synthetic) == GETTER_SHA256
    assert decode_absolute_getter(synthetic) == GLOBAL_VA
    for i in range(GETTER_LENGTH):
        bad = bytearray(synthetic)
        bad[i] ^= 1
        assert sha(bad) != GETTER_SHA256
    for invalid in (b"", b"\xC3", b"\xA1" + struct.pack("<I", GLOBAL_VA) + b"\x90"):
        try:
            decode_absolute_getter(invalid)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid synthetic getter accepted")
    fake_sections = [(".data", GLOBAL_RVA - 0x500, 0x800, 0x200, 0)]
    validate_server_bss(fake_sections)
    for invalid in (
        [(".data", GLOBAL_RVA - 0x50, 0x500, 0x200, 0)],
        [(".data", GLOBAL_RVA - 0x500, 0x100, 0x100, 0)],
        [],
    ):
        try:
            validate_server_bss(invalid)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid source BSS location accepted")
    fake_table = bytearray(b"".join(struct.pack("<I", SERVER_IMAGE_BASE+0x2000+i*16)
                                   for i in range(VTABLE_COUNT)))
    struct.pack_into("<I", fake_table, GETTER_SLOT*4, GETTER_VA)
    assert sha(fake_table) != VTABLE_SHA256
    try:
        verify_metadata(bytes(fake_table), synthetic, fake_sections)
    except ValueError:
        pass
    else:
        raise AssertionError("fabricated source table accepted")
    print("PASS Phase1837 exact original server slot10 six-byte x86 MOV pointer getter; 31-slot vtable; zero-filled server BSS; fake SHA/table/operand rejection")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--server", type=Path, help="owner-local unmodified original server.dll only")
    args = parser.parse_args()
    if not args.self_test and args.server is None:
        parser.error("provide --self-test and/or --server")
    if args.self_test:
        self_test()
    if args.server is not None:
        source_check()
        verify_original(args.server)
        print("PASS Phase1837 owner original server full SHA, original 31-vtable SHA, exact virtual slot10 six-byte getter and zero-filled BSS pointer")
