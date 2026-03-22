/**
 * example k2u — M-mode bootstrap and producer kthread
 *
 * See main.c for the full scenario description.
 */
#include "kthread.h"
#include "kprintf.h"

#define K2U_MAGIC 0xCAFEu

kmutex_t g_ku_mutex;
volatile uint32_t shared_data;

/**
 * @fn           producer_entry — kernel producer: acquires mutex, sleeps, writes data, unlocks
 * @brief        Holds g_ku_mutex for 3 ticks, writes K2U_MAGIC to shared_data, unlocks.
 * @param[in]    arg — unused
 */
static void producer_entry(uint32_t arg)
{
    (void)arg;
    if (kmutex_trylock(&g_ku_mutex) != 0)
        for (;;) {}

    kprintf("[SANITY] K2U_PRODUCER_SLEEP\n");
    kthread_sleep(3);

    shared_data = K2U_MAGIC;
    kprintf("[SANITY] K2U_PRODUCER_UNLOCK\n");
    kmutex_unlock(&g_ku_mutex);
}

/**
 * @fn           threadv_app_bootstrap — M-mode bootstrap: init mutex, create producer kthread
 * @brief        Initializes g_ku_mutex and creates producer kthread for K-to-U handoff.
 */
void threadv_app_bootstrap(void)
{
    if (kmutex_init(&g_ku_mutex) != 0)
        for (;;) {}

    kthread_t producer;
    if (kthread_create(&producer, 0, 0, producer_entry, 0, 0,
                       KTHREAD_OPT_KERNEL) != 0)
        for (;;) {}

    kprintf("[SANITY] K2U_BOOT_OK\n");
}
