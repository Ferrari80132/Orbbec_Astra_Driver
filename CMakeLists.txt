cmake_minimum_required(VERSION 3.16)
project(orbbec_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)

set(ORBBEC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(orbbec_demo
  src/OrbbecCamera.cpp
  src/main.cpp)

target_include_directories(orbbec_demo PRIVATE
  ${ORBBEC_ROOT}/Include
  ${ORBBEC_ROOT}/src
  ${OpenCV_INCLUDE_DIRS})

target_link_directories(orbbec_demo PRIVATE ${ORBBEC_ROOT}/libs)
target_link_libraries(orbbec_demo PRIVATE OpenNI2 ${OpenCV_LIBS} pthread)

set_target_properties(orbbec_demo PROPERTIES
  BUILD_RPATH ${ORBBEC_ROOT}/libs)

# Copy driver directory (Drivers + orbbec.ini) next to the executable
add_custom_command(TARGET orbbec_demo POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${ORBBEC_ROOT}/libs/OpenNI2 $<TARGET_FILE_DIR:orbbec_demo>/OpenNI2)
