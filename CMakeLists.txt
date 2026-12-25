cmake_minimum_required(VERSION 3.16)
project(orbbec_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)

set(ORBBEC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

# Pick the prebuilt OpenNI2 + driver directory that matches the TARGET architecture.
# For cross builds, pass -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-linux-gnu.cmake (or arm-linux-gnueabihf.cmake).
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
  set(ORBBEC_LIB_DIR ${ORBBEC_ROOT}/libs/linux-arm64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^arm")
  set(ORBBEC_LIB_DIR ${ORBBEC_ROOT}/libs/linux-arm)
else()
  set(ORBBEC_LIB_DIR ${ORBBEC_ROOT}/libs)
endif()
message(STATUS "Target arch: ${CMAKE_SYSTEM_PROCESSOR}, OpenNI2 libs: ${ORBBEC_LIB_DIR}")

# Builds one demo executable. Extra compile definitions can follow the sources.
function(add_orbbec_demo name)
  add_executable(${name} src/OrbbecCamera.cpp ${ARGN})
  target_include_directories(${name} PRIVATE
    ${ORBBEC_ROOT}/Include
    ${ORBBEC_ROOT}/src
    ${OpenCV_INCLUDE_DIRS})
  target_link_directories(${name} PRIVATE ${ORBBEC_LIB_DIR})
  target_link_libraries(${name} PRIVATE OpenNI2 ${OpenCV_LIBS} pthread)
  set_target_properties(${name} PROPERTIES
    BUILD_RPATH ${ORBBEC_LIB_DIR}
    INSTALL_RPATH "\$ORIGIN")
  # Copy driver directory (Drivers + orbbec.ini) next to the executable
  add_custom_command(TARGET ${name} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${ORBBEC_LIB_DIR}/OpenNI2 $<TARGET_FILE_DIR:${name}>/OpenNI2)
endfunction()

add_orbbec_demo(orbbec_demo src/main.cpp)

# Point cloud demo: depth -> XYZ, saved as PLY + PCD
add_orbbec_demo(pointcloud_demo src/pointcloud_demo.cpp)

# Saved clouds go to <project root>/CloudPoint regardless of the working directory
target_compile_definitions(pointcloud_demo PRIVATE
  CLOUD_DIR="${ORBBEC_ROOT}/CloudPoint")
