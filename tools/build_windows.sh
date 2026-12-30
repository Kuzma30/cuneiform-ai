#!/bin/sh
# Cross-builds the console program for 64-bit Windows and packs it into a zip.
#
#   tools/build_windows.sh BUILD_DIR [OUT.zip]
#
# MINGW_ROOT: llvm-mingw, UCRT variant (https://github.com/mstorsjo/llvm-mingw/releases,
#             llvm-mingw-*-ucrt-ubuntu-*-x86_64.tar.xz), unpacked;
# WIN_SYSROOT: the ucrt64 tree of tools/msys2_fetch.py with zlib, libpng,
#             libjpeg-turbo, libtiff and openjpeg2:
#   curl -LO https://repo.msys2.org/mingw/ucrt64/ucrt64.db
#   tools/msys2_fetch.py ucrt64.db SYSROOT mingw-w64-ucrt-x86_64-{zlib,libpng,libjpeg-turbo,libtiff,openjpeg2}
#   WIN_SYSROOT=SYSROOT/ucrt64
set -e
src=$(cd "$(dirname "$0")/.." && pwd)
build=${1:?build directory}
out=${2:-$build/cuneiform-windows-x64.zip}
: "${MINGW_ROOT:?set MINGW_ROOT to llvm-mingw}" "${WIN_SYSROOT:?set WIN_SYSROOT to the ucrt64 tree}"
mkdir -p "$build"
cmake -S "$src" -B "$build" -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE="$src/tools/cmake/mingw-w64-x86_64.cmake" \
      -DMINGW_ROOT="$MINGW_ROOT" -DWIN_SYSROOT="$WIN_SYSROOT"
cmake --build "$build" -j "$(nproc 2>/dev/null || echo 4)" --target cuneiform-cli
python3 "$src/tools/win_package.py" "$build" "$out" \
        --dll-dir "$MINGW_ROOT/x86_64-w64-mingw32/bin" --dll-dir "$WIN_SYSROOT/bin" \
        --objdump "$MINGW_ROOT/bin/llvm-objdump"
