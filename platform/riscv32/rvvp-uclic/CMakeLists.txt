# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	CMakeLists.txt
# @brief  	rvvp-uclic platform: startup, trap, port headers (stub)
# @authors  Alexey Khomich <reosdev@gmail.com>
#
# @details  Included by platform/riscv32/CMakeLists.txt. THREADV_ROOT, THREADV_TARGET_PLATFORM set.
#           Sets THREADV_PLATFORM_SOURCES, THREADV_PLATFORM_INCLUDES.
#
set(THREADV_PLATFORM_SOURCES
  ${THREADV_ROOT}/platform/riscv32/${THREADV_TARGET_PLATFORM}/startup.S
  ${THREADV_ROOT}/platform/riscv32/${THREADV_TARGET_PLATFORM}/trap.S
)
set(THREADV_PLATFORM_INCLUDES
  ${THREADV_ROOT}/platform/riscv32/${THREADV_TARGET_PLATFORM}/inc
)
