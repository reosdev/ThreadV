# Kernel Threads (kthread)

> Header: `kthread.h` | Mode: K-mode | Non-POSIX

Thread management API for kernel-mode code. These functions operate
directly in kernel mode without syscall overhead and are not accessible
from user mode.

---

## Thread Lifecycle

A kthread exists in one of the following states after creation:

| State | In queue | TCB | Transition out |
|-------|----------|-----|----------------|
| **Running / Ready** | yes (ready queue) | allocated | yield, suspend, sleep, or delete |
| **Suspended** | no | preserved | `kthread_resume` (explicit) |
| **Sleeping** | no (sleep queue) | preserved | timer expiry (automatic) or `kthread_resume` (early cancel) |
| **Terminated** | no | freed | must re-create via `kthread_create` |

**Yield** (`kthread_yield`) -- the thread is rotated to the tail of its
priority queue and remains runnable.  Execution resumes automatically
when the scheduler picks it again (no explicit resume needed).

**Suspend** (`kthread_suspend`) -- the thread is removed from the ready
queue but its TCB and context are preserved.  It stays dormant until an
explicit `kthread_resume` re-enqueues it.

**Sleep** (`kthread_sleep`) -- the thread is removed from the ready queue
and placed on the sleep queue for a bounded number of timer ticks.  The
timer interrupt automatically re-enqueues it when the deadline expires.
`kthread_resume` cancels the sleep early.

**Terminate** (`kthread_terminate`) -- the thread is removed from the ready
queue and its TCB slot is released.  To run the same function again, a
new `kthread_create` is required.

A thread created with `KTHREAD_OPT_SUSPENDED` starts in the Suspended
state.  If a kthread's entry function returns, the implicit return
handler reinitializes the thread state (entry point, arg, stack)
and suspends the thread.  A subsequent `kthread_resume` re-executes
the entry function from the beginning with the original arg.

---

## kthread_create

```c
int kthread_create(kthread_t *thread, void *stack, uint32_t stack_size,
                   kthread_entry_t entry, uint32_t arg, uint32_t priority,
                   uint32_t options);
```

Create a new thread. By default the thread is placed on the ready queue
immediately; use `KTHREAD_OPT_SUSPENDED` to create it in dormant state.

**Parameters**

- `thread` -- on success, receives the opaque thread handle.
- `stack` -- base of caller-provided stack, or `NULL` to use the kernel stack pool.
- `stack_size` -- size of the provided stack in bytes (ignored when `stack` is `NULL`).
- `entry` -- thread entry function (`void (*)(uint32_t)`).
- `arg` -- argument passed to `entry`.
- `priority` -- scheduling priority (0 = highest, up to 31).
- `options` -- bitwise OR of option flags (see below).

**Options**

| Flag | Value | Meaning |
|------|-------|---------|
| `KTHREAD_OPT_KERNEL` | 0 | Kernel-mode thread (default) |
| `KTHREAD_OPT_USER` | 1 | User-mode thread (runs in user privilege) |
| `KTHREAD_OPT_DETACHED` | 2 | Created as detached (not joinable) |
| `KTHREAD_OPT_PACKED_START` | 4 | `arg` points to a `thread_start_pack_t` copied onto the new stack |
| `KTHREAD_OPT_SUSPENDED` | 8 | Created in dormant state (not enqueued); requires explicit `kthread_resume` |

**Return value**

- `0` on success.
- Negative error code on failure.

**Errors**

- `-EINVAL` -- `thread` or `entry` is `NULL`, or `priority >= 32`.
- `-EAGAIN` -- no free thread slot.

**Notes**

- Scheduler class is set automatically: `KTHREAD_OPT_USER` selects the user scheduling class; otherwise the kernel class is used.
- Unless `KTHREAD_OPT_SUSPENDED` is set, the thread is placed on the ready queue immediately and will be scheduled when its class and priority wins the scheduler pick.
- Stack is aligned down to 16 bytes internally.
- K-mode threads have an implicit return handler installed.  If the
  entry function returns, the handler reinitializes the thread state
  (entry point, arg, stack top from the original creation parameters)
  and suspends the thread.  A subsequent `kthread_resume` re-executes
  the entry function from the beginning with the original arg.  To
  reclaim the TCB slot instead of restarting, use `kthread_terminate`.

---

## kthread_terminate

```c
int kthread_terminate(kthread_t thread);
```

Remove a thread from the ready queue and release its thread slot.

**Parameters**

- `thread` -- handle of the thread to delete.

**Return value**

- `0` on success.  Does not return if deleting the current thread.

**Errors**

- `-ESRCH` -- `thread` does not refer to a valid, in-use thread.

**Notes**

- No deep reclamation (stack, objects) is performed; the thread slot is
  simply marked free.
- **Self-delete** (`kthread_terminate(kthread_current())`) is safe: the
  thread slot is freed and an immediate context switch to the next
  runnable thread is performed.  The call does not return.
- Deleting a suspended thread (not currently running) is also safe:
  dequeue is a no-op and the thread slot is freed immediately.

---

## kthread_suspend

```c
int kthread_suspend(kthread_t thread);
```

Remove a thread from the ready queue without releasing its thread slot.

**Self-suspend**: when `thread == kthread_current()`, the thread is
removed from the ready queue and control is passed to the dispatcher,
which selects the next runnable kthread or pthread. The function
returns only after a future `kthread_resume` re-enqueues the thread
and the dispatcher switches back to it.

**Parameters**

- `thread` -- handle of the thread to suspend.

**Return value**

- `0` on success (after resume, in the self-suspend case).

**Errors**

- `-ESRCH` -- invalid thread handle.

**Notes**

- Self-suspend performs an immediate context switch, passing control to
  the dispatcher.  The thread state is preserved; `kthread_resume`
  reactivates the thread at the instruction following the suspend call.
- Suspending another thread only dequeues it; it does not forcibly stop
  execution if that thread is currently running on a different hart.

---

## kthread_resume

```c
int kthread_resume(kthread_t thread);
```

Re-enqueue a previously suspended thread onto the ready queue.

**Parameters**

- `thread` -- handle of the thread to resume.

**Return value**

- `0` on success.

**Errors**

- `-ESRCH` -- invalid thread handle.
- `-EAGAIN` -- ready queue is full.

**Notes**

- **Preemptive**: if the resumed thread has higher priority than the
  caller and the caller is in thread context (not interrupt handler),
  the caller is preempted immediately.  The caller resumes when the
  scheduler picks it again.
- If called from interrupt context, preemption is deferred to the
  interrupt return path (automatic, no action needed by the caller).
- If the thread's entry function has returned (the return handler has
  already reinitialized the thread state), resuming re-executes the
  entry function from the beginning with the original arg and a fresh
  stack.  No special handling is needed by the caller.
- Resuming an already-queued thread is a no-op (returns `0`).

---

## kthread_current

```c
kthread_t kthread_current(void);
```

Return the handle of the currently executing thread.

**Parameters**

- None.

**Return value**

- The `kthread_t` handle of the running thread.

---

## kthread_exists

```c
int kthread_exists(kthread_t thread);
```

Check whether a thread handle refers to a valid, in-use thread slot.

**Parameters**

- `thread` -- handle to validate.

**Return value**

- `1` if the handle is valid and the slot is in use.
- `0` otherwise.

**Notes**

- O(1) validation via handle resolution and in_use check.

---

## kthread_yield

```c
void kthread_yield(void);
```

Voluntarily relinquish the processor. The current thread is rotated to
the tail of its priority queue.

**Parameters**

- None.

**Return value**

- None.

**Notes**

- The current thread is moved from the head to the tail of its
  class+priority queue.  The scheduler then re-evaluates the
  highest-priority runnable thread.
- If another runnable thread wins after rotation (including a
  same-priority peer now at the head), an immediate context switch is
  performed.  The function returns only after the dispatcher switches
  back to this thread.
- If the current thread is the only one at its priority level (no peer
  to rotate with) or no equal-or-higher priority thread exists, the
  call returns immediately without a context switch.
- Yield never surrenders the CPU to a lower-priority thread; priority
  queues are independent.

---

## kthread_sleep

```c
int kthread_sleep(uint32_t ticks);
```

Suspend the calling thread for the specified number of timer ticks.
The thread is removed from the ready queue and placed on an internal
sleep queue.  The timer interrupt automatically re-enqueues the thread
after the deadline expires.

**Parameters**

- `ticks` -- number of timer ticks to sleep.  If `0`, equivalent to
  `kthread_yield`.

**Return value**

- `0` on success (after the sleep period completes).

**Errors**

- `-ESRCH` -- no current thread context.

**Notes**

- Voluntary timed suspension: the thread gives up the CPU for a
  bounded duration and is automatically woken by the timer interrupt.
- `kthread_resume` on a sleeping thread cancels the remaining sleep
  and re-enqueues the thread immediately.
- Tick arithmetic is wrap-safe (signed comparison).
- The sleep granularity depends on the platform timer tick interval.

---

## Types

```c
typedef struct kthread {
    uint32_t _opaque;
} kthread_t;
typedef void (*kthread_entry_t)(uint32_t arg);
```

`kthread_t` is an opaque handle (struct with 1-based TCB pool index in `_opaque`; 0 denotes invalid). Do not dereference or interpret its value.

---

## Error convention

K-mode functions return negative error codes (`-EINVAL`, `-ESRCH`, `-EAGAIN`)
rather than positive values. This differs from the U-mode POSIX convention
where the user-space wrapper converts to positive.

