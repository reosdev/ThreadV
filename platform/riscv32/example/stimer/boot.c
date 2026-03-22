/**
 * example stimer — M-mode bootstrap: S-mode timer interrupt test
 *
 * Programs stimecmp to fire STIMER_DELTA mtime units from now,
 * registers a custom interrupt handler that records the hit and
 * re-arms once, then disables.  Two kthread firings total.
 */
#include "kthread.h"
#include "kprintf.h"
#include "stimer.h"
#include "kconfig.h"
#include "board.h"

#define STIMER_DELTA  (TIMER_TICK_DELTA * 3)
#define STIMER_FIRES  2

/**
 * @fn           read_time — read mtime CSR (time low 32 bits)
 * @brief        Returns current mtime value for stimecmp programming.
 * @return       Lower 32 bits of mtime
 */
static inline uint32_t read_time(void)
{
    uint32_t t;
    __asm__ volatile("csrr %0, time" : "=r"(t));
    return t;
}

volatile uint32_t stimer_hit_count;
volatile uint32_t last_time_lo;

/**
 * @fn           stimer_test_handler — S-mode timer interrupt handler
 * @brief        Records hit, re-arms once, then disables after STIMER_FIRES.
 */
static void stimer_test_handler(void)
{
    uint32_t now = read_time();
    last_time_lo = now;
    stimer_hit_count++;

    if (stimer_hit_count < STIMER_FIRES) {
        stimer_set((uint64_t)now + STIMER_DELTA);
    } else {
        stimer_clear();
        stimer_disable();
    }
}

/**
 * @fn           threadv_app_bootstrap — M-mode bootstrap: register stimer handler, arm S-mode timer
 * @brief        Registers stimer_test_handler for IRQ 5, programs stimecmp, enables S-mode timer.
 */
void threadv_app_bootstrap(void)
{
    kconfig_interrupt_vector(5, stimer_test_handler);

    uint64_t target = (uint64_t)read_time() + STIMER_DELTA;
    stimer_set(target);
    stimer_enable();

    kprintf("[SANITY] STIMER_ARMED\n");
}
