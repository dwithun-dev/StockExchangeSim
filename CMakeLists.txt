cmake_minimum_required(VERSION 3.20)

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
    CACHE STRING "")
endif()

set(CMAKE_CXX_COMPILER "/usr/bin/clang++")

project(HFTSimulation LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

add_subdirectory(common/ioengine)
add_subdirectory(common/server)
add_subdirectory(common/client)
add_subdirectory(common/config)
add_subdirectory(firmfront)
add_subdirectory(exchangefront)
add_subdirectory(Brokerfront/server)
