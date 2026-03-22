/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sched.c
* @brief  	ThreadV sched API - user-space syscall stubs
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  POSIX-aligned. See docs/api/sched.md.
*/
#include "sched.h"
#include "syscall.h"

static int posix_ret(int rc)
{
    return (rc < 0) ? -rc : rc;
}

int sched_yield(void)
{
    return posix_ret(syscall1(SYSCALL_YIELD, 0));
}

int sched_get_priority_max(int policy)
{
    if (policy != SCHED_OTHER && policy != SCHED_FIFO && policy != SCHED_RR)
        return -1;
    return 31;
}

int sched_get_priority_min(int policy)
{
    if (policy != SCHED_OTHER && policy != SCHED_FIFO && policy != SCHED_RR)
        return -1;
    return 0;
}
