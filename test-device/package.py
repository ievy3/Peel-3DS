#!/usr/bin/env python3
"""Package an ARM64 build using the verified v0.1.0 Store layout and driver."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

BASE = "67aed5d08e4b8726b73de32de7618e2a9dad2c15bf5ceb9636e08f3253967b5e"
APP = "store/apps/peel3ds/"
RUNTIME = APP + "runtime/"
HERE = Path(__file__).resolve().parent


def sha(data):
    return hashlib.sha256(data).hexdigest()


def package(base, src, dest):
    if sha(base.read_bytes()) != BASE:
        raise SystemExit("Expected the original Peel 3DS v0.1.0 BananaOS ZIP")
    with zipfile.ZipFile(base) as z:
        files = {entry.filename: z.read(entry) for entry in z.infolist() if not entry.is_dir()}
    manifest = json.loads((src / "peel-runtime.json").read_text(encoding="utf-8"))
    if manifest["builtin_keyblob"] is not False or manifest["version"] != "r22.1":
        raise SystemExit("Expected the v0.1.1 source bundle")
    if sha(files[RUNTIME + "mesa/libgallium-26.3.1.so"]) != manifest["mesa"]["libgallium_sha256"]:
        raise SystemExit("Mesa mismatch")
    inputs = {
        "library": src / "build/library",
        "run-peel": src / "standalone/run-peel",
        "runtime/core-options.cfg": src / "standalone/runtime/core-options.cfg",
        "runtime/peel": src / "build/peel",
        "runtime/azahar_libretro.so": src / "build/bin/Release/azahar_libretro.so",
        "runtime/licenses/THIRD-PARTY-NOTICES.txt": HERE / "vendor/THIRD-PARTY-NOTICES.txt",
        "runtime/licenses/Dynarmic-LICENSE.txt": src / "licenses/Dynarmic-LICENSE.txt",
        "runtime/licenses/Azahar-GPL-2.0.txt": src / "licenses/Azahar-GPL-2.0.txt",
    }
    for name, path in inputs.items():
        files[APP + name] = path.read_bytes()
    files["store/tiles/Peel 3DS.sh"] = (HERE / "Peel 3DS.sh").read_bytes().replace(b"\r\n", b"\n")
    manifest["core_sha256"] = sha(files[RUNTIME + "azahar_libretro.so"])
    manifest["frontend_sha256"] = {"light": sha(files[RUNTIME + "peel"])}
    manifest["standalone_sha256"] = {
        "../library": sha(files[APP + "library"]),
        "../run-peel": sha(files[APP + "run-peel"]),
        "core-options.cfg": sha(files[RUNTIME + "core-options.cfg"]),
    }
    files[RUNTIME + "peel-runtime.json"] = (json.dumps(manifest, indent=2, ensure_ascii=False) + "\n").encode()
    executable = {APP + "library", APP + "run-peel", APP + "play.sh", RUNTIME + "peel", "store/tiles/Peel 3DS.sh"}
    dest.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(dest, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name, (2026, 12, 12, 0, 0, 0))
            info.create_system = 3
            info.external_attr = (0o100755 if name in executable else 0o100644) << 16
            z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(dest) as z:
        if z.testzip() or set(z.namelist()) != set(files):
            raise SystemExit("ZIP verification failed")
    print(sha(dest.read_bytes()), dest.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base_zip", type=Path)
    parser.add_argument("source_dir", type=Path)
    parser.add_argument("output_zip", type=Path)
    args = parser.parse_args()
    package(args.base_zip, args.source_dir, args.output_zip)
