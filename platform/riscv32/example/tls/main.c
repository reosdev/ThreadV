/**
 * example tls — Thread-Local Storage (__thread) demo
 *
 * Creates three worker pthreads; each has its own __thread int tls_var.
 * Each worker modifies and prints its tls_var to verify TLS isolation.
 */
#include "pthread.h"
#include "stdio.h"
#include "unistd.h"

static __thread int tls_var = 42;

/**
 * @fn           worker1 — TLS worker: tls_var += 1
 * @brief        Modifies thread-local tls_var, returns new value.
 * @param[in]    arg — unused
 * @return       (void *)(uintptr_t)tls_var (43)
 */
static void *worker1(void *arg)
{
    (void)arg;
    tls_var += 1;
    return (void *)(uintptr_t)tls_var;
}

/**
 * @fn           worker2 — TLS worker: tls_var += 10
 * @brief        Modifies thread-local tls_var, returns new value.
 * @param[in]    arg — unused
 * @return       (void *)(uintptr_t)tls_var (52)
 */
static void *worker2(void *arg)
{
    (void)arg;
    tls_var += 10;
    return (void *)(uintptr_t)tls_var;
}

/**
 * @fn           worker3 — TLS worker: tls_var += 100
 * @brief        Modifies thread-local tls_var, returns new value.
 * @param[in]    arg — unused
 * @return       (void *)(uintptr_t)tls_var (142)
 */
static void *worker3(void *arg)
{
    (void)arg;
    tls_var += 100;
    return (void *)(uintptr_t)tls_var;
}

/**
 * @fn           pthread_main — main U-mode entry point
 * @brief        Creates three TLS workers, joins, verifies per-thread tls_var isolation.
 * @param[in]    arg — unused
 */
void pthread_main(uint32_t arg)
{
    (void)arg;
    (void)puts("[SANITY] UMODE_ENTRY_OK");
    (void)puts("[SANITY] CONSOLE_PUTS_OK");

    pthread_t t1, t2, t3;
    void *r1, *r2, *r3;

    if (pthread_create(&t1, 0, worker1, 0) != 0)
        for (;;) {}
    if (pthread_create(&t2, 0, worker2, 0) != 0)
        for (;;) {}
    if (pthread_create(&t3, 0, worker3, 0) != 0)
        for (;;) {}

    pthread_join(t1, &r1);
    pthread_join(t2, &r2);
    pthread_join(t3, &r3);

    if ((uintptr_t)r1 == 43 && (uintptr_t)r2 == 52 && (uintptr_t)r3 == 142)
        (void)puts("[SANITY] TLS_OK");

    (void)puts("[SANITY] PROGRESS_OK");
    _exit(0);
}
