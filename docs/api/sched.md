# Scheduling (sched)

> Header: `<sched.h>` | Mode: U-mode | POSIX-aligned

Scheduling control for user-mode threads. Includes voluntary yield,
priority range queries, and scheduling policy constants.

---

## Scheduling Policies

| Constant | Value | Description |
|----------|-------|-------------|
| `SCHED_OTHER` | 0 | Implementation-defined; aliases to `SCHED_RR` |
| `SCHED_FIFO` | 1 | First-in-first-out. No time slice; runs until block, yield, or preemption by higher priority |
| `SCHED_RR` | 2 | Round-robin. Same as FIFO plus a per-policy time quantum; on expiry the thread rotates to tail |

The default policy for new threads is `SCHED_OTHER` (inherited from the
creating thread unless `PTHREAD_EXPLICIT_SCHED` is set in the attributes).

---

## struct sched_param

```c
struct sched_param {
    int sched_priority;
};
```

Scheduling parameters structure. The only required member is
`sched_priority`, which holds the POSIX priority value (0 = lowest,
31 = highest).

---

## sched_yield

```c
int sched_yield(void);
```

Voluntarily relinquish the processor. The calling thread is moved to
the tail of its priority queue, allowing other threads at the same
priority level to run.

**Parameters**

- None.

**Return value**

- `0` on success.

**Notes**

- Enters the kernel to perform a voluntary reschedule.
- If the calling thread is the only runnable thread at its priority, it continues execution (no-op rotation).
- The scheduler re-evaluates the highest-priority runnable thread after the rotation; a higher-priority thread takes precedence regardless of yield.
- For `SCHED_RR` threads, the quantum is reset after the rotation.

---

## sched_get_priority_max

```c
int sched_get_priority_max(int policy);
```

Return the maximum priority value for the given scheduling policy.

**Parameters**

- `policy` -- one of `SCHED_OTHER`, `SCHED_FIFO`, `SCHED_RR`.

**Return value**

- `31` for all supported policies.
- `-1` if `policy` is not recognized.

---

## sched_get_priority_min

```c
int sched_get_priority_min(int policy);
```

Return the minimum priority value for the given scheduling policy.

**Parameters**

- `policy` -- one of `SCHED_OTHER`, `SCHED_FIFO`, `SCHED_RR`.

**Return value**

- `0` for all supported policies.
- `-1` if `policy` is not recognized.

**Notes**

- Both functions are resolved in user space (no syscall).
- The supported range is 0--31 (32 levels) for all policies.
