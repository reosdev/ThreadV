/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_idle.c
* @brief  	ThreadV Idle Thread
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Fallback when the ready queue is empty.
*/
#include "sys.h"

tcb_t idle_tcb __attribute__((aligned(TCB_ALIGN)));
static uint32_t idle_stack[64];

static void idle_entry(uint32_t arg)
{
    (void)arg;
    for (;;)
        __asm__ volatile("wfi");
}

void sys_idle_init(void)
{
    void *stack_top = (void *)((uint32_t)&idle_stack[64] & ~15u);
    for (uint32_t i = 0; i < CRIT_CONTEXT_SIZE; i++)
        idle_tcb.crit_context[i] = 0;
    idle_tcb.crit_context[0] = 0x00001880u;   /* MPP=M, MPIE=1 */
    idle_tcb.crit_context[1] = (uint32_t)idle_entry;
    idle_tcb.crit_context[3] = (uint32_t)stack_top;
    idle_tcb.crit_context[4] = (uint32_t)idle_entry;
    idle_tcb.prio = 31;
    idle_tcb.rq_class = RUNQ_CLASS_KTHREAD;
    idle_tcb.in_use = 1;
}
