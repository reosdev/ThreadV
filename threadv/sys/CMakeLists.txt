# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	CMakeLists.txt
# @brief  	ThreadV system/kernel - common portion of libsys
# @authors  Alexey Khomich <reosdev@gmail.com>
#
# @details  Included by port cmake (e.g. platform/riscv32/CMakeLists.txt).
#           THREADV_ROOT must be set. Port adds startup.S, trap.S, etc.
#
set(THREADV_SYS_SOURCES
  ${THREADV_ROOT}/threadv/sys/kalloc.c
  ${THREADV_ROOT}/threadv/sys/ktcb.c
  ${THREADV_ROOT}/threadv/sys/kqueue.c
  ${THREADV_ROOT}/threadv/sys/sys.c
  ${THREADV_ROOT}/threadv/sys/sys_halt.c
  ${THREADV_ROOT}/threadv/sys/sys_console.c
  ${THREADV_ROOT}/threadv/sys/kprintf.c
  ${THREADV_ROOT}/threadv/sys/kthread.c
  ${THREADV_ROOT}/threadv/sys/kmutex.c
  ${THREADV_ROOT}/threadv/sys/sys_init.c
  ${THREADV_ROOT}/threadv/sys/sys_vector.c
  ${THREADV_ROOT}/threadv/sys/sys_timer.c
  ${THREADV_ROOT}/threadv/sys/sys_idle.c
  ${THREADV_ROOT}/threadv/sys/sys_call.c
)
set(THREADV_SYS_INCLUDES ${THREADV_ROOT}/threadv/sys/inc)
