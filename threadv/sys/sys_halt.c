/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_halt.c
* @brief  	ThreadV Halt / Panic
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#include "sys.h"
#include "kprintf.h"

volatile uint32_t sys_panic_last_reason;
volatile uint32_t sys_panic_last_code;

void __attribute__((weak, noreturn)) sys_halt(uint32_t reason, uint32_t code)
{
    sys_panic_last_reason = reason;
    sys_panic_last_code = code;
    if ((reason != 0u) || (code != 0u))
        kprintf("[SANITY] PANIC reason=%u code=%u\n", reason, code);

    for (;;) {
        __asm__ volatile("wfi");
    }
}
