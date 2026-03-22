/**
 * example1_pthreads — Pure U-mode pthread demo
 *
 * Creates two worker pthreads that increment a shared counter via
 * sched_yield(), joins them, and exits cleanly.
 */
#include "pthread.h"
#include "sched.h"
#include "stdio.h"
#include "unistd.h"

volatile uint32_t p1_done;
volatile uint32_t p2_done;
volatile uint32_t shared_counter;

/**
 * @fn           pthread_worker1 — worker thread that increments shared counter
 * @brief        First worker: increments shared_counter 100 times, yields, sets p1_done.
 * @param[in]    arg — unused
 * @return       (void *)0x1111 on success
 */
static void *pthread_worker1(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < 100; i++) {
        shared_counter++;
        sched_yield();
    }
    p1_done = 1;
    (void)puts("[SANITY] WORKER1_DONE");
    return (void *)0x1111;
}

/**
 * @fn           pthread_worker2 — worker thread that increments shared counter
 * @brief        Second worker: increments shared_counter 100 times, yields, sets p2_done.
 * @param[in]    arg — unused
 * @return       (void *)0x2222 on success
 */
static void *pthread_worker2(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < 100; i++) {
        shared_counter++;
        sched_yield();
    }
    p2_done = 1;
    (void)puts("[SANITY] WORKER2_DONE");
    return (void *)0x2222;
}

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Creates two worker pthreads, joins them, verifies shared_counter == 200.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] UMODE_ENTRY_OK");
    (void)puts("[SANITY] CONSOLE_PUTS_OK");

    pthread_t t1, t2;
    void *ret1, *ret2;

    if (pthread_create(&t1, 0, pthread_worker1, 0) != 0)
        for (;;) {}
    if (pthread_create(&t2, 0, pthread_worker2, 0) != 0)
        for (;;) {}

    pthread_join(t1, &ret1);
    pthread_join(t2, &ret2);

    (void)puts("[SANITY] PTHREAD_FLOW_OK");

    (void)ret1;
    (void)ret2;

    if (p1_done && p2_done && shared_counter == 200u)
        (void)puts("[SANITY] PROGRESS_OK");

    _exit(0);
}
