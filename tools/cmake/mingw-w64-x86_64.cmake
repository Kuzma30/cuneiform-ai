# Cross-compiling for 64-bit Windows with a MinGW-w64 toolchain (llvm-mingw or GCC).
#   cmake -DCMAKE_TOOLCHAIN_FILE=tools/cmake/mingw-w64-x86_64.cmake \
#         -DMINGW_ROOT=/path/to/llvm-mingw -DWIN_SYSROOT=/path/to/ucrt64 ...
# MINGW_ROOT: the toolchain (its bin holds x86_64-w64-mingw32-clang++ or -g++);
# WIN_SYSROOT: where the Windows builds of zlib, libpng, libjpeg, libtiff are
# (an MSYS2 ucrt64 tree, for instance).
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(TRIPLE x86_64-w64-mingw32)

if(MINGW_ROOT)
  set(_bin "${MINGW_ROOT}/bin/")
endif()
if(EXISTS "${_bin}${TRIPLE}-clang++" OR NOT EXISTS "${_bin}${TRIPLE}-g++")
  set(CMAKE_C_COMPILER   "${_bin}${TRIPLE}-clang")
  set(CMAKE_CXX_COMPILER "${_bin}${TRIPLE}-clang++")
else()
  set(CMAKE_C_COMPILER   "${_bin}${TRIPLE}-gcc")
  set(CMAKE_CXX_COMPILER "${_bin}${TRIPLE}-g++")
endif()
set(CMAKE_RC_COMPILER "${_bin}${TRIPLE}-windres")

set(CMAKE_FIND_ROOT_PATH "${WIN_SYSROOT}" "${MINGW_ROOT}/${TRIPLE}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
