/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	pthread.h
* @brief  	ThreadV User Mode Thread API (POSIX-aligned)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  See docs/threadv-api.md. Syscall stubs via ecall. Include from
*           user-space code. POSIX-standard-facing: check compliance with care.
*/
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "sched.h"

typedef struct pthread {
    uint32_t _opaque;
} pthread_t;

/* Thread attributes */
typedef struct {
    size_t stacksize;
    void  *stackaddr;  /* NULL = kernel allocates; non-NULL = caller-provided base */
    int    detachstate;
    int    schedpolicy;
    int    inheritsched;
    struct sched_param schedparam;
} pthread_attr_t;

/* Minimal mutex object/attributes for prototype-stage POSIX sync subset. */
typedef struct {
    uint32_t _opaque;
} pthread_mutex_t;

typedef struct {
    int _unused;
} pthread_mutexattr_t;

#define PTHREAD_MUTEX_INITIALIZER  {{0}}

/* Detach state */
#define PTHREAD_CREATE_JOINABLE  0
#define PTHREAD_CREATE_DETACHED  1

/* Scheduling inheritance */
#define PTHREAD_INHERIT_SCHED   0
#define PTHREAD_EXPLICIT_SCHED  1

#define PTHREAD_STACK_MIN  256

/* Thread creation */
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);

/* Thread lifecycle */
int pthread_join(pthread_t thread, void **value_ptr);
int pthread_detach(pthread_t thread);
void pthread_exit(void *value_ptr) __attribute__((noreturn));

/* Thread identification */
pthread_t pthread_self(void);
int pthread_equal(pthread_t t1, pthread_t t2);

/* Attribute init/destroy */
int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate);
int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate);
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize);
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize);
int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stackaddr);
int pthread_attr_getstackaddr(const pthread_attr_t *attr, void **stackaddr);

/* Scheduling policy/parameter attributes */
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy);
int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy);
int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param);
int pthread_attr_getschedparam(const pthread_attr_t *attr, struct sched_param *param);
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched);
int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched);

/* Runtime scheduling parameter change (syscall-backed). */
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param);
int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param);

/* Mutex synchronization (minimal subset). */
int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_trylock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);
