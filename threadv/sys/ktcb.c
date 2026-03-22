/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	ktcb.c
* @brief  	ThreadV TCB pool with O(1) free list allocation
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#include "ktcb.h"

static tcb_t tcb_pool[KTHREAD_TCB_POOL_SIZE];

/* Free list: when free, t->rq_prev holds next free TCB. */
static tcb_t *free_head;

void ktcb_init(void)
{
    free_head = 0;
    for (uint32_t i = 0; i < KTHREAD_TCB_POOL_SIZE; i++) {
        ktcb_free(&tcb_pool[i]);
    }
}

tcb_t *ktcb_alloc(void)
{
    tcb_t *t = free_head;
    if (!t)
        return 0;
    free_head = t->rq_prev;
    t->in_use = 1;
    return t;
}

void ktcb_free(tcb_t *t)
{
    if (!t)
        return;
    t->in_use = 0;
    t->rq_prev = free_head;
    free_head = t;
}

int ktcb_exists(tcb_t *t)
{
    if (!t)
        return 0;
    uintptr_t offset = (uintptr_t)t - (uintptr_t)&tcb_pool[0];
    if (offset >= sizeof(tcb_pool))
        return 0;
    if (offset & (TCB_ALIGN - 1u))
        return 0;
    return t->in_use ? 1 : 0;
}

uint32_t ktcb_ptr_to_handle(tcb_t *t)
{
    return (t->in_use) ? (uint32_t)(t - tcb_pool) + 1u : 0u;
}

tcb_t *ktcb_handle_to_ptr(uint32_t handle)
{
    uint32_t idx = handle - 1u;
    return (idx < KTHREAD_TCB_POOL_SIZE && tcb_pool[idx].in_use) ? &tcb_pool[idx] : 0;
}
