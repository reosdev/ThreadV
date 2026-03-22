# Mutex (pthread_mutex)

> Header: `<pthread.h>` | Mode: U-mode | POSIX-aligned (minimal subset)

Mutual exclusion locks for user-mode threads.
All operations enter the kernel via syscall. U-mode and K-mode mutex APIs
share the same underlying pool, enabling K-to-U synchronization handoff.

---

## PTHREAD_MUTEX_INITIALIZER

```c
#define PTHREAD_MUTEX_INITIALIZER  {{0}}
```

Static initializer for default mutex attributes. A mutex declared with this
initializer behaves as if `pthread_mutex_init` was called with default
attributes. No explicit init is required; the mutex is lazily initialized on
first use (lock, trylock, or unlock). Unlocking an uninitialized mutex
(never locked) returns `EINVAL`.

---

## pthread_mutex_init

```c
int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
```

Initialize a mutex object, allocating a slot from the kernel mutex pool.

**Parameters**

- `mutex` -- pointer to the mutex object to initialize. Must be zero-initialized before calling.
- `attr` -- mutex attributes. Currently ignored; pass `NULL`.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `mutex` is `NULL`.
- `EAGAIN` -- no free mutex slot.

**Notes**

- Init is idempotent: if the mutex is already initialized (non-zero handle),
  the call returns 0 without allocating a new slot.

---

## pthread_mutex_destroy

```c
int pthread_mutex_destroy(pthread_mutex_t *mutex);
```

Destroy a mutex object and return its pool slot.

**Parameters**

- `mutex` -- pointer to the mutex to destroy.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `mutex` is `NULL` or the handle is not valid.
- `EBUSY` -- the mutex is currently locked or has waiting threads.

---

## pthread_mutex_lock

```c
int pthread_mutex_lock(pthread_mutex_t *mutex);
```

Acquire the mutex. If the mutex is currently held by another thread,
the caller is blocked until the mutex becomes available.

**Parameters**

- `mutex` -- pointer to the mutex to lock.

**Return value**

- `0` on success (mutex acquired).

**Errors**

- `EINVAL` -- `mutex` is `NULL` or the handle is not valid.
- `ESRCH` -- calling thread context is invalid.
- `EDEADLK` -- the calling thread already owns the mutex.
- `EAGAIN` -- waiter queue is full.

**Notes**

- Blocking `lock` is only available on the U-mode syscall path. K-mode code must use `kmutex_trylock` instead.
- Waiter wake order is FIFO; no priority inheritance or fairness attributes are implemented.
- On unlock, the first waiter is woken and granted ownership atomically.

---

## pthread_mutex_trylock

```c
int pthread_mutex_trylock(pthread_mutex_t *mutex);
```

Attempt to acquire the mutex without blocking.

**Parameters**

- `mutex` -- pointer to the mutex.

**Return value**

- `0` on success (mutex acquired).

**Errors**

- `EINVAL` -- `mutex` is `NULL` or the handle is not valid.
- `ESRCH` -- calling thread context is invalid.
- `EDEADLK` -- the calling thread already owns the mutex.
- `EBUSY` -- the mutex is held by another thread.

---

## pthread_mutex_unlock

```c
int pthread_mutex_unlock(pthread_mutex_t *mutex);
```

Release the mutex. If threads are blocked waiting on this mutex, the
first waiter is woken and granted ownership.

**Parameters**

- `mutex` -- pointer to the mutex to unlock.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `mutex` is `NULL` or the handle is not valid.
- `ESRCH` -- calling thread context is invalid.
- `EPERM` -- the calling thread does not own the mutex.

**Notes**

- Wake policy: single-waiter, FIFO order.
- No robust or process-shared attributes in this profile.

---

## Types

```c
typedef struct {
    uint32_t _opaque;
} pthread_mutex_t;

typedef struct {
    int _unused;
} pthread_mutexattr_t;
```

`pthread_mutex_t` must be zero-initialized before the first call to
`pthread_mutex_init`, or use `PTHREAD_MUTEX_INITIALIZER` for static
initialization.
