/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kthread.c
* @brief  	ThreadV Kernel Thread API
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Public: kthread_create, delete, suspend, resume, current.
*           Internal: sched_*, ready_*
*/
#include "sys.h"
#include "kthread.h"
#include "ktcb.h"
#include "kalloc.h"
#include "kqueue.h"
#include "syscall_abi.h"
#include "irq_port.h"
#include "errno.h"

#define MAX_PRIO 32u
#define POSIX_PRIO_MAX  (MAX_PRIO - 1u)

extern volatile uint32_t irq_ticks;

static int ready_enqueue(tcb_t *t)
{
    uint32_t irq_state;
    int ret;

    if (!t)
        return -EINVAL;
    irq_state = sys_irq_save_disable();
    ret = sys_queue_ready_push(t);
    sys_queue_sched_update();
    sys_irq_restore(irq_state);
    return ret;
}

static void ready_dequeue(tcb_t *t)
{
    uint32_t irq_state;

    if (!t)
        return;
    irq_state = sys_irq_save_disable();
    sys_queue_ready_remove(t);
    sys_queue_sched_update();
    sys_irq_restore(irq_state);
}

/*--------------------------------------------------------------------------
 * TLS initialization (separate function, called from sys_thread_create)
 *------------------------------------------------------------------------*/

extern char __tdata_start[], __tdata_end[];
extern char __tbss_start[], __tbss_end[];

static void *sys_tls_init(tcb_t *t)
{
    uintptr_t tdata_start = (uintptr_t)__tdata_start;
    uintptr_t tdata_end   = (uintptr_t)__tdata_end;
    uintptr_t tbss_end    = (uintptr_t)__tbss_end;
    uint32_t tls_size;

    if (tdata_start >= tbss_end)
        tls_size = 0;
    else
        tls_size = (uint32_t)(tbss_end - tdata_start);

    if (tls_size == 0) {
        t->tls_base = 0;
        return (void *)1;  /* success, no TLS */
    }

    /* kalloc_alloc requires size in [KALLOC_MIN_BLOCK, KALLOC_MAX_BLOCK] */
    uint32_t alloc_size = tls_size;
    if (alloc_size < KALLOC_MIN_BLOCK)
        alloc_size = KALLOC_MIN_BLOCK;
    else if (alloc_size > KALLOC_MAX_BLOCK)
        alloc_size = KALLOC_MAX_BLOCK;

    void *base = kalloc_alloc(alloc_size);
    if (!base)
        return 0;

    /* Copy .tdata template */
    uint32_t tdata_len = (uint32_t)(tdata_end - tdata_start);
    for (uint32_t i = 0; i < tdata_len; i++)
        ((char *)base)[i] = ((char *)tdata_start)[i];

    /* Zero .tbss */
    uintptr_t tbss_start = (uintptr_t)__tbss_start;
    uint32_t tbss_off = (uint32_t)(tbss_start - tdata_start);
    uint32_t tbss_len = (uint32_t)(tbss_end - tbss_start);
    for (uint32_t i = 0; i < tbss_len; i++)
        ((char *)base)[tbss_off + i] = 0;

    t->tls_base = (uint32_t)base;
    t->lazy_context[13] = (uint32_t)base;  /* tp at offset 52 */
    return base;
}

/*--------------------------------------------------------------------------
 * Internal sys_ services (tcb_t-based, used by syscall handlers and kmutex)
 *------------------------------------------------------------------------*/

static void sys_return_handler(void);
extern void sys_context_switch(void);

int sys_thread_create(tcb_t **out, void *stack, uint32_t stack_size,
                      kthread_entry_t entry, uint32_t arg, uint32_t priority,
                      uint32_t options)
{
    if (!out || !entry)
        return -EINVAL;
    if (priority >= MAX_PRIO)
        return -EINVAL;

    tcb_t *t = ktcb_alloc();
    if (!t)
        return -EAGAIN;

    void *stack_top;
    uint32_t stack_base = 0;

    if (stack && stack_size > 0) {
        stack_top = (char *)stack + stack_size;
    } else {
        uint32_t alloc_size = (stack_size > 0) ? stack_size : KALLOC_MIN_BLOCK;
        void *base = kalloc_alloc(alloc_size);
        if (!base) {
            ktcb_free(t);
            return -ENOMEM;
        }
        stack_base = (uint32_t)base;
        stack_top = (char *)base + kalloc_block_size(base);
    }

    stack_top = (void *)((uint32_t)stack_top & ~15);

    for (uint32_t i = 0; i < CRIT_CONTEXT_SIZE; i++)
        t->crit_context[i] = 0;
    for (uint32_t i = 0; i < LAZY_CONTEXT_SIZE; i++)
        t->lazy_context[i] = 0;
    /* mstatus: MPP selects return privilege; MPIE=1, MIE=0 (enable after mret). */
    t->crit_context[0] = (options & KTHREAD_OPT_USER) ? 0x00000080u : 0x00001880u;
    t->crit_context[1] = (uint32_t)entry;
    t->crit_context[3] = (uint32_t)stack_top;
    if (!(options & KTHREAD_OPT_USER)) {
        t->crit_context[4] = (uint32_t)sys_return_handler;
        t->entry     = (uint32_t)entry;
        t->entry_arg = arg;
        t->stack_top = (uint32_t)stack_top;
    }
    if (options & KTHREAD_OPT_PACKED_START) {
        thread_start_pack_t *src = (thread_start_pack_t *)arg;
        thread_start_pack_t *dst = (thread_start_pack_t *)((uint32_t)stack_top - sizeof(thread_start_pack_t));
        if (!src)
            return -EINVAL;
        dst->start_routine = src->start_routine;
        dst->arg = src->arg;
        t->crit_context[8] = (uint32_t)dst;
    } else {
        t->crit_context[8] = arg;
    }

    t->in_use = 1;
    t->prio = (uint8_t)priority;
    t->rq_class = (options & KTHREAD_OPT_USER) ? RUNQ_CLASS_PTHREAD : RUNQ_CLASS_KTHREAD;
    t->sched_policy = (options & KTHREAD_OPT_USER)
        ? (uint8_t)((options & THREAD_CREATE_OPT_SCHED_MASK) >> THREAD_CREATE_OPT_SCHED_SHIFT)
        : SCHED_FIFO;
    t->slice_remaining = 0;
    t->rq_prev = 0;
    t->rq_next = 0;
    t->rq_queued = 0u;
    t->joiner = 0;
    t->join_value_ptr = 0;
    t->exit_value = 0;
    t->exit_done = 0;
    t->joinable = (options & KTHREAD_OPT_DETACHED) ? 0 : 1;
    t->stack_base = stack_base;
    t->tls_base = 0;

    if (options & KTHREAD_OPT_USER) {
        if (!sys_tls_init(t)) {
            if (stack_base)
                kalloc_free((void *)stack_base);
            ktcb_free(t);
            return -ENOMEM;
        }
    }

    *out = t;
    if (options & KTHREAD_OPT_SUSPENDED)
        return 0;
    return ready_enqueue(t);
}

int sys_thread_exists(tcb_t *t)
{
    return ktcb_exists(t);
}

int sys_thread_delete(tcb_t *t)
{
    if (!sys_thread_exists(t))
        return -ESRCH;
    ready_dequeue(t);
    if (t->stack_base)
        kalloc_free((void *)t->stack_base);
    if (t->tls_base)
        kalloc_free((void *)t->tls_base);
    ktcb_free(t);
    return 0;
}

void sys_thread_yield(void)
{
    tcb_t *cur = sys_state.cur;
    uint32_t irq_state;

    if (!cur)
        return;
    irq_state = sys_irq_save_disable();
    if (sys_queue_ready_count() > 1u)
        sys_queue_ready_rotate(cur);
    sys_queue_sched_update();
    sys_irq_restore(irq_state);
}

void sys_thread_block(tcb_t *thread)
{
    if (thread)
        ready_dequeue(thread);
}

void sys_thread_unblock(tcb_t *thread)
{
    if (thread)
        ready_enqueue(thread);
}

/*--------------------------------------------------------------------------
 * Public K-mode API (kthread_t wrappers over sys_ internals)
 *------------------------------------------------------------------------*/

int kthread_create(kthread_t *thread, void *stack, uint32_t stack_size,
                   kthread_entry_t entry, uint32_t arg, uint32_t priority,
                   uint32_t options)
{
    tcb_t *t;
    int ret = sys_thread_create(&t, stack, stack_size, entry, arg, priority, options);
    if (ret == 0 && thread)
        thread->_opaque = ktcb_ptr_to_handle(t);
    return ret;
}

int kthread_terminate(kthread_t thread)
{
    tcb_t *t = ktcb_handle_to_ptr(thread._opaque);
    if (!t)
        return -ESRCH;
    int is_self = (t == sys_state.cur);
    int ret = sys_thread_delete(t);
    if (ret == 0 && is_self)
        sys_context_switch();
    return ret;
}

#pragma message("sys_context_switch: using default weak stub — platform should override")
__attribute__((weak)) void sys_context_switch(void)
{
    __asm__ volatile("li a7, 0xFF; ecall" ::: "a7", "memory");
}

int kthread_suspend(kthread_t thread)
{
    tcb_t *t = ktcb_handle_to_ptr(thread._opaque);
    if (!t)
        return -ESRCH;
    ready_dequeue(t);
    if (t == sys_state.cur)
        sys_context_switch();
    return 0;
}

int kthread_resume(kthread_t thread)
{
    tcb_t *t = ktcb_handle_to_ptr(thread._opaque);
    if (!t)
        return -ESRCH;
    if (t->wake_tick) {
        uint32_t irq_state = sys_irq_save_disable();
        sys_queue_sleep_remove(t);
        sys_irq_restore(irq_state);
    }
    int ret = ready_enqueue(t);
    if (ret == 0 && sys_state.top != sys_state.cur) {
        uint32_t mscratch;
        __asm__ volatile("csrr %0, mscratch" : "=r"(mscratch));
        if (mscratch)
            sys_context_switch();
    }
    return ret;
}

kthread_t kthread_current(void)
{
    return (kthread_t){ ._opaque = ktcb_ptr_to_handle(sys_state.cur) };
}

int kthread_exists(kthread_t thread)
{
    return ktcb_handle_to_ptr(thread._opaque) != 0 ? 1 : 0;
}

void kthread_yield(void)
{
    sys_thread_yield();
    if (sys_state.top != sys_state.cur)
        sys_context_switch();
}

int kthread_sleep(uint32_t ticks)
{
    if (ticks == 0) {
        kthread_yield();
        return 0;
    }
    tcb_t *self = sys_state.cur;
    if (!self)
        return -ESRCH;
    uint32_t irq_state = sys_irq_save_disable();
    self->wake_tick = irq_ticks + ticks;
    sys_queue_sleep_insert(self);
    sys_queue_ready_remove(self);
    sys_queue_sched_update();
    sys_irq_restore(irq_state);
    sys_context_switch();
    return 0;
}

void sys_sleep_tick(void)
{
    sys_queue_sleep_tick(irq_ticks);
}

/*--------------------------------------------------------------------------
 * Scheduling policy services
 *------------------------------------------------------------------------*/

void sys_sched_tick(void)
{
    tcb_t *cur = sys_state.cur;
    if (!cur || cur->rq_class != RUNQ_CLASS_PTHREAD)
        return;
    if (cur->sched_policy != SCHED_RR && cur->sched_policy != SCHED_OTHER)
        return;
    if (cur->slice_remaining > 0)
        cur->slice_remaining--;
    if (cur->slice_remaining == 0) {
        sys_queue_ready_rotate(cur);
        cur->slice_remaining = SCHED_RR_INTERVAL_TICKS;
        sys_queue_sched_update();
    }
}

int sys_sched_setparam(tcb_t *t, uint32_t policy, uint32_t posix_prio)
{
    if (!sys_thread_exists(t))
        return -ESRCH;
    if (policy > SCHED_RR)
        return -EINVAL;
    if (posix_prio > POSIX_PRIO_MAX)
        return -EINVAL;
    uint32_t irq_state = sys_irq_save_disable();
    uint8_t old_prio = t->prio;
    uint8_t new_prio = (uint8_t)(POSIX_PRIO_MAX - posix_prio);
    t->sched_policy = (uint8_t)policy;
    t->prio = new_prio;
    if (t->rq_queued && new_prio != old_prio) {
        sys_queue_ready_remove(t);
        sys_queue_ready_push(t);
    }
    sys_queue_sched_update();
    sys_irq_restore(irq_state);
    return 0;
}

int sys_sched_getparam(tcb_t *t, uint32_t *policy_out, uint32_t *prio_out)
{
    if (!sys_thread_exists(t))
        return -ESRCH;
    if (policy_out)
        *policy_out = (uint32_t)t->sched_policy;
    if (prio_out)
        *prio_out = POSIX_PRIO_MAX - (uint32_t)t->prio;
    return 0;
}

static void sys_return_handler(void)
{
    tcb_t *self = sys_state.cur;
    self->crit_context[4] = (uint32_t)sys_return_handler;
    self->crit_context[8] = self->entry_arg;
    ready_dequeue(self);
    register uint32_t a0 __asm__("a0") = self->entry;
    register uint32_t a1 __asm__("a1") = self->stack_top;
    __asm__ volatile("j sys_context_restart" : : "r"(a0), "r"(a1) : "memory");
    __builtin_unreachable();
}
