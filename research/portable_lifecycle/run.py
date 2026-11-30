#!/usr/bin/env python3
"""Run the real independent lifecycle sources on Linux with a narrow level fixture.

This never links the actual native_level implementation or asserts PE32 ABI
compatibility. The fixture header is staged into an isolated temporary directory,
not installed in the native build. No original DLLs or game files are needed.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile


SOURCES = (
    "native_server_client_active.cpp",
    "native_server_client_player_resolve.cpp",
    "native_server_simthink_sort.cpp",
    "native_server_restore_completion.cpp",
)
HEADERS = (
    "native_server_client_active.h",
    "native_server_base_client_active.h",
    "native_server_client_player_resolve.h",
    "native_server_simthink_sort.h",
    "native_server_restore_completion.h",
    "server_entity_handle_core.h",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=("g++", "clang++"), default="g++")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    fixture = Path(__file__).resolve().parent
    native = fixture.parents[1] / "pc" / "independent_slot0"
    with tempfile.TemporaryDirectory(prefix="sin-portable-lifecycle-") as temp:
        work = Path(temp)
        for name in (*SOURCES, *HEADERS):
            shutil.copyfile(native / name, work / name)
        for name in ("native_server_level.h", "portable_restore_test.cpp"):
            shutil.copyfile(fixture / name, work / name)
        flags = ["-std=c++17", "-D__cdecl=", "-D__declspec(x)=", "-Wall", "-Wextra", "-Werror"]
        flags.append("-Wno-ignored-pragmas" if args.compiler == "clang++" else "-Wno-unknown-pragmas")
        flags.extend(["-g", "-fsanitize=address,undefined"] if args.sanitize else ["-O2"])
        exe = work / "portable_lifecycle"
        subprocess.run([args.compiler, *flags, *SOURCES, "portable_restore_test.cpp", "-o", str(exe)], cwd=work, check=True)
        subprocess.run([str(exe)], check=True)
        subprocess.run([str(exe), "unregister"], check=True)


if __name__ == "__main__":
    main()
