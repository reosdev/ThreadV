# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	CMakeLists.txt
# @brief  	ThreadV riscv32 port - threadv + platform-specific aggregation
# @authors  Alexey Khomich <reosdev@gmail.com>
#
# @details  Included by cmake/riscv32_gnu.cmake. THREADV_ROOT, THREADV_EXAMPLE,
#           THREADV_TARGET_PLATFORM set.
#
# libsys: threadv portion + platform-specific + shared drivers
include(${THREADV_ROOT}/threadv/sys/CMakeLists.txt)
include(${THREADV_ROOT}/platform/riscv32/${THREADV_TARGET_PLATFORM}/CMakeLists.txt)
list(APPEND THREADV_SYS_SOURCES
  ${THREADV_PLATFORM_SOURCES}
  ${THREADV_ROOT}/platform/riscv32/drivers/semihost.S
  ${THREADV_ROOT}/platform/riscv32/drivers/stimer.c
)
list(APPEND THREADV_SYS_INCLUDES
  ${THREADV_ROOT}/platform/riscv32/example/common
  ${THREADV_ROOT}/platform/riscv32/example/${THREADV_EXAMPLE}
  ${THREADV_PLATFORM_INCLUDES}
  ${THREADV_ROOT}/platform/riscv32/drivers
)

# libusr: platform independent only (threadv/usr)
include(${THREADV_ROOT}/threadv/usr/CMakeLists.txt)

# Includes for threadv.elf (main.c, board config)
# Application sees only: user API (threadv/usr/inc), shared ABI (threadv/sys/inc),
# port syscall wrappers (platform inc), and example config.
set(THREADV_APP_INCLUDES
  ${THREADV_USR_INCLUDES}
  ${THREADV_ROOT}/platform/riscv32/example/common
  ${THREADV_ROOT}/platform/riscv32/example/${THREADV_EXAMPLE}
  ${THREADV_ROOT}/platform/riscv32/drivers
)
