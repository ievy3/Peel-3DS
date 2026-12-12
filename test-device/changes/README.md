# Peel r21 candidate for RG DS Plus

Modified 2026-12-12 for PeeledOS v8.6. This local candidate updates the AArch64 libretro core. The r20 frontend, Mesa, kernel, screen layout and GLES renderer stay in place. The source archive contains a patched core and its vendored libraries. The patches also support a separate r20 source tree.

## Sources and licensing

The combined Azahar-derived core is distributed under GNU GPL version 3. Preserve the original notices and file licenses, including GPL-2.0-or-later, GPL-3.0-or-later and the 0BSD terms for Dynarmic. See `core/LICENSE.txt`, `core/misc/licenses/gplv2.txt`, `core/externals/dynarmic/LICENSE.txt` and the dependency notices under `core/externals`. All four patches below adapt existing code. They retain Peel-specific source changes.

- [Azahar RF base](https://github.com/rfandango/azahar-rf/tree/249b6c58e719dddc5a4aad1b5d2d432047e42320) and [Peel r20](https://github.com/ievy3/PeeledOS/tree/883cfc881a9036fbf9e143f4c4de8a39cd8508c1/tools/peeledos/v8.6). The original upstream revision and embedded build name are unchanged. Identify this candidate by its SHA-256.
- [01 · ARM64 PICA JIT](https://github.com/rfandango/azahar-rf/commit/b6b716b9e472145f2107773e83e562b73bd71870) fixes stack handling for nested shader calls, END, EX2 and LG2.
- [02 · Dynarmic](https://github.com/rfandango/dynarmic/compare/0b57316755ef4b76e80a6232e6570145ec8332c5...2522a8b0b4eeede5c1afd65c8caf5d670c692df7) updates the five vendored files changed by 4eddc54c and 2522a8b0. Loop branches make progress with short time slices. The recompiler cache key is derived from the new sources. Keep the r20 shader cache pin.
- [03 · Thread scheduling](https://github.com/rfandango/azahar-rf/commit/414db5921f105e86b3ad21b09ddc81eab4cc6a4f) takes only the same-thread path in ThreadManager. It retains exclusive state clearing and wakeup cancellation. Clock conversion and memory tracking changes are excluded.
- [04 · Save I/O](https://github.com/rfandango/azahar-rf/commit/2e065be850459a13a652da8b37b22c8c7fb62f47) selects six files. Preserve Peel frame tracing. Report failed writes and resizes, avoid a second flush request, and commit format metadata by temporary file and rename. Ordinary game writes stay in place. This does not add save-state slots or change the state format.

## Build on Ubuntu 24.04

Use Python 3, CMake, Ninja, GNU patch and the GCC 13 AArch64 Linux cross-toolchain. From the extracted archive with `core/` and `changes/`, run the following command with a new output path.

```sh
python3 changes/build.py --patched core ../r21-build -j 9
```

From a checkout, use `python3 test-device/changes/build.py /path/to/r20/core /path/to/new-build`. Both forms copy the input and validate the 13 affected files. The original r21 archive includes a hash list for all 1,879 core src files. Add `--check-only` to verify the tree without compiling. The result is `build/bin/Release/azahar_libretro.so` under the output path.

## Checks

Run from the new build directory. Set QEMU to the path of qemu-aarch64-static when it is outside PATH. The default AArch64 sysroot is /usr/aarch64-linux-gnu.

```sh
bash changes/test-dynarmic.sh
bash changes/test.sh
# Optional comparison using a local, non-interactive homebrew probe
bash changes/test.sh /path/to/r20/azahar_libretro.so /path/to/probe.3dsx
```

The probe runs the software renderer with CPU and shader JIT enabled, presses A, and compares output hashes at three frames. It needs a deterministic homebrew program. QEMU tests do not establish device performance. On RG DS Plus, compare the same save point with Zest and automatic frame skipping disabled. Use a copy of the game saves. Check audio, frame times and the ability to reload a normal save before promoting this candidate.
