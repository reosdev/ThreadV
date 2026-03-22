/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kmutex.c
* @brief  	ThreadV mutex core and K-mode mutex API
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Shared internal object model: U-mode pthread mutex syscalls and
*           K-mode kmutex API operate on the same pool. Enables K->U handoff.
*/
#include "errno.h"
#include "kmutex.h"
#include "kthread.h"

static sys_mutex_t sys_mutex_pool[KTHREAD_TCB_POOL_SIZE];
static sys_mutex_t *mutex_free_head;

void sys_mutex_pool_init(void)
{
    mutex_free_head = &sys_mutex_pool[0];
    for (uint32_t i = 0; i < KTHREAD_TCB_POOL_SIZE; i++) {
        sys_mutex_pool[i].in_use = 0;
        sys_mutex_pool[i].next = (i + 1 < KTHREAD_TCB_POOL_SIZE) ? &sys_mutex_pool[i + 1] : 0;
    }
}

static int mutex_handle_valid(uint32_t handle)
{
    if (handle == 0u || handle > KTHREAD_TCB_POOL_SIZE)
        return 0;
    return sys_mutex_pool[handle - 1u].in_use ? 1 : 0;
}

static sys_mutex_t *mutex_from_handle(uint32_t handle)
{
    if (!mutex_handle_valid(handle))
        return 0;
    return &sys_mutex_pool[handle - 1u];
}

static int mutex_waiter_push(sys_mutex_t *m, tcb_t *thread)
{
    if (!m || !thread)
        return -EINVAL;
    for (uint32_t i = 0; i < m->waiter_count; i++) {
        if (m->waiters[i] == thread)
            return 0;
    }
    if (m->waiter_count >= KTHREAD_TCB_POOL_SIZE)
        return -EAGAIN;
    m->waiters[m->waiter_count++] = thread;
    return 0;
}

static tcb_t *mutex_waiter_pop(sys_mutex_t *m)
{
    if (!m || m->waiter_count == 0u)
        return 0;
    tcb_t *next = m->waiters[0];
    for (uint32_t i = 1; i < m->waiter_count; i++)
        m->waiters[i - 1] = m->waiters[i];
    m->waiter_count--;
    return next;
}

int sys_mutex_obj_init(uint32_t *handle_ptr)
{
    if (!handle_ptr)
        return -EINVAL;
    if (*handle_ptr != 0u)
        return 0;  /* idempotent: already initialized (PTHREAD_MUTEX_INITIALIZER lazy path) */

    sys_mutex_t *m = mutex_free_head;
    if (!m)
        return -EAGAIN;
    mutex_free_head = m->next;
    m->in_use = 1;
    m->owner = 0;
    m->waiter_count = 0;
    *handle_ptr = (uint32_t)(m - sys_mutex_pool) + 1u;
    return 0;
}

int sys_mutex_obj_destroy(uint32_t *handle_ptr)
{
    if (!handle_ptr)
        return -EINVAL;

    uint32_t handle = *handle_ptr;
    if (handle == 0u)
        return 0;  /* idempotent: never initialized (PTHREAD_MUTEX_INITIALIZER never used) */

    sys_mutex_t *m = mutex_from_handle(handle);
    if (!m)
        return -EINVAL;
    if (m->owner || m->waiter_count)
        return -EBUSY;

    m->next = mutex_free_head;
    mutex_free_head = m;
    m->in_use = 0;
    *handle_ptr = 0;
    return 0;
}

int sys_mutex_obj_lock(uint32_t *handle_ptr, tcb_t *cur)
{
    if (!handle_ptr)
        return -EINVAL;
    if (!cur)
        return -ESRCH;

    sys_mutex_t *m = mutex_from_handle(*handle_ptr);
    if (!m)
        return -EINVAL;
    if (!m->owner) {
        m->owner = cur;
        return 0;
    }
    if (m->owner == cur)
        return -EDEADLK;
    if (mutex_waiter_push(m, cur) < 0)
        return -EAGAIN;

    sys_thread_block(cur);
    return 0;
}

int sys_mutex_obj_trylock(uint32_t *handle_ptr, tcb_t *cur)
{
    if (!handle_ptr)
        return -EINVAL;
    if (!cur)
        return -ESRCH;

    sys_mutex_t *m = mutex_from_handle(*handle_ptr);
    if (!m)
        return -EINVAL;
    if (!m->owner) {
        m->owner = cur;
        return 0;
    }
    if (m->owner == cur)
        return -EDEADLK;
    return -EBUSY;
}

int sys_mutex_obj_unlock_release(uint32_t *handle_ptr, tcb_t *cur)
{
    if (!handle_ptr)
        return -EINVAL;
    if (!cur)
        return -ESRCH;

    sys_mutex_t *m = mutex_from_handle(*handle_ptr);
    if (!m)
        return -EINVAL;
    if (m->owner != cur)
        return -EPERM;

    m->owner = 0;
    return 0;
}

int sys_mutex_obj_wake_waiter(uint32_t handle)
{
    sys_mutex_t *m = mutex_from_handle(handle);
    if (!m)
        return -EINVAL;
    if (m->owner)
        return 0;

    tcb_t *next = mutex_waiter_pop(m);
    if (!next)
        return 0;

    m->owner = next;
    sys_thread_unblock(next);
    return 0;
}

int kmutex_init(kmutex_t *m)
{
    if (!m)
        return -EINVAL;
    return sys_mutex_obj_init(&m->_opaque);
}

int kmutex_destroy(kmutex_t *m)
{
    if (!m)
        return -EINVAL;
    return sys_mutex_obj_destroy(&m->_opaque);
}

int kmutex_trylock(kmutex_t *m)
{
    if (!m)
        return -EINVAL;
    return sys_mutex_obj_trylock(&m->_opaque, sys_state.cur);
}

int kmutex_unlock(kmutex_t *m)
{
    int ret;
    if (!m)
        return -EINVAL;

    ret = sys_mutex_obj_unlock_release(&m->_opaque, sys_state.cur);
    if (ret != 0)
        return ret;

    sys_sync_kmutex_released(m);
    return 0;
}

void sys_sync_kmutex_released(kmutex_t *m)
{
    if (!m || m->_opaque == 0u)
        return;
    (void)sys_mutex_obj_wake_waiter(m->_opaque);
}
