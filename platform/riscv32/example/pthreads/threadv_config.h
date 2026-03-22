/**
 * ThreadV Static Configuration — example1_pthreads
 * Pure U-mode pthread demo (no extra kernel threads).
 */
#pragma once

#define PTHREAD_COUNT       4
#define KTHREAD_COUNT       1

#define INTERRUPT_STACK_SIZE 512

#define SCHED_RR_INTERVAL_TICKS  10

#define KTHREAD_STACK_POOL_SIZE 8192
