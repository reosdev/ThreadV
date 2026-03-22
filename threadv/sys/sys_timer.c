/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_timer.c
* @brief  	ThreadV M-mode Timer (CLINT mtimecmp)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  OS tick handler: sleep wakeups, RR quantum, next compare.
*/
#include "sys.h"
#include "board.h"

volatile uint32_t irq_ticks;

void sys_timer_setup(void)
{
    volatile uint32_t *mtime_lo = (volatile uint32_t *)CLINT_MTIME;
    volatile uint32_t *mtimecmp_lo = (volatile uint32_t *)CLINT_MTIMECMP(0);
    *mtimecmp_lo = *mtime_lo + TIMER_TICK_DELTA;

    __asm__ volatile("csrrs zero, mie, %0" : : "r"(1u << 7) : "memory");
    __asm__ volatile("csrrs zero, mstatus, %0" : : "r"(1u << 3) : "memory");
}

void sys_timer_handler(void)
{
    irq_ticks++;
    sys_sleep_tick();
    sys_sched_tick();

    volatile uint32_t *mtime_lo = (volatile uint32_t *)CLINT_MTIME;
    volatile uint32_t *mtimecmp_lo = (volatile uint32_t *)CLINT_MTIMECMP(0);
    uint32_t lo = *mtime_lo;
    *mtimecmp_lo = lo + TIMER_TICK_DELTA;
}
