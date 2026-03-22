/**
 * example kthread — U-mode verification of kthread lifecycle
 *
 * Exercises: create, preemptive resume, self-suspend, return handler
 * restart, and priority ordering.
 *
 * Phase 1 — kthread_a runs and returns:
 *   1. Bootstrap creates kthread_a (prio 0) and kthread_b (prio 1).
 *   2. Scheduler picks kthread_a (highest prio).
 *   3. kthread_a: ++counter(1), prints A_RUN, returns.
 *      Return handler reinits context and suspends (dequeued).
 *
 * Phase 2 — kthread_b resumes kthread_a (preemptive restart test):
 *   4. Scheduler picks kthread_b (only kthread left).
 *   5. kthread_b: prints B_RESUME, calls kthread_resume(kthread_a).
 *      kthread_a has higher prio -> immediate preemption.
 *   6. kthread_a re-executes from beginning: ++counter(2),
 *      prints A_RESTART, returns -> reinit + suspend.
 *
 * Phase 3 — kthread_b finishes:
 *   7. kthread_b resumes from inside kthread_resume call.
 *   8. kthread_b: prints B_DONE, suspends self.
 *
 * Phase 4 — U-mode verification:
 *   9. No kthreads runnable, scheduler picks pthread_main.
 *  10. pthread_main verifies shared_counter == 2.
 */
#include "stdio.h"
#include "unistd.h"

extern volatile uint32_t shared_counter;

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Verifies shared_counter == 2 after kthread_a and kthread_b complete.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] UMODE_ENTRY_OK");

    if (shared_counter == 2u)
        (void)puts("[SANITY] KTHREAD_COUNTER_OK");

    (void)puts("[SANITY] PROGRESS_OK");
    _exit(0);
}
