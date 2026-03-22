/**
 * example2_mutex — U-mode pthread_mutex demo
 *
 * Two workers lock/unlock a shared mutex to increment a counter.
 * Verifies shared_counter == 200 after both join.
 */
#include "pthread.h"
#include "sched.h"
#include "stdio.h"
#include "unistd.h"

volatile uint32_t p1_done;
volatile uint32_t p2_done;
volatile uint32_t mutex_fail;
volatile uint32_t shared_counter;
pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @fn           pthread_worker1 — worker that locks mutex, increments counter, unlocks
 * @brief        First worker: acquires g_mutex 100 times, increments shared_counter.
 * @param[in]    arg — unused
 * @return       (void *)0x1111 on success; (void *)0xdead0001/0xdead0002 on lock/unlock failure
 */
static void *pthread_worker1(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < 100; i++) {
        if (pthread_mutex_lock(&g_mutex) != 0) {
            mutex_fail = 1;
            return (void *)0xdead0001;
        }
        shared_counter++;
        if (pthread_mutex_unlock(&g_mutex) != 0) {
            mutex_fail = 2;
            return (void *)0xdead0002;
        }
    }
    p1_done = 1;
    (void)puts("[SANITY] WORKER1_DONE");
    return (void *)0x1111;
}

/**
 * @fn           pthread_worker2 — worker that locks mutex, increments counter, unlocks
 * @brief        Second worker: acquires g_mutex 100 times, increments shared_counter.
 * @param[in]    arg — unused
 * @return       (void *)0x2222 on success; (void *)0xdead0003/0xdead0004 on lock/unlock failure
 */
static void *pthread_worker2(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < 100; i++) {
        if (pthread_mutex_lock(&g_mutex) != 0) {
            mutex_fail = 3;
            return (void *)0xdead0003;
        }
        shared_counter++;
        if (pthread_mutex_unlock(&g_mutex) != 0) {
            mutex_fail = 4;
            return (void *)0xdead0004;
        }
    }
    p2_done = 1;
    (void)puts("[SANITY] WORKER2_DONE");
    return (void *)0x2222;
}

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Creates two mutex workers, joins them, verifies shared_counter == 200.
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

    if (mutex_fail == 0u && shared_counter == 200u)
        (void)puts("[SANITY] MUTEX_OK");
    else
        (void)puts("[SANITY] MUTEX_FAIL");

    (void)puts("[SANITY] PTHREAD_FLOW_OK");

    (void)ret1;
    (void)ret2;

    if (p1_done && p2_done)
        (void)puts("[SANITY] PROGRESS_OK");

    _exit(0);
}
