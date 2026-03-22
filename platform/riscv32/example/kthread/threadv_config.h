/**
 * ThreadV Static Configuration — example kthread
 * Kthread lifecycle demo (create, suspend, resume, yield, return handler).
 */
#pragma once

#define PTHREAD_COUNT       1
#define KTHREAD_COUNT       3

#define INTERRUPT_STACK_SIZE 512

#define SCHED_RR_INTERVAL_TICKS  10

#define KTHREAD_STACK_POOL_SIZE 8192
