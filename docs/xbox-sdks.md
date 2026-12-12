# Building Perfect Dark X with XODK or nxdk

Both targets build the full game from GTT’s v1.1.3 Xbox port. They share the
patched pbkit renderer, the loose-file asset format, the Xbox title ID and the
optional controller mod. Use a separate build directory for each SDK.

| Target | Verified SDK | Runtime and input | Audio |
| --- | --- | --- | --- |
| nxdk | [XboxDev/nxdk at 848bc0e9](https://github.com/XboxDev/nxdk/commit/848bc0e9b4cfbc07905b95acd63d7a08f82f89dc) | nxdk CRT, SDL2 | GTT’s direct AC97 output |
| XODK | [XODK v0.1.13](https://github.com/kooscode/xodk/releases/tag/v0.1.13) with the same nxdk graphics and HAL libraries | XODK CRT, picolibc, libc++, SDL3 | Stereo PCM at 22,020 Hz through the SDL3 APU driver |

## Prepare nxdk

On a Unix host, install LLVM 21 (including lld and llvm-dlltool), CMake, GNU
Make, Python 3, Git and a native C++ compiler. Put the LLVM tools on PATH.
Use an SDK path without spaces. From the game checkout, set NXDK_DIR to the
desired absolute path and run these commands.

```sh
git clone https://github.com/XboxDev/nxdk.git "$NXDK_DIR"
git -C "$NXDK_DIR" checkout 848bc0e9b4cfbc07905b95acd63d7a08f82f89dc
git -C "$NXDK_DIR" submodule update --init --recursive
export NXDK_DIR
export PATH="$NXDK_DIR/bin:$PATH"
make -C "$NXDK_DIR" -j8 NXDK_ONLY=y main.exe cxbe
cmake -S . -B build-xbox-nxdk -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-nxdk.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-xbox-nxdk -j8
```

## Build the XODK executable

Extract the SDK release linked above. Set XODK_DIR to the absolute path of the
extracted `xodk` folder containing `xodk.mk`. Keep NXDK_DIR set. XODK selects
LLVM 21 automatically on supported hosts. Set XODK_LLVM to the LLVM prefix if
needed. On macOS, put Homebrew’s llvm@21 and lld@21 bin directories on PATH.

The SDK ships a Linux x86-64 cxbe. On Linux x86-64, use the following commands.

```sh
export XODK_DIR
cmake -S . -B build-xbox-xodk -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-xodk.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-xbox-xodk -j8
```

On macOS, build the same converter from the sources in the SDK archive and
pass its path to CMake on the first configure.

```sh
mkdir -p build-xbox-xodk
c++ -O2 "$XODK_DIR"/source/cxbe/*.cpp -o build-xbox-xodk/cxbe
cmake -S . -B build-xbox-xodk -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-xodk.cmake -DCMAKE_BUILD_TYPE=Release \
  -DCXBE_EXECUTABLE="$PWD/build-xbox-xodk/cxbe"
cmake --build build-xbox-xodk -j8
```

Each build directory contains its own `default.xbe`. Use the existing asset
installer for your cartridge and follow the installation layout in the README.
The XODK build checks retail kernel imports and compacts the unwind tables
before converting the executable.

## Validation

The nxdk Release XBE booted on a 64 MiB xemu machine with no mod installed.
The original axial stick self-test passed and the renderer submitted frames.
The XODK Release XBE booted with modern controls and opened its SDL3 APU
stream. A separate XODK qualification build loaded dataDyne Defection (stage
48) with hold-to-sprint enabled and completed at least 14 batches of 30 frames.
The read-only test disc prevented the qualification build from writing its
disc-local QA saves. These runs cover emulator startup and rendering. Audio
capture, persistent saves, split-screen and retail Xbox playtesting remain open
for the new XODK target.

Host-side tests cover radial response, aim rates across frame times, melee ammo
conservation, toggled sprint, release-to-stop and suppression of stick clicks
carried over from a menu.
