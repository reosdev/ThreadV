/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	stdio.h
* @brief  	ThreadV User Console Output API (minimal stdio subset)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  POSIX-standard-facing: check compliance with care. Prototype subset.
*/
#pragma once

#include <stdint.h>
#include "syscall.h"

static inline int putchar(int c)
{
    return syscall1(SYSCALL_PUTCHAR, (uint32_t)(c & 0xff));
}

extern int puts(const char *s);
extern int printf(const char *fmt, ...);
