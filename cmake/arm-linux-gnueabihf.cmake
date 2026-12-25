# Cross-compile toolchain: 32-bit ARM Linux (armhf)
# Needs: sudo apt install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf
# Optional: export ARM_SYSROOT=/path/to/target/sysroot (holds OpenCV, glibc ...)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER   arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)

if(DEFINED ENV{ARM_SYSROOT})
  set(CMAKE_SYSROOT $ENV{ARM_SYSROOT})
  list(APPEND CMAKE_FIND_ROOT_PATH $ENV{ARM_SYSROOT})
endif()

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
