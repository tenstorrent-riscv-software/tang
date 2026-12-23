# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(tang)

target_include_directories(app PRIVATE include)
target_sources(app PRIVATE src/main.c src/cpl.c src/asc_interrupts.c)

# Build banner: regenerate build_info.c on every build so the commit id, dirty
# state and build time are current (see cmake/build_info.cmake).
set(build_info_c ${CMAKE_CURRENT_BINARY_DIR}/build_info.c)
add_custom_target(tang_build_info
  COMMAND ${CMAKE_COMMAND}
    -DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}
    -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/build_info.c.in
    -DOUTPUT=${build_info_c}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/build_info.cmake
  BYPRODUCTS ${build_info_c}
  VERBATIM
)
target_sources(app PRIVATE ${build_info_c})
add_dependencies(app tang_build_info)
