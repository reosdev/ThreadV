# Kernel Mutex (kmutex)

> Header: `kthread.h` | Mode: K-mode | Non-POSIX

Non-blocking mutual exclusion for kernel-mode code. The kernel never
blocks, so only `trylock` is provided (no blocking `lock`).
K-mode and U-mode mutexes share the same underlying pool, enabling
K-to-U synchronization handoff.

---

## kmutex_init

```c
int kmutex_init(kmutex_t *m);
```

Initialize a kernel mutex, allocating a slot from the shared mutex pool.

**Parameters**

- `m` -- pointer to the mutex object. Must be zero-initialized before calling.

**Return value**

- `0` on success.

**Errors**

- `-EINVAL` -- `m` is `NULL`.
- `-EBUSY` -- the mutex object is already initialized (non-zero handle).
- `-EAGAIN` -- no free slot in the mutex pool.

---

## kmutex_destroy

```c
int kmutex_destroy(kmutex_t *m);
```

Destroy a kernel mutex and return its pool slot.

**Parameters**

- `m` -- pointer to the mutex to destroy.

**Return value**

- `0` on success.

**Errors**

- `-EINVAL` -- `m` is `NULL` or the handle is not valid.
- `-EBUSY` -- the mutex is currently locked or has waiting threads.

---

## kmutex_trylock

```c
int kmutex_trylock(kmutex_t *m);
```

Attempt to acquire the mutex without blocking.

**Parameters**

- `m` -- pointer to the mutex.

**Return value**

- `0` on success (mutex acquired).

**Errors**

- `-EINVAL` -- `m` is `NULL` or the handle is not valid.
- `-ESRCH` -- no current thread context.
- `-EDEADLK` -- the calling thread already owns the mutex.
- `-EBUSY` -- the mutex is held by another thread.

**Notes**

- This is the only lock-acquisition path available in K-mode. The kernel design forbids blocking in kernel threads to avoid priority inversion and simplify scheduling.

---

## kmutex_unlock

```c
int kmutex_unlock(kmutex_t *m);
```

Release the mutex. After releasing ownership, the runtime wakes one
blocked U-mode waiter (if any), enabling K-to-U handoff.

**Parameters**

- `m` -- pointer to the mutex to unlock.

**Return value**

- `0` on success.

**Errors**

- `-EINVAL` -- `m` is `NULL` or the handle is not valid.
- `-ESRCH` -- no current thread context.
- `-EPERM` -- the calling thread does not own the mutex.

**Notes**

- On unlock, if a U-mode thread is blocked on `pthread_mutex_lock` for the same mutex object, it is unblocked and granted ownership atomically.
- Wake policy: single-waiter, FIFO order.

---

## Types

```c
typedef struct kmutex {
    uint32_t _opaque;
} kmutex_t;
```

`kmutex_t` must be zero-initialized before calling `kmutex_init`.
The internal handle references the same pool as `pthread_mutex_t`,
enabling cross-privilege synchronization.

---

## K-to-U synchronization pattern

```
K-mode thread                      U-mode thread
--------------                     --------------
kmutex_trylock(&m)  --> acquired
  ... critical section ...
kmutex_unlock(&m)   --> releases
  --> wakes blocked U-mode waiter
                                   pthread_mutex_lock(&pm) returns
                                     ... critical section ...
```
