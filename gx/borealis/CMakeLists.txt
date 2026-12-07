cmake_minimum_required(VERSION 3.10)

set(BOREALIS_LIBRARY ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/borealis/library)
set(BRLS_RESOURCES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/borealis)

include(${BOREALIS_LIBRARY}/cmake/commonOption.cmake)
include(${BOREALIS_LIBRARY}/cmake/toolchain.cmake)

project(gx_borealis CXX C)

add_subdirectory(${BOREALIS_LIBRARY} ${CMAKE_BINARY_DIR}/borealis EXCLUDE_FROM_ALL)