/**
 * ThreadV Static Configuration — example3_k2u
 * Kernel threads + K-to-U mutex synchronization demo.
 */
#pragma once

#define PTHREAD_COUNT       4
#define KTHREAD_COUNT       3

#define INTERRUPT_STACK_SIZE 512

#define SCHED_RR_INTERVAL_TICKS  10

#define KTHREAD_STACK_POOL_SIZE 8192
