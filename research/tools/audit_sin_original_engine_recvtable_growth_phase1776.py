#!/usr/bin/env python3
"""Phase1776: read-only original SiN 2006 PE32 engine indexed allocator audit.

Authenticates complete original growth and reset/free-list routines, their
relative CALL targets and exact x86 data-layout witnesses. Never writes
commercial code or requires the owner's DLL for synthetic --self-test.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys

ENGINE_SHA = "f3add5b41300e6d709fd0b492bfcdd37b9b3d20d9744f874c0b860bf021cec81"
GROW_VA = 0x20087560
GROW_BYTES = 105
GROW_SHA = "12019667eec6c6460adea3bd6ee060be203ec4a8cd428202290f724297daa926"
RESET_VA = 0x20086E40
RESET_TWIN_VA = 0x20086FC0
RESET_BYTES = 81
RESET_SHA = "42394cd3eeeabfbd68bde01ab740e2639d350bd45452f94c224ffe844009fe99"
ALLOC_VA = 0x20087290
ALLOC_BYTES = 157
ALLOC_SHA = "b64128c363fc001d8a747e26301009f6a0987fc27db1a2ebf7f25fea849b5bc8"
APPEND_VA = 0x20086930
RESET_CALLER_VA = 0x200868F2
RESET_TWIN_CALLER_VA = 0x20086F82
SENTINEL = 0xFFFF


def need(ok: bool, why: str) -> None:
    if not ok:
        raise ValueError("Phase1776 original engine: " + why)


class PE32:
    def __init__(self, data: bytes) -> None:
        need(len(data) > 1024 and data[:2] == b"MZ", "not an original PE image")
        pe_offset, = struct.unpack_from("<I", data, 0x3C)
        need(pe_offset + 24 <= len(data) and
             data[pe_offset:pe_offset + 4] == b"PE\x00\x00",
             "not a PE file")
        machine, count = struct.unpack_from("<HH", data, pe_offset + 4)
        optional_size, = struct.unpack_from("<H", data, pe_offset + 20)
        option = pe_offset + 24
        need(machine == 0x14C and option + optional_size <= len(data) and
             struct.unpack_from("<H", data, option)[0] == 0x10B,
             "not original PE32 x86")
        self.base, = struct.unpack_from("<I", data, option + 28)
        self.data = data
        self.sections: list[tuple[str, int, int, int]] = []
        table = option + optional_size
        need(count > 0 and table + count * 40 <= len(data), "invalid section table")
        for i in range(count):
            at = table + 40 * i
            label = data[at:at + 8].split(b"\x00", 1)[0].decode("ascii")
            virtual_size, rva, raw_size, file_offset = struct.unpack_from(
                "<IIII", data, at + 8)
            if file_offset + raw_size <= len(data):
                self.sections.append((label, rva, raw_size, file_offset))
        need(any(s[0] == ".text" for s in self.sections), "no PE .text")

    def at(self, va: int, n: int) -> bytes:
        rva = va - self.base
        for label, start, raw_size, file_offset in self.sections:
            if start <= rva and rva + n <= start + raw_size:
                offset = file_offset + rva - start
                return self.data[offset:offset + n]
        raise ValueError("source VA outside file-backed section " + hex(va))


def exact(pe: PE32, va: int, want: bytes) -> None:
    need(pe.at(va, len(want)) == want, "original x86 witness mismatch " + hex(va))


def exact_call(pe: PE32, at: int, target: int) -> None:
    raw = pe.at(at, 5)
    need(raw[0] == 0xE8 and
         at + 5 + struct.unpack("<i", raw[1:])[0] == target,
         "original CALL does not target " + hex(target) + " from " + hex(at))


def exact_function(pe: PE32, va: int, n: int, sha: str) -> None:
    need(hashlib.sha256(pe.at(va, n)).hexdigest() == sha,
         "whole original method changed " + hex(va))
    exact(pe, va + n, b"\xCC" * 3)


def verify(engine: bytes) -> dict:
    need(hashlib.sha256(engine).hexdigest() == ENGINE_SHA,
         "wrong complete owner-original 2006 engine.dll SHA256")
    pe = PE32(engine)
    need(pe.base == 0x20000000, "wrong original 2006 engine image base")
    for va, size, digest in (
        (GROW_VA, GROW_BYTES, GROW_SHA),
        (RESET_VA, RESET_BYTES, RESET_SHA),
        (RESET_TWIN_VA, RESET_BYTES, RESET_SHA),
        (ALLOC_VA, ALLOC_BYTES, ALLOC_SHA),
    ):
        exact_function(pe, va, size, digest)
    need(pe.at(RESET_VA, RESET_BYTES) ==
         pe.at(RESET_TWIN_VA, RESET_BYTES),
         "original reset/free-list bodies differ")
    exact_call(pe, 0x200872AD, GROW_VA)
    exact_call(pe, RESET_CALLER_VA, RESET_VA)
    exact_call(pe, RESET_TWIN_CALLER_VA, RESET_TWIN_VA)
    exact_call(pe, 0x20086936, ALLOC_VA)
    exact_call(pe, 0x200875A8, 0x200E7D20)  # real realloc backend
    exact_call(pe, 0x200875BC, 0x200E7D70)  # real malloc backend
    # 105-byte grow: +8 growth policy: 0xffffffff disabled; zero doubles;
    # nonzero adds that configured amount; zero-capacity initially becomes 4.
    for va, raw in (
        (0x20087560, bytes.fromhex("8b4b0883f9ff")),
        (0x20087568, bytes.fromhex("8b430403d03bc2")),
        (0x20087572, bytes.fromhex("be04000000")),
        (0x2008757A, bytes.fromhex("85c0")),
        (0x2008757E, bytes.fromhex("85c9")),
        (0x20087582, bytes.fromhex("03c1894304")),
        (0x20087589, bytes.fromhex("03c0894304")),
        (0x20087590, bytes.fromhex("897304")),
        (0x20087593, bytes.fromhex("395304")),
        (0x20087599, bytes.fromhex("8b3b85ff")),
        (0x200875A2, bytes.fromhex("03f603f603f6")),
        (0x200875AE, bytes.fromhex("8903")),
        (0x200875B2, bytes.fromhex("8b4b0403c903c903c951")),
        (0x200875C5, bytes.fromhex("8903")),
        (0x200875C8, bytes.fromhex("c3")),
        # Allocator: free-head -> reuse slot+6; else high-water plus growth.
        (0x20087294, bytes.fromhex("668b7310")),
        (0x20087298, bytes.fromhex("6681feffff")),
        (0x2008729F, bytes.fromhex("0fb74314")),
        (0x200872A3, bytes.fromhex("3b4304")),
        (0x200872B2, bytes.fromhex("668b7314")),
        (0x200872BE, bytes.fromhex("66894b14")),
        (0x200872D9, bytes.fromhex("668b4cd006")),
        (0x200872DE, bytes.fromhex("66894b10")),
        (0x200872F4, bytes.fromhex("6689741004")),
        (0x200872FB, bytes.fromhex("6689740806")),
        (0x20087311, bytes.fromhex("66c701ffff")),
        # Reset: build a 0->1->..->(highWater-1)->0xffff free chain.
        (0x20086E40, bytes.fromhex("668b42146685c0")),
        (0x20086E50, bytes.fromhex("beffff0000")),
        (0x20086E63, bytes.fromhex("6689742906")),
        (0x20086E6A, bytes.fromhex("6689443104")),
        (0x20086E77, bytes.fromhex("66c742100000")),
        (0x20086E7D, bytes.fromhex("66c7420cffff")),
        (0x20086E83, bytes.fromhex("66c7420effff")),
        (0x20086E89, bytes.fromhex("66c742120000")),
    ):
        exact(pe, va, raw)
    return {
        "status": "ORIGINAL_ENGINE_GROWTH_AND_RESET_FREE_CHAIN_AUTHENTICATED",
        "engine_sha256": ENGINE_SHA,
        "growth": {"va": hex(GROW_VA), "bytes": GROW_BYTES, "sha256": GROW_SHA,
                   "disabled_increment": "0xffffffff", "initial_capacity": 4,
                   "zero_increment_policy": "double", "positive_policy": "add_increment",
                   "heap_allocation_helpers": ["0x200e7d20", "0x200e7d70"]},
        "reset": {"twin_addresses": [hex(RESET_VA), hex(RESET_TWIN_VA)],
                  "body_bytes": RESET_BYTES, "sha256": RESET_SHA,
                  "source_free_chain": "0->1->...->highwater-1->0xffff",
                  "preserves_stale_table_payload": True,
                  "zero_highwater_noop": True},
        "allocator": {"va": hex(ALLOC_VA), "body_bytes": ALLOC_BYTES,
                      "source_free_head_field": "+0x10",
                      "source_highwater_field": "+0x14",
                      "source_capacity_field": "+0x04",
                      "source_slot_stride": 8,
                      "original_16bit_invalid_index": "0xffff"},
        "host_only": True, "retail_networking_enabled": False,
    }


def self_test() -> None:
    source, target = 0x10000800, 0x10000900
    b = b"\xE8" + struct.pack("<i", target - source - 5)

    class Mock:
        def __init__(self, data: bytes): self.data = data
        def at(self, va: int, n: int) -> bytes: return self.data[:n]

    exact_call(Mock(b), source, target)
    for index in range(len(b)):
        altered = bytearray(b)
        altered[index] ^= 0x01
        try:
            exact_call(Mock(bytes(altered)), source, target)
        except ValueError:
            pass
        else:
            raise AssertionError("mutated invented CALL accepted")
    try:
        verify(b"fabricated engine.dll")
    except ValueError:
        pass
    else:
        raise AssertionError("untrusted original binary accepted")
    print("PASS Phase1776 invented rel32 CALL mutation and owner original SHA refusal")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    need(args.engine is not None or args.self_test,
         "use --self-test and/or owner-private --engine /private/engine.dll")
    if args.self_test:
        self_test()
    if args.engine is not None:
        print(json.dumps(verify(args.engine.read_bytes()), indent=2, sort_keys=True))

if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, UnicodeError, struct.error) as error:
        print("FAIL Phase1776: " + str(error), file=sys.stderr)
        sys.exit(1)
