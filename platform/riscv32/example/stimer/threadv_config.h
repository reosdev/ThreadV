/**
 * ThreadV Static Configuration — example stimer
 * S-mode timer driver test (second timer interrupt source).
 */
#pragma once

#define PTHREAD_COUNT       1
#define KTHREAD_COUNT       2

#define INTERRUPT_STACK_SIZE 512

#define SCHED_RR_INTERVAL_TICKS  10

#define KTHREAD_STACK_POOL_SIZE 8192
