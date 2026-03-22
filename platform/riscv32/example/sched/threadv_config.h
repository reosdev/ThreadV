/**
 * ThreadV Static Configuration — sched example
 * Demonstrates SCHED_RR preemptive time-slicing and SCHED_FIFO.
 */
#pragma once

#define PTHREAD_COUNT       5
#define KTHREAD_COUNT       1

#define INTERRUPT_STACK_SIZE 512

#define SCHED_RR_INTERVAL_TICKS  5

#define KTHREAD_STACK_POOL_SIZE 8192
