# ThreadV API

Covers thread control, syscall processing, context switching, and memory isolation. 

---

## Conventions

| Prefix | Mode | Meaning | Example |
|--------|------|---------|---------|
| **pthread_ / sched_** | U-mode | POSIX user API; enters kernel via ecall | pthread_create, pthread_join, sched_yield |
| **kthread_** | K-mode | Kernel public API (non-POSIX), callable in kernel only | kthread_create, kthread_yield |
| **sys_** | K-mode | Internal runtime/services (not public API) | sys_exception_init, sys_trap_leave |

**Custom non-POSIX U->K interface:** reserved at syscall-ID level (`SYSCALL_*`); no separate user C API prefix.

**POSIX alignment:** pthread_* follows IEEE 1003.1 (PSE51). Deviations and optional items noted in the API tables.

---

## API Reference

### U-mode (POSIX-aligned)

- [Thread Lifecycle (pthread)](api/pthread.md) -- create, join, detach, exit, self, equal, setschedparam, getschedparam
- [Thread Attributes (pthread_attr)](api/pthread_attr.md) -- init, destroy, detach state, stack size, scheduling policy/params/inheritance
- [Mutex (pthread_mutex)](api/pthread_mutex.md) -- init, destroy, lock, trylock, unlock
- [Scheduling (sched)](api/sched.md) -- sched_yield, sched_get_priority_max/min, scheduling policy constants
- [Console Output (stdio)](api/stdio.md) -- putchar, puts, printf
- [Process Control (unistd)](api/unistd.md) -- _exit
- [Error Codes (errno)](api/errno.md) -- POSIX error constants

### K-mode (non-POSIX)

- [Kernel Threads (kthread)](api/kthread.md) -- create, terminate, suspend, resume, yield, sleep, current, exists
- [Kernel Mutex (kmutex)](api/kmutex.md) -- init, destroy, trylock, unlock
- [Kernel Config (kconfig)](api/kconfig.md) -- kconfig_interrupt_vector, kconfig_exception_vector
- Bootstrap/kernel console: kprintf, kputs

---

## Out of Scope

- Full synchronization set (condvar, semaphores, rwlock, timed waits)
- IPC
- U-mode timers and sleep (`nanosleep`, `usleep`, `clock_gettime`)
- Interrupt handling
- Object creation in user space
- `kthread_join`
- `pthread_cancel`, `pthread_once`

---

## POSIX Issue 8 Compliance Snapshot

User API is a constrained subset of POSIX threads and scheduler interfaces.

| API | Status | Notes |
|-----|--------|-------|
| `pthread_create` | Partial | Supports start routine + arg, all attr fields, scheduling policy/params, caller-provided stack via `pthread_attr_setstackaddr`. No cancellation. |
| `pthread_join` | Partial | Handles `ESRCH`, `EDEADLK`, `EINVAL`. Single joiner per target. No cancellation cleanup. |
| `pthread_detach` | Implemented | One-way detach; repeated detach and invalid target return errors. |
| `pthread_exit` | Partial | Wakes joiner, stores exit value; detached threads reclaimed on exit. No cleanup handlers. |
| `pthread_self` | Implemented | Returns current thread handle via syscall. |
| `pthread_equal` | Implemented | Direct handle comparison (POSIX-complete). |
| `sched_yield` | Implemented | Syscall-backed voluntary yield with queue rotation. |
| `sched_get_priority_max/min` | Implemented | Returns 31/0 for SCHED_OTHER, SCHED_FIFO, SCHED_RR. User-space only. |
| `pthread_attr_init/destroy` | Implemented | Initializes all fields to defaults; destroy is no-op. |
| `pthread_attr_set/getdetachstate` | Implemented | Joinable vs detached with validation. |
| `pthread_attr_set/getstacksize` | Implemented | Enforces `PTHREAD_STACK_MIN` (256) and 16-byte alignment. |
| `pthread_attr_set/getschedpolicy` | Implemented | SCHED_OTHER, SCHED_FIFO, SCHED_RR. |
| `pthread_attr_set/getschedparam` | Implemented | Priority range 0--31 (POSIX convention). |
| `pthread_attr_set/getinheritsched` | Implemented | PTHREAD_INHERIT_SCHED, PTHREAD_EXPLICIT_SCHED. |
| `pthread_attr_set/getstackaddr` | Implemented | Caller-provided stack base; requires `setstacksize` with valid size. |
| `pthread_setschedparam` | Implemented | Syscall-backed runtime policy/priority change. |
| `pthread_getschedparam` | Implemented | Syscall-backed; returns POSIX priority. |
| `pthread_mutex_init` | Implemented | Basic normal mutex. Supports `PTHREAD_MUTEX_INITIALIZER` with lazy init. No recursive/errorcheck types. |
| `pthread_mutex_destroy` | Implemented | Syscall-backed. |
| `pthread_mutex_lock` | Implemented | Blocking syscall; waiter queue with scheduler integration. |
| `pthread_mutex_trylock` | Implemented | Non-blocking acquire. |
| `pthread_mutex_unlock` | Implemented | Wakes one waiter on release. |
| `putchar` | Implemented | Inline; single-char syscall to console. |
| `puts` | Implemented | String + newline; per-char syscall. |
| `printf` | Partial | Standard formats (%c, %s, %d, %u, %o, %x, %%, l/ll). Non-standard `%K` for ANSI color palette. |
| `_exit` | Implemented | Terminates program; status forwarded to kernel. No cleanup. |
| Error constants (`errno.h`) | Implemented | EPERM, ESRCH, EAGAIN, EBUSY, EINVAL, EDEADLK, ENOSYS. Returned directly; no global `errno` variable. |

Compliance notes:
- `pthread_t` and `kthread_t` are struct wrappers with `uint32_t _opaque` (1-based TCB pool index; 0 = invalid); not fully opaque IDs with generation tracking.
- Full POSIX cancellation, affinity, robust synchronization, cleanup handlers are not implemented.
- Mutex only supports normal type (no recursive, errorcheck, or robust attributes).
- Error coverage follows core POSIX paths but is not exhaustive across the complete surface.
- stdio: `printf` has non-standard `%K` extension; no `fprintf`, `snprintf`, etc.
- unistd: `_exit` only; no `exit`, `write`, `close`, or other process/IO APIs.
- errno: API returns error codes directly; no `errno` global per PSE51-style design.
- TLS: `__thread` is supported for pthreads (local-exec model); `tp` is set per thread; use `-ftls-model=local-exec`.
