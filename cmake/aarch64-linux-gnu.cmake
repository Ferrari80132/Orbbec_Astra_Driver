# Cross-compile toolchain: 64-bit ARM Linux (aarch64)
# Needs: sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu
# Optional: export ARM_SYSROOT=/path/to/target/sysroot (holds OpenCV, glibc ...)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER   aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)

if(DEFINED ENV{ARM_SYSROOT})
  set(CMAKE_SYSROOT $ENV{ARM_SYSROOT})
  list(APPEND CMAKE_FIND_ROOT_PATH $ENV{ARM_SYSROOT})
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
