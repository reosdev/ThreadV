/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_call.c
* @brief  	ThreadV Syscall and Interrupt Vector Registration
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Ecall handler, vector registration. Dispatch is done in ASM (trap.S).
*/
#include "sys.h"
#include "syscall_abi.h"
#include "ktcb.h"
#include "kmutex.h"
#include "sys_console.h"
#include "sys_vector.h"
#include "errno.h"

#define EXC_ECALL_U  8
#define EXC_ECALL_M  11
#define IRQ_MACHINE_TIMER  7

#define SYSCALL_CONTEXT_SWITCH  0xFFu

static void ecall_handler(void);

static int32_t mutex_init_handler(uint32_t mutex_ptr_u)
{
    return (int32_t)sys_mutex_obj_init((uint32_t *)mutex_ptr_u);
}

static int32_t mutex_destroy_handler(uint32_t mutex_ptr_u)
{
    return (int32_t)sys_mutex_obj_destroy((uint32_t *)mutex_ptr_u);
}

static int32_t mutex_lock_handler(uint32_t mutex_ptr_u)
{
    return (int32_t)sys_mutex_obj_lock((uint32_t *)mutex_ptr_u, sys_state.cur);
}

static int32_t mutex_trylock_handler(uint32_t mutex_ptr_u)
{
    return (int32_t)sys_mutex_obj_trylock((uint32_t *)mutex_ptr_u, sys_state.cur);
}

static int32_t mutex_unlock_handler(uint32_t mutex_ptr_u)
{
    uint32_t *handle_ptr = (uint32_t *)mutex_ptr_u;
    int ret = sys_mutex_obj_unlock_release(handle_ptr, sys_state.cur);
    if (ret != 0)
        return (int32_t)ret;
    return (int32_t)sys_mutex_obj_wake_waiter(*handle_ptr);
}

static void ecall_handler(void)
{
    uint32_t *save = sys_state.active_frame;
    if (!save)
        return;

    uint32_t a7 = save[CRIT_A7_IDX];
    uint32_t a0 = save[CRIT_A0_IDX];
    uint32_t a1 = save[CRIT_A1_IDX];
    uint32_t a2 = save[CRIT_A2_IDX];
    uint32_t a3 = save[CRIT_A3_IDX];
    uint32_t a4 = save[CRIT_A4_IDX];
    uint32_t a5 = save[CRIT_A5_IDX];
    uint32_t a6 = save[CRIT_A6_IDX];
    uint32_t mepc = save[CRIT_MEPC_IDX];

    save[CRIT_MEPC_IDX] = mepc + 4u;

    int32_t ret = -ENOSYS;

    switch (a7) {
    case SYSCALL_PTHREAD_CREATE: {
        tcb_t *new_tcb;
        ret = sys_thread_create(&new_tcb, (void *)a1, a2,
                                (kthread_entry_t)a3, a4, a5, a6);
        if (ret == 0)
            *(uint32_t *)a0 = ktcb_ptr_to_handle(new_tcb);
        break;
    }
    case SYSCALL_PTHREAD_SELF:
        ret = 0;
        break;
    case SYSCALL_PTHREAD_JOIN: {
        tcb_t *target = ktcb_handle_to_ptr((uint32_t)a0);
        tcb_t *cur = sys_state.cur;
        if (!target)
            ret = -ESRCH;
        else if (!cur)
            ret = -ESRCH;
        else if (target == cur)
            ret = -EDEADLK;
        else if (!target->joinable)
            ret = -EINVAL;
        else if (target->joiner && target->joiner != cur)
            ret = -EINVAL;
        else if (target->exit_done) {
            ret = 0;
            if (a1)
                *(uint32_t *)a1 = target->exit_value;
            sys_thread_delete(target);
        } else {
            target->joiner = cur;
            cur->join_value_ptr = (uint32_t *)a1;
            sys_thread_block(cur);
            ret = 0;
        }
        break;
    }
    case SYSCALL_PTHREAD_EXIT: {
        tcb_t *cur = sys_state.cur;
        if (!cur) {
            ret = -ESRCH;
            break;
        }
        cur->exit_value = a0;
        cur->exit_done = 1;
        if (cur->joiner) {
            if (cur->joiner->join_value_ptr)
                *cur->joiner->join_value_ptr = cur->exit_value;
            cur->joiner->join_value_ptr = 0;
            sys_thread_unblock(cur->joiner);
            cur->joiner = 0;
            sys_thread_delete(cur);
        } else if (!cur->joinable) {
            sys_thread_delete(cur);
        } else {
            sys_thread_block(cur);
        }
        ret = 0;
        break;
    }
    case SYSCALL_PTHREAD_DETACH: {
        tcb_t *target = ktcb_handle_to_ptr((uint32_t)a0);
        if (!target)
            ret = -ESRCH;
        else if (!target->joinable)
            ret = -EINVAL;
        else if (target->joiner)
            ret = -EINVAL;
        else {
            target->joinable = 0;
            if (target->exit_done)
                sys_thread_delete(target);
            ret = 0;
        }
        break;
    }
    case SYSCALL_YIELD:
        sys_thread_yield();
        ret = 0;
        break;
    case SYSCALL_PUTCHAR:
        ret = sys_console_putc((int)(a0 & 0xffu));
        break;
    case SYSCALL_MUTEX_INIT:
        ret = mutex_init_handler(a0);
        break;
    case SYSCALL_MUTEX_DESTROY:
        ret = mutex_destroy_handler(a0);
        break;
    case SYSCALL_MUTEX_LOCK: {
        uint32_t *hp = (uint32_t *)a0;
        if (hp && *hp == 0u) {
            ret = mutex_init_handler(a0);
            if (ret != 0)
                break;
        }
        ret = mutex_lock_handler(a0);
        break;
    }
    case SYSCALL_MUTEX_TRYLOCK: {
        uint32_t *hp = (uint32_t *)a0;
        if (hp && *hp == 0u) {
            ret = mutex_init_handler(a0);
            if (ret != 0)
                break;
        }
        ret = mutex_trylock_handler(a0);
        break;
    }
    case SYSCALL_MUTEX_UNLOCK: {
        uint32_t *hp = (uint32_t *)a0;
        if (hp && *hp == 0u) {
            ret = -EINVAL;
            break;
        }
        ret = mutex_unlock_handler(a0);
        break;
    }
    case SYSCALL_EXIT:
        sys_halt(0u, a0);
        break;
    case SYSCALL_SCHED_SETPARAM: {
        tcb_t *target = ktcb_handle_to_ptr((uint32_t)a0);
        if (!target)
            ret = -ESRCH;
        else
            ret = (int32_t)sys_sched_setparam(target, a1, a2);
        break;
    }
    case SYSCALL_SCHED_GETPARAM: {
        tcb_t *target = ktcb_handle_to_ptr((uint32_t)a0);
        uint32_t pol, pri;
        if (!target)
            ret = -ESRCH;
        else {
            ret = (int32_t)sys_sched_getparam(target, &pol, &pri);
            if (ret == 0) {
                *(uint32_t *)a1 = pol;
                *(uint32_t *)a2 = pri;
            }
        }
        break;
    }
    case SYSCALL_CONTEXT_SWITCH:
        if (save[CRIT_MCAUSE_IDX] == EXC_ECALL_M)
            ret = 0;
        break;
    default:
        break;
    }

    if (a7 == SYSCALL_PTHREAD_SELF) {
        uint32_t *s = sys_state.active_frame;
        if (s)
            s[8] = ktcb_ptr_to_handle(sys_state.cur);
    } else {
        uint32_t *s = sys_state.active_frame;
        if (s)
            s[8] = (uint32_t)ret;
    }
}

void sys_exception_init(void)
{
    sys_set_exception_vector(EXC_ECALL_U, ecall_handler);
    sys_set_exception_vector(EXC_ECALL_M, ecall_handler);
    sys_set_interrupt_vector(IRQ_MACHINE_TIMER, sys_timer_handler);
}
