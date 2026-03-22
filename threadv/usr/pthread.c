/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	pthread.c
* @brief  	ThreadV pthread API - user-space syscall stubs
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  POSIX-aligned. See docs/threadv-api.md.
*/
#include "pthread.h"
#include "errno.h"
#include "syscall.h"

static int posix_ret(int rc)
{
    return (rc < 0) ? -rc : rc;
}

/* Trampoline: calls start_routine(arg), then pthread_exit(result).
 * Kernel creates thread with entry=__pthread_trampoline, arg=packed {start_routine,arg}.
 */
typedef struct {
    void *(*start_routine)(void *);
    void *arg;
} _pthread_start_t;

void __pthread_trampoline(uint32_t packed)
{
    _pthread_start_t *p = (_pthread_start_t *)packed;
    void *ret = p->start_routine ? p->start_routine(p->arg) : 0;
    pthread_exit(ret);
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg)
{
    if (!thread || !start_routine)
        return EINVAL;

    _pthread_start_t start_info;
    start_info.start_routine = start_routine;
    start_info.arg = arg;

    void  *stack = 0;
    size_t stacksize = (attr && attr->stacksize) ? attr->stacksize : 0u;

    if (attr && attr->stackaddr) {
        /* Caller-provided stack: both addr and size required */
        if (stacksize < PTHREAD_STACK_MIN || (stacksize & 0xfu) != 0)
            return EINVAL;
        stack = attr->stackaddr;
    } else if (stacksize != 0 && (stacksize < PTHREAD_STACK_MIN || (stacksize & 0xfu) != 0)) {
        return EINVAL;
    }

    uint32_t options = THREAD_CREATE_OPT_USER | THREAD_CREATE_OPT_PACKED_START;
    if (attr && attr->detachstate == PTHREAD_CREATE_DETACHED)
        options |= THREAD_CREATE_OPT_DETACHED;

    int policy = SCHED_OTHER;
    int posix_prio = 0;
    if (attr && attr->inheritsched == PTHREAD_EXPLICIT_SCHED) {
        policy = attr->schedpolicy;
        posix_prio = attr->schedparam.sched_priority;
    } else {
        struct sched_param cur_param = { 0 };
        pthread_getschedparam(pthread_self(), &policy, &cur_param);
        posix_prio = cur_param.sched_priority;
    }

    options |= ((uint32_t)policy << THREAD_CREATE_OPT_SCHED_SHIFT) & THREAD_CREATE_OPT_SCHED_MASK;

    uint32_t internal_prio = 31u - (uint32_t)posix_prio;

    start_info.start_routine = start_routine;
    start_info.arg = arg;

    return posix_ret(syscall7(SYSCALL_PTHREAD_CREATE,
                   (uint32_t)thread,
                   (uint32_t)stack,
                   (uint32_t)stacksize,
                   (uint32_t)__pthread_trampoline,
                   (uint32_t)&start_info,
                   internal_prio,
                   options));
}

int pthread_join(pthread_t thread, void **value_ptr)
{
    return posix_ret(syscall2(SYSCALL_PTHREAD_JOIN, (uint32_t)thread._opaque, (uint32_t)value_ptr));
}

int pthread_detach(pthread_t thread)
{
    return posix_ret(syscall1(SYSCALL_PTHREAD_DETACH, (uint32_t)thread._opaque));
}

void pthread_exit(void *value_ptr)
{
    syscall1(SYSCALL_PTHREAD_EXIT, (uint32_t)value_ptr);
    __builtin_unreachable();
}

pthread_t pthread_self(void)
{
    return (pthread_t){ ._opaque = syscall1(SYSCALL_PTHREAD_SELF, 0) };
}

int pthread_equal(pthread_t t1, pthread_t t2)
{
    return t1._opaque == t2._opaque;
}

int pthread_attr_init(pthread_attr_t *attr)
{
    if (!attr)
        return EINVAL;
    for (size_t i = 0; i < sizeof(*attr); i++)
        ((unsigned char *)attr)[i] = 0;
    attr->detachstate = PTHREAD_CREATE_JOINABLE;
    attr->stacksize = 0;
    attr->schedpolicy = SCHED_OTHER;
    attr->inheritsched = PTHREAD_INHERIT_SCHED;
    attr->schedparam.sched_priority = 0;
    return 0;
}

int pthread_attr_destroy(pthread_attr_t *attr)
{
    (void)attr;
    return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate)
{
    if (!attr || (detachstate != PTHREAD_CREATE_JOINABLE && detachstate != PTHREAD_CREATE_DETACHED))
        return EINVAL;
    attr->detachstate = detachstate;
    return 0;
}

int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate)
{
    if (!attr || !detachstate)
        return EINVAL;
    *detachstate = attr->detachstate;
    return 0;
}

int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize)
{
    if (!attr)
        return EINVAL;
    if (stacksize < PTHREAD_STACK_MIN || (stacksize & 0xfu) != 0)
        return EINVAL;
    attr->stacksize = stacksize;
    return 0;
}

int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize)
{
    if (!attr || !stacksize)
        return EINVAL;
    *stacksize = attr->stacksize;
    return 0;
}

int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stackaddr)
{
    if (!attr)
        return EINVAL;
    attr->stackaddr = stackaddr;
    return 0;
}

int pthread_attr_getstackaddr(const pthread_attr_t *attr, void **stackaddr)
{
    if (!attr || !stackaddr)
        return EINVAL;
    *stackaddr = attr->stackaddr;
    return 0;
}

/*--------------------------------------------------------------------------
 * Scheduling policy/parameter attributes (user-space only)
 *------------------------------------------------------------------------*/

int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy)
{
    if (!attr)
        return EINVAL;
    if (policy != SCHED_OTHER && policy != SCHED_FIFO && policy != SCHED_RR)
        return EINVAL;
    attr->schedpolicy = policy;
    return 0;
}

int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy)
{
    if (!attr || !policy)
        return EINVAL;
    *policy = attr->schedpolicy;
    return 0;
}

int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param)
{
    if (!attr || !param)
        return EINVAL;
    if (param->sched_priority < 0 || param->sched_priority > 31)
        return EINVAL;
    attr->schedparam = *param;
    return 0;
}

int pthread_attr_getschedparam(const pthread_attr_t *attr, struct sched_param *param)
{
    if (!attr || !param)
        return EINVAL;
    *param = attr->schedparam;
    return 0;
}

int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched)
{
    if (!attr)
        return EINVAL;
    if (inheritsched != PTHREAD_INHERIT_SCHED && inheritsched != PTHREAD_EXPLICIT_SCHED)
        return EINVAL;
    attr->inheritsched = inheritsched;
    return 0;
}

int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched)
{
    if (!attr || !inheritsched)
        return EINVAL;
    *inheritsched = attr->inheritsched;
    return 0;
}

/*--------------------------------------------------------------------------
 * Runtime scheduling parameter change (syscall-backed)
 *------------------------------------------------------------------------*/

int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param)
{
    if (!param)
        return EINVAL;
    return posix_ret(syscall3(SYSCALL_SCHED_SETPARAM,
                              (uint32_t)thread._opaque,
                              (uint32_t)policy,
                              (uint32_t)param->sched_priority));
}

int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param)
{
    if (!policy || !param)
        return EINVAL;
    uint32_t pol = 0, pri = 0;
    int rc = posix_ret(syscall3(SYSCALL_SCHED_GETPARAM,
                                (uint32_t)thread._opaque,
                                (uint32_t)&pol,
                                (uint32_t)&pri));
    if (rc == 0) {
        *policy = (int)pol;
        param->sched_priority = (int)pri;
    }
    return rc;
}

/*--------------------------------------------------------------------------
 * Mutex synchronization
 *------------------------------------------------------------------------*/

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr)
{
    return posix_ret(syscall2(SYSCALL_MUTEX_INIT, (uint32_t)mutex, (uint32_t)attr));
}

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    return posix_ret(syscall1(SYSCALL_MUTEX_DESTROY, (uint32_t)mutex));
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    return posix_ret(syscall1(SYSCALL_MUTEX_LOCK, (uint32_t)mutex));
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    return posix_ret(syscall1(SYSCALL_MUTEX_TRYLOCK, (uint32_t)mutex));
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    return posix_ret(syscall1(SYSCALL_MUTEX_UNLOCK, (uint32_t)mutex));
}
