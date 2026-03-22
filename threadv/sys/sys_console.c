/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_console.c
* @brief  	ThreadV console backend (weak default)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Weak default backend: allows unit build/link without a platform
*           console. Real ports should provide a strong sys_console_putc().
*/
#include "sys_console.h"
int __attribute__((weak)) sys_console_putc(int ch)
{
    (void)ch;
    return 0;
}
