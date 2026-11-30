#!/usr/bin/env python3
"""Phase1836: exact original 2006 PE32 client VClient011 GetAllClasses.

Private --client verifies WHOLE owner original client.dll SHA256, complete
48-pointer vtable SHA, exact slot5 target, entire six-byte x86 MOV EAX,[disp32]
RET and the global's location in writable zero-fill .data/BSS.

Public --self-test constructs only synthetic constants, records no original
binary bytes and never needs / loads any commercial game DLL.
"""
import argparse
import hashlib
import pathlib
import struct

from audit_sin_native_client_slot29_phase1835 import (
    CLIENT_SHA256, VTABLE_SHA256, ORIGINAL_IMAGE_BASE,
    ORIGINAL_VTABLE_VA, SLOT_COUNT, digest, local_pe_sections,
    original_va_bytes,
)

SLOT_INDEX = 5
SLOT_VA = 0x240FD990
SLOT_RVA = SLOT_VA - ORIGINAL_IMAGE_BASE
GLOBAL_VA = 0x2433FD90
GLOBAL_RVA = GLOBAL_VA - ORIGINAL_IMAGE_BASE
METHOD_BYTES = 6
METHOD_SHA256 = "de7983e64b69321348f64408db25c7f2a4215cf4201e17d4e10eb2f43a64d41e"


def decode_original_slot5(data: bytes) -> int:
    """Full 6-byte x86 A1 disp32 C3: MOV EAX,DWORD PTR [disp32]; RET."""
    if len(data) != METHOD_BYTES or data[0] != 0xA1 or data[5] != 0xC3:
        raise ValueError("not a complete six-byte absolute pointer getter")
    return struct.unpack_from("<I", data, 1)[0]


def validate_bss_location(sections, global_rva=GLOBAL_RVA) -> None:
    for name, section_rva, virtual_size, raw_size, file_offset in sections:
        if name != ".data":
            continue
        rel = global_rva - section_rva
        if rel < 0 or rel + 4 > virtual_size:
            raise ValueError("client-class pointer outside original .data")
        if rel < raw_size:
            raise ValueError("client-class pointer not in original BSS tail")
        if file_offset < 0:
            raise ValueError("invalid section file offset")
        return
    raise ValueError("required original .data section missing")


def verify_metadata(vtable: bytes, function: bytes, sections) -> None:
    if len(vtable) != SLOT_COUNT * 4 or digest(vtable) != VTABLE_SHA256:
        raise ValueError("complete original 48-slot vtable mismatch")
    pointer, = struct.unpack_from("<I", vtable, SLOT_INDEX * 4)
    if pointer != SLOT_VA:
        raise ValueError("original VClient011 slot5 does not select source method")
    if digest(function) != METHOD_SHA256:
        raise ValueError("complete original slot5 function SHA mismatch")
    if decode_original_slot5(function) != GLOBAL_VA:
        raise ValueError("original native getter references unexpected global")
    validate_bss_location(sections)


def verify_original(path: pathlib.Path) -> None:
    binary = path.read_bytes()
    if hashlib.sha256(binary).hexdigest() != CLIENT_SHA256:
        raise ValueError("not the exact unmodified owner-original client.dll")
    sections = local_pe_sections(binary)
    table = original_va_bytes(binary, sections, ORIGINAL_VTABLE_VA, SLOT_COUNT * 4, ".rdata")
    code = original_va_bytes(binary, sections, SLOT_VA, METHOD_BYTES, ".text")
    verify_metadata(table, code, sections)


def source_check() -> None:
    root = pathlib.Path(__file__).resolve().parents[2]
    bridge = (root / "pc/windows_x86_proxy/src/init_witness_phase1828.c").read_text(encoding="utf-8")
    proxy = (root / "pc/windows_x86_proxy/src/factory_proxy.c").read_text(encoding="utf-8")
    owner = (root / "pc/windows_x86_proxy/Invoke-OwnerSiNStartupTrace.ps1").read_text(encoding="utf-8")
    expected = (
        "sin_client_get_all_classes_recompiled(",
        "client_slot5_global",
        "memcpy(&result,g_witness.client_slot5_global,sizeof(result))",
        "0x0FD990u", "0x33FD90u",
        "table[5]!=expected_original_slot5",
        "sin_page_allows(client_slot5_global,sizeof(void*),0)",
        "sin_full_original_sha256(original,server_role)",
    )
    for marker in expected:
        if marker not in bridge:
            raise ValueError("GetAllClasses production source missing " + marker)
    for marker in (
        'SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES',
        'sin_phase1836_install_original(',
        'sin_original_factory(name, return_code)',
        'client-slot5-recompiled-armed'
    ):
        if marker not in proxy:
            raise ValueError("GetAllClasses factory opt-in source missing " + marker)
    if proxy.index("sin_original_factory(name, return_code)") > proxy.index("sin_phase1836_install_original("):
        raise ValueError("GetAllClasses source install before original factory")
    for marker in ('RecompileClientGetAllClasses', 'client-slot5-recompiled-called'):
        if marker not in owner:
            raise ValueError("owner trace missing live GetAllClasses event " + marker)


def self_test() -> None:
    source_check()
    synthetic_code = b"\xA1" + struct.pack("<I", GLOBAL_VA) + b"\xC3"
    assert digest(synthetic_code) == METHOD_SHA256
    assert decode_original_slot5(synthetic_code) == GLOBAL_VA
    for i in range(METHOD_BYTES):
        bad = bytearray(synthetic_code)
        bad[i] ^= 0x01
        assert digest(bad) != METHOD_SHA256
    for invalid in (b"", b"\xC3", b"\xA1" + struct.pack("<I", GLOBAL_VA) + b"\x90"):
        try:
            decode_original_slot5(invalid)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid original getter accepted")
    # Artificial section metadata models the source's zero-fill .data tail:
    # memory exists at run time, but the original file has no raw pointer.
    fake_sections = [(".data", GLOBAL_RVA - 0x400, 0x800, 0x200, 0)]
    validate_bss_location(fake_sections)
    for bad_sections in (
        [(".data", GLOBAL_RVA - 0x100, 0x800, 0x200, 0)],
        [(".data", GLOBAL_RVA - 0x1000, 0x100, 0x100, 0)],
        [],
    ):
        try:
            validate_bss_location(bad_sections)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid BSS backing accepted")
    fake_table = bytearray(b"".join(struct.pack("<I", ORIGINAL_IMAGE_BASE + 0x1000 + i * 0x10)
                                   for i in range(SLOT_COUNT)))
    struct.pack_into("<I", fake_table, SLOT_INDEX * 4, SLOT_VA)
    assert digest(fake_table) != VTABLE_SHA256
    try:
        verify_metadata(bytes(fake_table), synthetic_code, fake_sections)
    except ValueError:
        pass
    else:
        raise AssertionError("fabricated original pointer table accepted")
    print("PASS Phase1836 source/auth ABI: original 6-byte x86 GetAllClasses, exact 48-slot pointer source, zero-fill BSS range and synthetic mutations")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--client", type=pathlib.Path)
    args = parser.parse_args()
    if not args.self_test and args.client is None:
        parser.error("provide --self-test and/or owner-private --client")
    if args.self_test:
        self_test()
    if args.client is not None:
        source_check()
        verify_original(args.client)
        print("PASS Phase1836 original PE32 VClient011 GetAllClasses exact full client SHA, slot5 body SHA, 48-slot table SHA, relocated source BSS getter")
