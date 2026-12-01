#!/usr/bin/env python3
"""Build/link the shared Magnum core and execute the portable fixture.

Map/campaign and engine callbacks remain explicit test doubles. The
rules are compiled from the same translation unit as the Windows DLL;
no source slicing, generated gameplay code or alternate implementation.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", choices=("g++", "clang++"), default="g++")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    flags = "-g -DNDEBUG -fsanitize=address,undefined" if args.sanitize else "-O2 -DNDEBUG"
    with tempfile.TemporaryDirectory(prefix="sin-portable-magnum-") as work:
        subprocess.run(["cmake", "-S", str(root / "pc" / "magnum_core"), "-B", work,
                        "-DCMAKE_BUILD_TYPE=Release", "-DSIN_MAGNUM_CORE_TESTS=ON",
                        "-DCMAKE_CXX_COMPILER=" + args.compiler,
                        "-DCMAKE_CXX_FLAGS_RELEASE=" + flags], check=True)
        subprocess.run(["cmake", "--build", work, "--parallel", "2"], check=True)
        subprocess.run(["ctest", "--test-dir", work, "--verbose", "--output-on-failure",
                        "--no-tests=error"], check=True)


if __name__ == "__main__":
    main()
