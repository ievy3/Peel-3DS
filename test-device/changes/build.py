#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a Peel r21 candidate from an r20 tree or the already patched source archive."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
PATCHES = ("01-pica-stack.patch", "02-dynarmic.patch", "03-reschedule.patch", "04-save-io.patch")


def verify(root, manifest):
    for line in manifest.read_text().splitlines():
        expected, name = line.split("  ", 1)
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != expected:
            raise SystemExit(f"Unexpected source file {name} for {manifest.name}")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path, help="Azahar core directory with vendored externals")
    p.add_argument("out", type=Path, help="new build directory outside the source tree")
    p.add_argument("--patched", action="store_true", help="use the r21 archive's patched core")
    p.add_argument("--check-only", action="store_true")
    p.add_argument("-j", "--jobs", type=int, default=6)
    args = p.parse_args()
    root, out = args.source.resolve(strict=True), args.out.resolve()
    if out == root or root in out.parents or args.jobs < 1:
        p.error("Use a separate output path and a positive job count")
    if args.patched:
        verify(root, HERE / "after.sha256")
    else:
        verify(root, HERE / "before.sha256")
    out.mkdir(parents=True, exist_ok=False)
    root = shutil.copytree(root, out / "core", symlinks=True, ignore=shutil.ignore_patterns(".git"))
    if not args.patched:
        for patch in PATCHES:
            subprocess.run(["patch", "-p1", "--batch", "--forward", "--fuzz=0", "-i",
                            str(HERE / patch)], cwd=root, check=True)
    verify(root, HERE / "after.sha256")
    if (HERE / "r21-src.sha256").is_file():
        verify(root, HERE / "r21-src.sha256")
    if args.check_only:
        print("Verified r21 source")
        return
    shutil.copytree(HERE, out / "changes", ignore=shutil.ignore_patterns("__pycache__"))
    settings = json.loads((HERE / "rt11-build-command.json").read_text())
    opts = dict(settings["cache"], CMAKE_TOOLCHAIN_FILE=str(HERE / "aarch64.cmake"))
    if opts["ENABLE_BUILTIN_KEYBLOB"] != "OFF" or opts["ENABLE_VULKAN"] != "OFF" or \
            opts["LIBRETRO_GLES"] != "ON" or opts["SHADER_CACHE_VERSION_PIN"] != "b82e1fb660199119d9179f90487cd2f9":
        p.error("Expected r20 build settings")
    build = out / "build"
    subprocess.run(["cmake", "-S", root, "-B", build, "-G", settings["generator"],
                    *[f"-D{k}={v}" for k, v in opts.items()]], check=True)
    subprocess.run(["cmake", "--build", build, "--target", settings["target"],
                    "--parallel", str(args.jobs)], check=True)
    so = build / "bin/Release/azahar_libretro.so"
    print(hashlib.sha256(so.read_bytes()).hexdigest(), so)


if __name__ == "__main__":
    main()
