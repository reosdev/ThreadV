/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kqueue.c
* @brief  	ThreadV internal ready and sleep queue implementation
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#include "kqueue.h"
#include "syscall_abi.h"
#include "errno.h"

#define READY_MAX  KTHREAD_TCB_POOL_SIZE
#define MAX_PRIO 32u

static tcb_t *runq_head[RUNQ_CLASS_COUNT][MAX_PRIO];
static tcb_t *runq_tail[RUNQ_CLASS_COUNT][MAX_PRIO];
static uint32_t runq_nonempty_bits[RUNQ_CLASS_COUNT];
static uint32_t runnable_count[RUNQ_CLASS_COUNT];

static tcb_t *sleep_head;
extern tcb_t idle_tcb;

static uint32_t rq_total_count(void)
{
    return runnable_count[RUNQ_CLASS_KTHREAD] + runnable_count[RUNQ_CLASS_PTHREAD];
}

tcb_t *sys_queue_ready_pick_top(void)
{
    if (runq_nonempty_bits[RUNQ_CLASS_KTHREAD] != 0u)
        return runq_head[RUNQ_CLASS_KTHREAD][(uint32_t)__builtin_ctz(runq_nonempty_bits[RUNQ_CLASS_KTHREAD])];
    if (runq_nonempty_bits[RUNQ_CLASS_PTHREAD] != 0u)
        return runq_head[RUNQ_CLASS_PTHREAD][(uint32_t)__builtin_ctz(runq_nonempty_bits[RUNQ_CLASS_PTHREAD])];
    return 0;
}

void sys_queue_sched_update(void)
{
    tcb_t *top = sys_queue_ready_pick_top();
    sys_state.top = top ? top : &idle_tcb;
}

int sys_queue_ready_push(tcb_t *t)
{
    uint32_t cls = (uint32_t)t->rq_class;
    uint32_t p = (uint32_t)t->prio;

    if (t->rq_queued)
        return 0;
    if (cls >= RUNQ_CLASS_COUNT)
        return -EINVAL;
    if (p >= MAX_PRIO)
        return -EINVAL;
    if (rq_total_count() >= READY_MAX)
        return -EAGAIN;

    t->rq_prev = runq_tail[cls][p];
    t->rq_next = 0;
    if (runq_tail[cls][p])
        runq_tail[cls][p]->rq_next = t;
    else
        runq_head[cls][p] = t;
    runq_tail[cls][p] = t;
    runq_nonempty_bits[cls] |= (1u << p);
    t->rq_queued = 1u;
    runnable_count[cls]++;
    if (t->sched_policy == SCHED_RR || t->sched_policy == SCHED_OTHER)
        t->slice_remaining = SCHED_RR_INTERVAL_TICKS;
    return 0;
}

void sys_queue_ready_remove(tcb_t *t)
{
    uint32_t cls;
    uint32_t p;

    if (!t || !t->rq_queued)
        return;

    cls = (uint32_t)t->rq_class;
    if (cls >= RUNQ_CLASS_COUNT)
        return;
    p = (uint32_t)t->prio;
    if (t->rq_prev)
        t->rq_prev->rq_next = t->rq_next;
    else
        runq_head[cls][p] = t->rq_next;

    if (t->rq_next)
        t->rq_next->rq_prev = t->rq_prev;
    else
        runq_tail[cls][p] = t->rq_prev;

    if (!runq_head[cls][p])
        runq_nonempty_bits[cls] &= ~(1u << p);

    t->rq_prev = 0;
    t->rq_next = 0;
    t->rq_queued = 0u;
    if (runnable_count[cls] > 0u)
        runnable_count[cls]--;
}

void sys_queue_ready_rotate(tcb_t *t)
{
    uint32_t cls;
    uint32_t p;
    tcb_t *new_head;

    if (!t || !t->rq_queued)
        return;
    cls = (uint32_t)t->rq_class;
    if (cls >= RUNQ_CLASS_COUNT)
        return;
    p = (uint32_t)t->prio;
    if (runq_head[cls][p] != t || !t->rq_next)
        return;

    new_head = t->rq_next;
    new_head->rq_prev = 0;
    runq_head[cls][p] = new_head;

    t->rq_next = 0;
    t->rq_prev = runq_tail[cls][p];
    runq_tail[cls][p]->rq_next = t;
    runq_tail[cls][p] = t;
}

uint32_t sys_queue_ready_count(void)
{
    return rq_total_count();
}

void sys_queue_sleep_insert(tcb_t *t)
{
    tcb_t **pp = &sleep_head;
    while (*pp && (int32_t)(t->wake_tick - (*pp)->wake_tick) >= 0)
        pp = &(*pp)->sleep_next;
    t->sleep_next = *pp;
    *pp = t;
}

void sys_queue_sleep_remove(tcb_t *t)
{
    tcb_t **pp = &sleep_head;
    while (*pp) {
        if (*pp == t) {
            *pp = t->sleep_next;
            t->sleep_next = 0;
            t->wake_tick = 0;
            return;
        }
        pp = &(*pp)->sleep_next;
    }
}

void sys_queue_sleep_tick(uint32_t now)
{
    while (sleep_head && (int32_t)(now - sleep_head->wake_tick) >= 0) {
        tcb_t *t = sleep_head;
        sleep_head = t->sleep_next;
        t->sleep_next = 0;
        t->wake_tick = 0;
        sys_queue_ready_push(t);
    }
    sys_queue_sched_update();
}
