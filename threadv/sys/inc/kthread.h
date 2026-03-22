/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kthread.h
* @brief  	ThreadV K-mode public API (non-POSIX)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Exposed to kernel code only; not callable directly from U-mode.
*/
#pragma once

#include "sys.h"
#include "syscall_abi.h"

typedef struct kthread {
    uint32_t _opaque;
} kthread_t;

typedef struct kmutex {
    uint32_t _opaque;
} kmutex_t;

/* Thread options */
#define KTHREAD_OPT_KERNEL        0
#define KTHREAD_OPT_USER          THREAD_CREATE_OPT_USER
#define KTHREAD_OPT_DETACHED      THREAD_CREATE_OPT_DETACHED
#define KTHREAD_OPT_PACKED_START  THREAD_CREATE_OPT_PACKED_START
#define KTHREAD_OPT_SUSPENDED     (1u << 3)

/* Thread Management */
int kthread_create(kthread_t *thread, void *stack, uint32_t stack_size,
                   kthread_entry_t entry, uint32_t arg, uint32_t priority,
                   uint32_t options);
int kthread_terminate(kthread_t thread);
int kthread_suspend(kthread_t thread);
int kthread_resume(kthread_t thread);
kthread_t kthread_current(void);
int kthread_exists(kthread_t thread);
void kthread_yield(void);
int  kthread_sleep(uint32_t ticks);

/* K-mode mutex API (non-POSIX, never blocks in kernel). */
int kmutex_init(kmutex_t *m);
int kmutex_destroy(kmutex_t *m);
int kmutex_trylock(kmutex_t *m);
int kmutex_unlock(kmutex_t *m);
