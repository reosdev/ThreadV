# Error Codes (errno)

> Header: `<errno.h>` | Location: `threadv/sys/inc/` | POSIX-aligned

Named error constants returned by ThreadV API functions.
Shared by kernel and user code. The U-mode API follows the POSIX
convention of returning error codes as positive integers (not via a
global `errno` variable).

---

## Constants

| Name | Value | Meaning |
|------|-------|---------|
| `EPERM` | 1 | Operation not permitted (e.g. unlocking a mutex the caller does not own) |
| `ESRCH` | 3 | No such thread (invalid or deleted thread handle) |
| `EAGAIN` | 11 | Resource temporarily unavailable (no free thread or mutex slot) |
| `EBUSY` | 16 | Resource busy (e.g. destroying a locked mutex, or re-initializing an active mutex) |
| `EINVAL` | 22 | Invalid argument (NULL pointer, out-of-range value, misaligned stack size) |
| `EDEADLK` | 35 | Deadlock avoided (self-join or re-locking own mutex) |
| `ENOSYS` | 38 | Syscall not implemented (unknown syscall number) |

---

## Usage

ThreadV user-space functions return error codes directly:

```c
int rc = pthread_create(&tid, NULL, worker, NULL);
if (rc == EAGAIN) {
    /* handle: no free thread slots */
}
```

There is no global `errno` variable; each function returns the error
code as its return value (or zero on success).

---

## Notes

- Values match the POSIX/Linux definitions for the corresponding symbolic names.
- Kernel-internal code uses the same numeric values but with negative sign (`-EINVAL`, `-ESRCH`, etc.); the user-space layer converts them to positive before returning.
