# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	CMakeLists.txt
# @brief  	ThreadV top-level CMake configuration
# @authors  Alexey Khomich <reosdev@gmail.com>
#
cmake_minimum_required(VERSION 3.16)
project(threadv LANGUAGES C ASM)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/riscv32_gnu.cmake)
