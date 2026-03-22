/**
 * sched example — SCHED_RR preemptive time-slicing vs SCHED_FIFO
 *
 * Two SCHED_RR workers at the same priority run tight loops (no yield).
 * Timer-driven quantum rotation allows both to make progress.
 * One SCHED_FIFO worker at the same priority runs after them.
 * Because FIFO has no time slice, it runs to completion once scheduled.
 */
#include "pthread.h"
#include "sched.h"
#include "stdio.h"
#include "unistd.h"

#define WORK_ITERATIONS  500u
#define RR_PRIO          15

volatile uint32_t rr1_count;
volatile uint32_t rr2_count;
volatile uint32_t fifo_count;

/**
 * @fn           rr_worker1 — SCHED_RR worker 1
 * @brief        Increments rr1_count WORK_ITERATIONS times, prints RR1_DONE.
 * @param[in]    arg — unused
 * @return       0 on success
 */
static void *rr_worker1(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < WORK_ITERATIONS; i++)
        rr1_count++;
    (void)puts("[SANITY] RR1_DONE");
    return 0;
}

/**
 * @fn           rr_worker2 — SCHED_RR worker 2
 * @brief        Increments rr2_count WORK_ITERATIONS times, prints RR2_DONE.
 * @param[in]    arg — unused
 * @return       0 on success
 */
static void *rr_worker2(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < WORK_ITERATIONS; i++)
        rr2_count++;
    (void)puts("[SANITY] RR2_DONE");
    return 0;
}

/**
 * @fn           fifo_worker — SCHED_FIFO worker
 * @brief        Increments fifo_count WORK_ITERATIONS times, prints FIFO_DONE.
 * @param[in]    arg — unused
 * @return       0 on success
 */
static void *fifo_worker(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < WORK_ITERATIONS; i++)
        fifo_count++;
    (void)puts("[SANITY] FIFO_DONE");
    return 0;
}

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Creates two SCHED_RR and one SCHED_FIFO workers, joins, verifies counts.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] UMODE_ENTRY_OK");

    pthread_attr_t rr_attr, fifo_attr;
    struct sched_param sp;

    pthread_attr_init(&rr_attr);
    pthread_attr_setinheritsched(&rr_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&rr_attr, SCHED_RR);
    sp.sched_priority = RR_PRIO;
    pthread_attr_setschedparam(&rr_attr, &sp);

    pthread_attr_init(&fifo_attr);
    pthread_attr_setinheritsched(&fifo_attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&fifo_attr, SCHED_FIFO);
    sp.sched_priority = RR_PRIO;
    pthread_attr_setschedparam(&fifo_attr, &sp);

    pthread_t t_rr1, t_rr2, t_fifo;

    if (pthread_create(&t_rr1, &rr_attr, rr_worker1, 0) != 0)
        for (;;) {}
    if (pthread_create(&t_rr2, &rr_attr, rr_worker2, 0) != 0)
        for (;;) {}
    if (pthread_create(&t_fifo, &fifo_attr, fifo_worker, 0) != 0)
        for (;;) {}

    pthread_join(t_rr1, 0);
    pthread_join(t_rr2, 0);
    pthread_join(t_fifo, 0);

    if (rr1_count == WORK_ITERATIONS && rr2_count == WORK_ITERATIONS
        && fifo_count == WORK_ITERATIONS)
        (void)puts("[SANITY] SCHED_OK");
    else
        (void)puts("[SANITY] SCHED_FAIL");

    (void)puts("[SANITY] PROGRESS_OK");
    _exit(0);
}
