#!/bin/sh
# Builds Cuneiform with the Android NDK for the app: for each ABI, the
# libraries and the command line program (named libcuneiform_exe.so, as
# Android installs only lib*.so files from an APK, and runs programs only
# from the app's library folder) go to <out>/jniLibs/<abi>, stripped, with
# the NDK's libc++_shared.so.
#   android/build-native.sh <ndk-dir> <out-dir> <abi>...
# CMake is cmake from PATH, or $CMAKE.
set -eu
ndk=$1; out=$2; shift 2
src=$(cd "$(dirname "$0")/.." && pwd)
cmake=${CMAKE:-cmake}
host=$(ls "$ndk/toolchains/llvm/prebuilt" | head -n 1)
strip="$ndk/toolchains/llvm/prebuilt/$host/bin/llvm-strip"
mkdir -p "$out"
out=$(cd "$out" && pwd)
for abi in "$@"; do
  case $abi in
    arm64-v8a) triple=aarch64-linux-android ;;
    armeabi-v7a) triple=arm-linux-androideabi ;;
    x86_64) triple=x86_64-linux-android ;;
    x86) triple=i686-linux-android ;;
    *) echo "unknown ABI $abi" >&2; exit 1 ;;
  esac
  build="$out/build-$abi"
  mkdir -p "$build"
  if [ ! -f "$build/CMakeCache.txt" ]; then
    "$cmake" -S "$src" -B "$build" \
      -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
      -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_shared \
      -DCMAKE_BUILD_TYPE=Release >"$build/configure.log" || { cat "$build/configure.log"; exit 1; }
  fi
  "$cmake" --build "$build" --target cuneiform-cli -j "$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
  libs="$out/jniLibs/$abi"
  rm -rf "$libs"
  mkdir -p "$libs"
  find "$build/cuneiform_src" -name 'lib*.so' -exec cp {} "$libs/" \;
  cp "$build/cuneiform" "$libs/libcuneiform_exe.so"
  cp "$ndk/toolchains/llvm/prebuilt/$host/sysroot/usr/lib/$triple/libc++_shared.so" "$libs/"
  for f in "$libs"/*.so; do "$strip" --strip-unneeded "$f"; done
done
