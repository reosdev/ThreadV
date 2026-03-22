# Process Control (unistd)

> Header: `<unistd.h>` | Mode: U-mode | Minimal POSIX subset

Process termination for user-mode code.

---

## _exit

```c
void _exit(int status) __attribute__((noreturn));
```

Terminate the program immediately. The status code is forwarded to
the kernel, which halts the system in a deterministic manner.

**Parameters**

- `status` -- exit status code. `0` conventionally indicates success.

**Return value**

- Does not return.

**Notes**

- Enters the kernel and performs a hard stop; no thread cleanup or resource reclamation is performed.
- Full POSIX `write(fd, buf, len)` and `close()` are outside this profile.
