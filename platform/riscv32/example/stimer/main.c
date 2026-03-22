/**
 * example stimer — U-mode verification of S-mode timer driver
 *
 * Waits for two S-mode timer interrupt firings (programmed in boot.c),
 * then verifies stimer_hit_count == 2.
 */
#include "stdio.h"
#include "unistd.h"
#include "sched.h"

#define STIMER_FIRES  2

extern volatile uint32_t stimer_hit_count;

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Waits for stimer_hit_count >= 2, verifies S-mode timer fired twice.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] STIMER_UMODE_ENTRY");

    for (uint32_t i = 0; i < 200000u; i++) {
        if (stimer_hit_count >= STIMER_FIRES)
            break;
        sched_yield();
    }

    if (stimer_hit_count == STIMER_FIRES)
        (void)puts("[SANITY] STIMER_OK");
    else
        (void)puts("[SANITY] STIMER_FAIL");

    (void)puts("[SANITY] PROGRESS_OK");
    _exit(0);
}
