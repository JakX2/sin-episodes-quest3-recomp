#!/usr/bin/env python3
"""Phase1835 original PE32 client vtable slot29 independent micro-recompilation.

Local owner-only --client checks the *entire unchanged original* 2006 PE32
client.dll SHA256 and the original vtable/body metadata. Public --self-test
uses invented synthetic bytes only. No original DLL bytes are committed/logged.
"""
import argparse
import hashlib
import pathlib
import struct

CLIENT_SHA256 = "6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d"
VTABLE_SHA256 = "9d28eccf91315f7a6ecc2394386d7b4077919d8649d34297a951eb7a1cafa664"
SLOT29_SHA256 = "4dfa65851b94f5b9cbe06a21f716647003f4eb072bbae0a8d0309576e6b94f32"
ORIGINAL_IMAGE_BASE = 0x24000000
ORIGINAL_VTABLE_VA = 0x24296C6C
ORIGINAL_SLOT29_VA = 0x240FDC70
SLOT_COUNT = 48
SLOT_INDEX = 29
METHOD_SIZE = 6
RETURN_VALUE = 48


def digest(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def decode_six_byte_constant_return(body: bytes) -> int:
    """Verify x86 MOV EAX,imm32; RET semantics without executing any code."""
    if len(body) != METHOD_SIZE or body[0] != 0xB8 or body[5] != 0xC3:
        raise ValueError("not a six-byte no-argument MOV EAX,imm32; RET")
    return struct.unpack_from("<I", body, 1)[0]


def verify_metadata(vtable: bytes, body: bytes) -> None:
    if len(vtable) != SLOT_COUNT * 4:
        raise ValueError("original client complete vtable must have 48 slots")
    if digest(vtable) != VTABLE_SHA256:
        raise ValueError("original client vtable SHA-256 mismatch")
    slot = struct.unpack_from("<I", vtable, SLOT_INDEX * 4)[0]
    if slot != ORIGINAL_SLOT29_VA:
        raise ValueError("source slot29 address mismatch")
    if digest(body) != SLOT29_SHA256:
        raise ValueError("original complete six-byte slot29 body SHA mismatch")
    if decode_six_byte_constant_return(body) != RETURN_VALUE:
        raise ValueError("original slot29 does not return 48")


def local_pe_sections(binary: bytes):
    if len(binary) < 0x100 or binary[:2] != b"MZ":
        raise ValueError("not an MZ image")
    peoff = struct.unpack_from("<I", binary, 0x3C)[0]
    if peoff < 0x40 or peoff + 24 > len(binary) or binary[peoff:peoff + 4] != b"PE\0\0":
        raise ValueError("invalid PE header")
    machine, count, _, _, _, optional_size = struct.unpack_from("<HHIIIH", binary, peoff + 4)
    if machine != 0x14C or count < 2:
        raise ValueError("not a 32-bit x86 original")
    optional = peoff + 24
    if optional + optional_size > len(binary) or optional_size < 0x60:
        raise ValueError("invalid optional header length")
    if struct.unpack_from("<H", binary, optional)[0] != 0x10B:
        raise ValueError("not PE32")
    base = struct.unpack_from("<I", binary, optional + 28)[0]
    if base != ORIGINAL_IMAGE_BASE:
        raise ValueError("unexpected original image base")
    start = optional + optional_size
    sections = []
    for i in range(count):
        off = start + i * 40
        if off + 40 > len(binary):
            raise ValueError("truncated section header")
        name = binary[off:off + 8].split(b"\0", 1)[0].decode("ascii")
        vsize, rva, rawsize, rawoff = struct.unpack_from("<IIII", binary, off + 8)
        sections.append((name, rva, vsize, rawsize, rawoff))
    return sections


def original_va_bytes(binary: bytes, sections, va: int, length: int, required_section: str) -> bytes:
    rva = va - ORIGINAL_IMAGE_BASE
    if rva < 0 or length < 1:
        raise ValueError("invalid original VA/length")
    for name, section_rva, virtual_size, raw_size, file_offset in sections:
        if name != required_section:
            continue
        rel = rva - section_rva
        if rel >= 0 and rel + length <= min(virtual_size, raw_size):
            pos = file_offset + rel
            if pos + length <= len(binary):
                return binary[pos:pos + length]
    raise ValueError(f"{required_section} original VA not safely file-backed")


def verify_original(path: pathlib.Path) -> None:
    binary = path.read_bytes()
    if digest(binary) != CLIENT_SHA256:
        raise ValueError("not the exact unmodified owner-original client.dll")
    sections = local_pe_sections(binary)
    table = original_va_bytes(binary, sections, ORIGINAL_VTABLE_VA, SLOT_COUNT * 4, ".rdata")
    body = original_va_bytes(binary, sections, ORIGINAL_SLOT29_VA, METHOD_SIZE, ".text")
    verify_metadata(table, body)


def self_test() -> None:
    # Invented elementary x86 constant-return instruction and made-up
    # pointers, no original file or proprietary function body loaded.
    body = bytes([0xB8]) + struct.pack("<I", RETURN_VALUE) + bytes([0xC3])
    assert digest(body) == SLOT29_SHA256
    assert decode_six_byte_constant_return(body) == RETURN_VALUE
    for i in range(METHOD_SIZE):
        bad = bytearray(body)
        bad[i] ^= 1
        assert digest(bad) != SLOT29_SHA256
    for raw in (b"", b"\xC3", bytes([0xB8, 0, 0, 0, 0, 0x90])):
        try:
            decode_six_byte_constant_return(raw)
        except ValueError:
            pass
        else:
            raise AssertionError("incorrectly accepted invalid constant-return body")
    # Artificial 48-entry table for ordinal and bounds tests. Its SHA
    # deliberately differs from the original authenticated vtable.
    table = b"".join(struct.pack("<I", ORIGINAL_IMAGE_BASE + 0x2000 + i * 0x10)
                     for i in range(SLOT_COUNT))
    fake = bytearray(table)
    struct.pack_into("<I", fake, SLOT_INDEX * 4, ORIGINAL_SLOT29_VA)
    assert struct.unpack_from("<I", fake, SLOT_INDEX * 4)[0] == ORIGINAL_SLOT29_VA
    assert digest(fake) != VTABLE_SHA256
    try:
        verify_metadata(bytes(fake), body)
    except ValueError:
        pass
    else:
        raise AssertionError("synthetic pointer table accepted as original")
    print("PASS Phase1835 original-free 6-byte return and 48-slot boundary regression")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--client", type=pathlib.Path,
                        help="owner-local unmodified original client.dll to audit, never uploaded")
    args = parser.parse_args()
    if not args.self_test and args.client is None:
        parser.error("provide --self-test and/or owner-local --client")
    if args.self_test:
        self_test()
    if args.client is not None:
        verify_original(args.client)
        print("PASS Phase1835 authentic original VClient011 slot29: full client SHA, 48-pointer vtable SHA, exact VA, 6-byte function SHA, return 48")
