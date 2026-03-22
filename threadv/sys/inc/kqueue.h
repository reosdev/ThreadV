/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kqueue.h
* @brief  	ThreadV internal queue API (ready queue, sleep queue)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  sys_queue_* prefix for internal kernel calls.
*/
#pragma once

#include "sys.h"

/* Ready queue: caller holds IRQ disable or is in critical section. */
int sys_queue_ready_push(tcb_t *t);
void sys_queue_ready_remove(tcb_t *t);
void sys_queue_ready_rotate(tcb_t *t);
tcb_t *sys_queue_ready_pick_top(void);
uint32_t sys_queue_ready_count(void);
void sys_queue_sched_update(void);

/* Sleep queue: sorted by wake_tick. */
void sys_queue_sleep_insert(tcb_t *t);
void sys_queue_sleep_remove(tcb_t *t);
void sys_queue_sleep_tick(uint32_t now);
