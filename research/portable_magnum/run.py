#!/usr/bin/env python3
"""Compile actual reconstructed Magnum/ammo functions in a portable fixture.

The full server.dll and campaign/map runtime are not linked. The same test
program is also registered in the Windows independent-slot0 CMake build.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile


def slice_once(source, begin, end):
    if source.count(begin) != 1 or source.count(end) != 1:
        raise ValueError(f"Source anchors changed: {begin}, {end}")
    first, last = source.index(begin), source.index(end)
    if last <= first:
        raise ValueError("Source anchors out of order")
    return source[first:last] + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=("g++", "clang++"), default="g++")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    fixture = Path(__file__).resolve().parent
    native = fixture.parents[1] / "pc" / "independent_slot0"
    source = (native / "server_fixed_difficulty_service.cpp").read_text()
    root = fixture.parents[1]
    flags = ["-std=c++17", "-DNDEBUG", "-Wall", "-Wextra", "-Werror", "-I", str(native), "-I", str(root / "include")]
    flags += ["-g", "-fsanitize=address,undefined"] if args.sanitize else ["-O2"]
    with tempfile.TemporaryDirectory(prefix="sin-portable-magnum-") as temp:
        work = Path(temp)
        (work / "ammo_slice.cpp").write_text(slice_once(source, "AmmoAccess ammo_access{};", "\n\n// Phase167 original secondary-fire ordering"))
        (work / "attack_slice.cpp").write_text(slice_once(source, "int SIN_FIXED_CALL magnum_secondary(", "\n\nint SIN_FIXED_CALL weapon_snapshot_capture"))
        (work / "common_health_slice.cpp").write_text(slice_once(source, "int SIN_FIXED_CALL common_health_stage(", "const abi::CombatDamageApi combat_api").rstrip() + "\n")
        lib, exe = work / "libmagnum_fixture.so", work / "magnum_test"
        subprocess.run([args.compiler, *flags, "-I", str(work), "-fPIC", "-shared",
                        str(fixture / "portable_fixture.cpp"), str(native / "original_ammo_definitions.cpp"),
                        "-o", str(lib)], check=True)
        subprocess.run([args.compiler, *flags, str(native / "test_native_magnum_owned_state.cpp"),
                        str(root / "src" / "original_bullet_target_dispatch.cpp"),
                        str(root / "src" / "original_alive_damage.cpp"),
                        "-ldl", "-o", str(exe)], check=True)
        subprocess.run([str(exe), str(lib)], check=True)


if __name__ == "__main__":
    main()
