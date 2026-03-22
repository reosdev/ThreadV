/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	semihost.h
* @brief  	RISC-V Virtual Platform - host link interface driver for ThreadV
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/


#pragma once

// first arg is the test number, fix it to zero for compatibility with exit()
extern int __attribute__((noreturn)) sys_halt(int arg1, int arg2);
#define exit(__status__)    sys_halt(0, __status__)

extern int _semihost_writec(int arg);
#define putchar(__ch__)     sys_console_putc((int)(__ch__))
