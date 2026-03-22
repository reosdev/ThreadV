/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_init.c
* @brief  	ThreadV Initialization
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Per docs/threadv-config-init.md. Creates the first U-mode thread,
*           calls the application bootstrap hook, sets up the timer, enters
*           the scheduler via sys_trap_leave().
*/
#include "sys.h"
#include "kthread.h"
#include "ktcb.h"
#include "kmutex.h"
#include "kalloc.h"
#include "kprintf.h"

extern void sys_trap_leave(void);

extern void pthread_main(uint32_t arg);

static _Alignas(KALLOC_MAX_BLOCK) uint8_t kalloc_region[KTHREAD_STACK_POOL_SIZE];

void __attribute__((weak)) threadv_app_bootstrap(void) {}

void sys_init(void)
{
    kprintf("[SANITY] BOOT_OK\n");
    kalloc_init(kalloc_region, KTHREAD_STACK_POOL_SIZE);
    ktcb_init();
    sys_mutex_pool_init();
    sys_exception_init();
    sys_idle_init();

    kthread_t main_thread;

    if (kthread_create(&main_thread, 0, 0, pthread_main, 0, 16,
                      KTHREAD_OPT_USER) != 0)
        for (;;) {}

    threadv_app_bootstrap();

    sys_state.cur = ktcb_handle_to_ptr(main_thread._opaque);
    /* sys_state.top is set by the scheduler (ready_enqueue → sched_update_locked) */
    sys_state.active_frame = &sys_state.cur->crit_context[0];
    __asm__ volatile("csrw mscratch, %0" : : "r"((uint32_t)&sys_state.cur->crit_context[0]) : "memory");

    sys_timer_setup();

    sys_trap_leave();
}
