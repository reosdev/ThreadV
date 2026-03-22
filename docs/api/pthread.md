# Thread Lifecycle (pthread)

> Header: `<pthread.h>` | Mode: U-mode | POSIX-aligned

Thread creation, termination, join/detach, and identification.
All functions enter the kernel via syscall.

---

## pthread_create

```c
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);
```

Create a new user-mode thread. The thread begins execution by calling
`start_routine(arg)`. When `start_routine` returns, the runtime
implicitly calls `pthread_exit` with the return value.

**Parameters**

- `thread` -- on success, receives the new thread handle.
- `attr` -- thread attributes (stack size, detach state, scheduling policy, priority). Pass `NULL` for defaults (joinable, 2048-byte stack, SCHED_OTHER, lowest priority, inherit from creator).
- `start_routine` -- entry function; must not be `NULL`.
- `arg` -- opaque argument forwarded to `start_routine`.

**Return value**

- `0` on success.
- Error code (positive) on failure.

**Errors**

- `EINVAL` -- `thread` or `start_routine` is `NULL`, stack size is below `PTHREAD_STACK_MIN` (256), or stack size is not 16-byte aligned.
- `EAGAIN` -- no free thread slot available.

**Notes**

- Stack memory is allocated from the kernel pool; caller-provided stacks are not supported in user mode.
- The scheduling policy and priority are determined by the attribute object:
  - If `inheritsched` is `PTHREAD_INHERIT_SCHED` (default), the new thread inherits the creator's policy and priority.
  - If `inheritsched` is `PTHREAD_EXPLICIT_SCHED`, the policy and priority from the attribute object are used.
- Default POSIX priority is 0 (lowest). Use `pthread_attr_setschedparam` to set a higher priority.
- Returning from `start_routine` implicitly calls `pthread_exit` with the return value.
- The new thread is immediately placed on the ready queue.

---

## pthread_join

```c
int pthread_join(pthread_t thread, void **value_ptr);
```

Block the calling thread until `thread` terminates. If `thread` has
already exited, the call returns immediately and reclaims the target's resources.

**Parameters**

- `thread` -- handle of the thread to wait for.
- `value_ptr` -- if non-`NULL`, the exit value passed to `pthread_exit` is stored at `*value_ptr`.

**Return value**

- `0` on success.
- Error code (positive) on failure.

**Errors**

- `ESRCH` -- `thread` does not refer to a valid, in-use thread.
- `EDEADLK` -- the caller attempted to join itself.
- `EINVAL` -- `thread` is not joinable (already detached), or another thread is already waiting on the same target.

**Notes**

- Only one thread may join a given target at a time.
- After a successful join, the target's resources are released; the handle becomes invalid.

---

## pthread_detach

```c
int pthread_detach(pthread_t thread);
```

Mark a joinable thread as detached. A detached thread's resources are
automatically reclaimed when it exits; it cannot be joined.

**Parameters**

- `thread` -- handle of the thread to detach.

**Return value**

- `0` on success.
- Error code (positive) on failure.

**Errors**

- `ESRCH` -- `thread` does not refer to a valid, in-use thread.
- `EINVAL` -- `thread` is already detached, or a joiner is already waiting on it.

**Notes**

- If the target has already exited at the time of the call, its resources are reclaimed immediately.

---

## pthread_exit

```c
void pthread_exit(void *value_ptr) __attribute__((noreturn));
```

Terminate the calling thread. If a joiner is blocked on this thread, it
is unblocked and receives `value_ptr` as the exit value.

**Parameters**

- `value_ptr` -- exit value; available to a joining thread via `pthread_join`.

**Return value**

- Does not return.

**Notes**

- If the thread is joinable and no joiner is present, the thread is blocked (not deleted) until joined or detached.
- If the thread is detached, its resources are reclaimed immediately.
- Implicitly called when a thread's `start_routine` returns.

---

## pthread_self

```c
pthread_t pthread_self(void);
```

Return the handle of the calling thread.

**Parameters**

- None.

**Return value**

- The `pthread_t` handle of the current thread.

**Notes**

- Implemented as a syscall; returns the handle of the calling thread.

---

## pthread_equal

```c
int pthread_equal(pthread_t t1, pthread_t t2);
```

Compare two thread handles for equality.

**Parameters**

- `t1`, `t2` -- thread handles to compare.

**Return value**

- Non-zero if `t1` and `t2` refer to the same thread.
- `0` otherwise.

**Notes**

- Pure user-space comparison; no syscall involved.

---

## pthread_setschedparam

```c
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param);
```

Set the scheduling policy and parameters of a thread at runtime.

**Parameters**

- `thread` -- handle of the target thread.
- `policy` -- `SCHED_OTHER`, `SCHED_FIFO`, or `SCHED_RR`.
- `param` -- scheduling parameters. `sched_priority` must be in range 0--31 (POSIX convention).

**Return value**

- `0` on success.
- Error code (positive) on failure.

**Errors**

- `ESRCH` -- `thread` does not refer to a valid, in-use thread.
- `EINVAL` -- `param` is `NULL`, `policy` is not recognized, or priority is out of range.

**Notes**

- This is a syscall-backed operation (enters the kernel).
- If the priority changes and the thread is queued, it is re-enqueued at the new priority.
- Changing policy from `SCHED_FIFO` to `SCHED_RR` gives the thread a fresh time quantum.

---

## pthread_getschedparam

```c
int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param);
```

Get the scheduling policy and parameters of a thread.

**Parameters**

- `thread` -- handle of the target thread.
- `policy` -- on success, receives the current scheduling policy.
- `param` -- on success, receives the scheduling parameters (POSIX priority convention).

**Return value**

- `0` on success.
- Error code (positive) on failure.

**Errors**

- `ESRCH` -- `thread` does not refer to a valid, in-use thread.
- `EINVAL` -- `policy` or `param` is `NULL`.

**Notes**

- This is a syscall-backed operation (enters the kernel).
- The returned priority is in POSIX convention (0 = lowest, 31 = highest).

---

## Types

```c
typedef struct pthread {
    uint32_t _opaque;
} pthread_t;
```

`pthread_t` is an opaque handle; `_opaque` holds the 1-based TCB pool index (0 = invalid).
