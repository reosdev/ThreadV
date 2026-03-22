/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sched.h
* @brief  	ThreadV User Scheduling API (POSIX-facing subset)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  POSIX-standard-facing: check compliance with care.
*/
#pragma once

#include "syscall_abi.h"

/* SCHED_OTHER, SCHED_FIFO, SCHED_RR are defined in syscall_abi.h */

struct sched_param {
    int sched_priority;
};

int sched_yield(void);
int sched_get_priority_max(int policy);
int sched_get_priority_min(int policy);
