# Copyright (c) 2022-2026 ThreadV Contributors
# SPDX-License-Identifier: MIT
#
# @file   	CMakeLists.txt
# @brief  	ThreadV user API - libusr (platform independent)
# @authors  Alexey Khomich <reosdev@gmail.com>
#
# @details  Included by port cmake. THREADV_ROOT must be set.
#
set(THREADV_USR_SOURCES
  ${THREADV_ROOT}/threadv/usr/pthread.c
  ${THREADV_ROOT}/threadv/usr/sched.c
  ${THREADV_ROOT}/threadv/usr/stdio.c
)
# Platform independent: user API + wrappers in threadv/usr/inc; platform inc from port
set(THREADV_USR_INCLUDES
  ${THREADV_ROOT}/threadv/usr/inc
  ${THREADV_ROOT}/threadv/sys/inc
  ${THREADV_PLATFORM_INCLUDES}
)
