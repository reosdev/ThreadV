/**
 * example k2u — U-mode consumer for K-to-U mutex-guarded handoff
 *
 * Demonstrates cross-privilege synchronization: a kernel-mode producer
 * thread holds a shared mutex, sleeps for a few timer ticks, writes
 * data, then unlocks -- waking a blocked U-mode consumer.
 *
 * Flow:
 *   1. Bootstrap: kmutex_init, create producer kthread (prio 0, active).
 *   2. Producer runs first (highest prio): acquires mutex, sleeps 3
 *      ticks while holding the lock.
 *   3. pthread_main runs: calls pthread_mutex_lock -> blocks because
 *      the producer holds the mutex. Idle thread runs WFI.
 *   4. Timer wakes producer after 3 ticks -> preempts idle.
 *   5. Producer writes shared_data, kmutex_unlock (wakes U-mode
 *      waiter), returns (auto-suspend via return handler).
 *   6. pthread_main unblocks, verifies shared_data, exits.
 */
#include "pthread.h"
#include "stdio.h"
#include "unistd.h"

#define K2U_MAGIC 0xCAFEu

extern pthread_mutex_t g_ku_mutex;
extern volatile uint32_t shared_data;

/**
 * @fn           pthread_main — main U-mode consumer for K-to-U mutex handoff
 * @brief        Locks g_ku_mutex (blocks until producer unlocks), verifies shared_data.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] K2U_UMODE_ENTRY");

    if (pthread_mutex_lock(&g_ku_mutex) != 0)
        for (;;) {}

    if (shared_data == K2U_MAGIC)
        (void)puts("[SANITY] K2U_DATA_OK");

    pthread_mutex_unlock(&g_ku_mutex);

    (void)puts("[SANITY] K2U_DONE");
    _exit(0);
}
