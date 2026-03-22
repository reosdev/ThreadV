/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	syscall_abi.h
* @brief  	ThreadV syscall ABI constants/types shared by user and kernel
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  a7=syscall#, a0-a6=args, return in a0.
*/
#pragma once

#include <stdint.h>

enum syscall_num {
    SYSCALL_PTHREAD_CREATE = 1,
    SYSCALL_PTHREAD_SELF   = 2,
    SYSCALL_PTHREAD_JOIN   = 3,
    SYSCALL_PTHREAD_EXIT   = 4,
    SYSCALL_PTHREAD_DETACH = 5,
    SYSCALL_YIELD          = 6,
    SYSCALL_PUTCHAR        = 7,
    SYSCALL_MUTEX_INIT     = 8,
    SYSCALL_MUTEX_DESTROY  = 9,
    SYSCALL_MUTEX_LOCK     = 10,
    SYSCALL_MUTEX_TRYLOCK  = 11,
    SYSCALL_MUTEX_UNLOCK   = 12,
    SYSCALL_EXIT           = 13,
    SYSCALL_SCHED_SETPARAM = 14,
    SYSCALL_SCHED_GETPARAM = 15,
};

/* POSIX scheduling policies (shared by kernel and user). */
#define SCHED_OTHER  0
#define SCHED_FIFO   1
#define SCHED_RR     2

/* Thread-create option bits shared by kernel and user stubs. */
#define THREAD_CREATE_OPT_USER          (1u << 0)
#define THREAD_CREATE_OPT_DETACHED      (1u << 1)
#define THREAD_CREATE_OPT_PACKED_START  (1u << 2)

/* Bits [5:4] encode scheduling policy in the create options word. */
#define THREAD_CREATE_OPT_SCHED_SHIFT  4
#define THREAD_CREATE_OPT_SCHED_MASK   (0x3u << THREAD_CREATE_OPT_SCHED_SHIFT)

/* Packed bootstrap payload for user trampoline startup. */
typedef struct {
    uint32_t start_routine;
    uint32_t arg;
} thread_start_pack_t;
