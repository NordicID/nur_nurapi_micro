# Cross-compile for 64-bit Windows with MinGW-w64 from Linux, e.g.:
#   sudo apt-get install gcc-mingw-w64-x86-64
#   cmake -S . -B build-win64 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
# On Windows itself (e.g. WinLibs or MSYS2 MinGW-w64), no toolchain file is needed.

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# Self-contained executables: no MinGW runtime DLLs needed next to them.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
