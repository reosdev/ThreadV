/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	unistd.h
* @brief  	ThreadV User Process Control API (minimal unistd subset)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  POSIX-standard-facing: check compliance with care. Prototype subset.
*/
#pragma once

#include <stdint.h>
#include "syscall.h"

static inline void _exit(int status) __attribute__((noreturn));
static inline void _exit(int status)
{
    (void)syscall1(SYSCALL_EXIT, (uint32_t)status);
    for (;;) {
    }
}
