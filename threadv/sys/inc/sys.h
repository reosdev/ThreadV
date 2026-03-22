/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys.h
* @brief  	ThreadV System Runtime State
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#pragma once

#include <stdint.h>
#include "threadv_config.h"

#ifndef PTHREAD_COUNT
#error "threadv_config.h must define PTHREAD_COUNT"
#endif
#ifndef KTHREAD_COUNT
#error "threadv_config.h must define KTHREAD_COUNT"
#endif
#define KTHREAD_TCB_POOL_SIZE  (PTHREAD_COUNT + KTHREAD_COUNT)

#ifndef SCHED_RR_INTERVAL_TICKS
#error "threadv_config.h must define SCHED_RR_INTERVAL_TICKS"
#endif

typedef void (*kthread_entry_t)(uint32_t arg);

/* Thread Control Block (per threadv-hla.md, rv32i) */
#define CRIT_CONTEXT_SIZE  20
#define LAZY_CONTEXT_SIZE  14
#define TCB_ALIGN  16u

/* Trap frame indices into crit_context[] (RISC-V layout) */
#define CRIT_MEPC_IDX  1
#define CRIT_MCAUSE_IDX 2
#define CRIT_A0_IDX    8
#define CRIT_A1_IDX    9
#define CRIT_A2_IDX   10
#define CRIT_A3_IDX   11
#define CRIT_A4_IDX   12
#define CRIT_A5_IDX   13
#define CRIT_A6_IDX   14
#define CRIT_A7_IDX   15

/* Ready queue class (kthread vs pthread) */
#define RUNQ_CLASS_KTHREAD  0u
#define RUNQ_CLASS_PTHREAD  1u
#define RUNQ_CLASS_COUNT    2u

typedef struct tcb {
    uint32_t  crit_context[CRIT_CONTEXT_SIZE];
    uint32_t  lazy_context[LAZY_CONTEXT_SIZE];

    uint32_t  stack_top;
    uint32_t  stack_base;  /* kalloc base; 0 = caller-provided stack */
    uint32_t  tls_base;    /* TLS block base; 0 = no TLS */
    uint32_t  entry;
    uint32_t  entry_arg;
    uint32_t  exit_value;

    uint8_t   in_use;
    uint8_t   prio;
    uint8_t   rq_class;
    uint8_t   rq_queued;
    uint8_t   exit_done;
    uint8_t   joinable;
    uint8_t   sched_policy;

    uint16_t  slice_remaining;
    uint32_t  wake_tick;

    uint32_t  *join_value_ptr;
    struct tcb *joiner;
    struct tcb *sleep_next;
    struct tcb *rq_prev;
    struct tcb *rq_next;
} __attribute__((aligned(TCB_ALIGN))) tcb_t;

struct kmutex;

/* Internal mutex object (pool element). */
typedef struct sys_mutex {
    uint8_t in_use;
    union {
        tcb_t *owner;              /* when in_use */
        struct sys_mutex *next;    /* when !in_use, free list */
    };
    tcb_t *waiters[KTHREAD_TCB_POOL_SIZE];
    uint32_t waiter_count;
} sys_mutex_t;

/* System scheduler/trap state (single base for fast asm access). */
typedef struct sys_state {
    tcb_t    *top;        /* highest priority running task */
    tcb_t    *cur;        /* current task */
    uint32_t *active_frame; /* active trap frame pointer (anchor for first-level, stack for nested) */
    const uint32_t trap_stack_top; /* trap stack top address */
    const uint32_t xvt_base;   /* exception vector table base */
    const uint32_t ivt_base;   /* interrupt vector table base */
} sys_state_t;

extern sys_state_t sys_state;

/* Internal boot/runtime entry points. */
void sys_init(void);
void sys_exception_init(void);
void sys_halt(uint32_t reason, uint32_t code) __attribute__((noreturn));

/* Panic reason codes for default trap policy and diagnostics. */
#define SYS_PANIC_DEFAULT_EXCEPTION 1u
#define SYS_PANIC_DEFAULT_INTERRUPT 2u

/* Last panic snapshot (for debug/sanity observability). */
extern volatile uint32_t sys_panic_last_reason;
extern volatile uint32_t sys_panic_last_code;

/* Internal thread services (tcb_t-based, not public K-mode API). */
int  sys_thread_create(tcb_t **out, void *stack, uint32_t stack_size,
                       kthread_entry_t entry, uint32_t arg, uint32_t priority,
                       uint32_t options);
int  sys_thread_exists(tcb_t *t);
int  sys_thread_delete(tcb_t *t);
void sys_thread_yield(void);
void sys_thread_block(tcb_t *thread);
void sys_thread_unblock(tcb_t *thread);
void sys_sync_kmutex_released(struct kmutex *m);
void sys_sleep_tick(void);
void sys_sched_tick(void);
int  sys_sched_setparam(tcb_t *t, uint32_t policy, uint32_t posix_prio);
int  sys_sched_getparam(tcb_t *t, uint32_t *policy_out, uint32_t *prio_out);
void sys_idle_init(void);
void sys_timer_setup(void);
void sys_timer_handler(void);
