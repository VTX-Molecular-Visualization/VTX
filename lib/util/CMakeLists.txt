message(STATUS "VTX - vtx_util")
cmake_minimum_required(VERSION 3.28)
project(vtx_util)

find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(magic_enum CONFIG REQUIRED)
find_package(EnTT CONFIG REQUIRED)
find_package(cpr CONFIG REQUIRED)
find_package(stb CONFIG REQUIRED)
find_package(tinyexr CONFIG REQUIRED)
find_package(exiv2 CONFIG REQUIRED)
find_package(Catch2 CONFIG REQUIRED)
find_package(platform_folders REQUIRED)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/library.cmake")

install(TARGETS vtx_util FILE_SET public_headers)
vtx_install_build_modules()
