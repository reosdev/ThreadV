# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	riscv32_gnu.cmake
# @brief  	ThreadV riscv32 + GNU toolchain and build logic
# @authors  Alexey Khomich <reosdev@gmail.com>
#
# @details  Use: cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/riscv32_gnu.cmake
#
# Toolchain (runs when used as CMAKE_TOOLCHAIN_FILE, before project())
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv32)
if(NOT DEFINED CROSS)
  set(CROSS "/opt/riscv-gnu-toolchain/bin/riscv32-unknown-elf-")
endif()
set(CMAKE_C_COMPILER ${CROSS}gcc CACHE PATH "C compiler")
set(CMAKE_ASM_COMPILER ${CROSS}gcc CACHE PATH "ASM compiler")

# Build logic (runs once when included from main CMakeLists)
if(CMAKE_PROJECT_NAME STREQUAL "threadv" AND NOT DEFINED threadv_build_loaded)
set(threadv_build_loaded ON)
set(THREADV_ROOT ${CMAKE_SOURCE_DIR})

if(NOT DEFINED THREADV_EXAMPLE)
  set(THREADV_EXAMPLE "pthreads")
endif()
if(NOT DEFINED THREADV_TARGET_PLATFORM)
  set(THREADV_TARGET_PLATFORM "rvvp-generic" CACHE STRING "Target platform")
endif()

set(LINKER_SCRIPT ${THREADV_ROOT}/platform/riscv32/example/common/link.ld)

include(${THREADV_ROOT}/platform/riscv32/CMakeLists.txt)

# libsys.a - portable (threadv/sys) + port-specific (platform/riscv32/${THREADV_TARGET_PLATFORM})
add_library(sys STATIC ${THREADV_SYS_SOURCES})
set_target_properties(sys PROPERTIES OUTPUT_NAME sys)
target_include_directories(sys PUBLIC ${THREADV_SYS_INCLUDES})
target_compile_options(sys PRIVATE -march=rv32i -mabi=ilp32 -Wall -Wextra -g -O2 -ffreestanding -fno-builtin)
target_compile_options(sys PRIVATE $<$<COMPILE_LANGUAGE:ASM>:-march=rv32i -mabi=ilp32>)

# libusr.a - platform independent only (threadv/usr)
add_library(usr STATIC ${THREADV_USR_SOURCES})
set_target_properties(usr PROPERTIES OUTPUT_NAME usr)
target_include_directories(usr PUBLIC ${THREADV_USR_INCLUDES})
target_compile_options(usr PRIVATE -march=rv32i -mabi=ilp32 -Wall -Wextra -g -O2 -ffreestanding -fno-builtin)

set(EXAMPLE_DIR ${THREADV_ROOT}/platform/riscv32/example/${THREADV_EXAMPLE})
include(${EXAMPLE_DIR}/CMakeLists.txt)
set(EXAMPLE_FULL_SOURCES "")
foreach(src ${EXAMPLE_SOURCES})
  list(APPEND EXAMPLE_FULL_SOURCES ${EXAMPLE_DIR}/${src})
endforeach()
add_executable(threadv.elf ${EXAMPLE_FULL_SOURCES})
target_link_libraries(threadv.elf PRIVATE sys usr gcc)
target_include_directories(threadv.elf PRIVATE ${THREADV_APP_INCLUDES})
target_compile_options(threadv.elf PRIVATE
  -march=rv32i -mabi=ilp32 -Wall -Wextra -g -O2 -ffreestanding -fno-builtin -ftls-model=local-exec
)
target_compile_options(threadv.elf PRIVATE $<$<COMPILE_LANGUAGE:ASM>:-march=rv32i -mabi=ilp32>)
target_link_options(threadv.elf PRIVATE -T ${LINKER_SCRIPT} -nostdlib)

if(NOT DEFINED SIM)
  set(SIM "${CMAKE_SOURCE_DIR}/../riscv-vp/vp/build/bin/riscv-vp")
endif()
add_custom_target(run
  COMMAND ${SIM} --error-on-zero-traphandler=true --input-file ${CMAKE_CURRENT_BINARY_DIR}/threadv.elf
  DEPENDS threadv.elf
  COMMENT "Running threadv.elf (example/${THREADV_EXAMPLE}) on simulator"
)

set(GDB "/opt/riscv-gnu-toolchain/bin/riscv32-unknown-elf-gdb")
add_custom_target(dbg
  COMMAND ${SIM} --error-on-zero-traphandler=true --debug-mode --input-file ${CMAKE_CURRENT_BINARY_DIR}/threadv.elf &
  COMMAND ${GDB} -ex "set arch riscv:rv32" -ex "target remote :1234" -ex "tui enable" ${CMAKE_CURRENT_BINARY_DIR}/threadv.elf
  DEPENDS threadv.elf
  COMMENT "Debug with GDB"
)
endif()
