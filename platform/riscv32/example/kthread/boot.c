/**
 * example kthread — M-mode bootstrap and kthread entry functions
 *
 * See main.c for the full scenario description.
 */
#include "kthread.h"
#include "kprintf.h"

volatile uint32_t shared_counter;
static kthread_t g_kthread_a;
static kthread_t g_kthread_b;

/**
 * @fn           kthread_a_entry — kthread_a entry: increments counter, returns (restart test)
 * @brief        Runs twice: first on create, second after kthread_b resumes it.
 * @param[in]    arg — unused
 */
static void kthread_a_entry(uint32_t arg)
{
    (void)arg;
    shared_counter++;
    if (shared_counter == 1u)
        kprintf("[SANITY] KTHREAD_A_RUN\n");
    else
        kprintf("[SANITY] KTHREAD_A_RESTART\n");
}

/**
 * @fn           kthread_b_entry — kthread_b entry: resumes kthread_a, then suspends self
 * @brief        Calls kthread_resume(g_kthread_a) to test preemptive restart.
 * @param[in]    arg — unused
 */
static void kthread_b_entry(uint32_t arg)
{
    (void)arg;
    kprintf("[SANITY] KTHREAD_B_RESUME\n");
    kthread_resume(g_kthread_a);
    kprintf("[SANITY] KTHREAD_B_DONE\n");
    kthread_suspend(kthread_current());
}

/**
 * @fn           threadv_app_bootstrap — M-mode bootstrap: create kthread_a and kthread_b
 * @brief        Creates two kernel threads (prio 0 and 1) for lifecycle demo.
 */
void threadv_app_bootstrap(void)
{
    if (kthread_create(&g_kthread_a, 0, 0, kthread_a_entry, 0, 0,
                       KTHREAD_OPT_KERNEL) != 0)
        for (;;) {}

    if (kthread_create(&g_kthread_b, 0, 0, kthread_b_entry, 0, 1,
                       KTHREAD_OPT_KERNEL) != 0)
        for (;;) {}

    kprintf("[SANITY] KTHREAD_CREATE_OK\n");
}
