# Thread Attributes (pthread_attr)

> Header: `<pthread.h>` | Mode: U-mode | POSIX-aligned

Attribute objects control the properties of threads created with `pthread_create`.
Supported attributes: detach state, stack size, stack address (caller-provided),
scheduling policy, scheduling parameters, and scheduling inheritance.
All attribute functions run entirely in user space (no syscall).

---

## pthread_attr_init

```c
int pthread_attr_init(pthread_attr_t *attr);
```

Initialize a thread attribute object to its default values.

**Parameters**

- `attr` -- pointer to the attribute object to initialize.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL`.

**Defaults**

| Field | Default |
|-------|---------|
| `detachstate` | `PTHREAD_CREATE_JOINABLE` (0) |
| `stacksize` | 0 (kernel default) |
| `stackaddr` | NULL (kernel allocates) |
| `schedpolicy` | `SCHED_OTHER` (0) |
| `inheritsched` | `PTHREAD_INHERIT_SCHED` (0) |
| `schedparam.sched_priority` | 0 (lowest POSIX priority) |

---

## pthread_attr_destroy

```c
int pthread_attr_destroy(pthread_attr_t *attr);
```

Destroy a thread attribute object. Currently a no-op; provided for
POSIX API completeness.

**Parameters**

- `attr` -- pointer to the attribute object.

**Return value**

- `0` always.

---

## pthread_attr_setdetachstate

```c
int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate);
```

Set the detach-state attribute.

**Parameters**

- `attr` -- attribute object.
- `detachstate` -- `PTHREAD_CREATE_JOINABLE` (0) or `PTHREAD_CREATE_DETACHED` (1).

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL` or `detachstate` is not a recognized value.

---

## pthread_attr_getdetachstate

```c
int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate);
```

Retrieve the current detach-state attribute.

**Parameters**

- `attr` -- attribute object.
- `detachstate` -- on success, receives the detach-state value.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `detachstate` is `NULL`.

---

## pthread_attr_setstacksize

```c
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize);
```

Set the stack-size attribute for threads created with this object.

**Parameters**

- `attr` -- attribute object.
- `stacksize` -- desired stack size in bytes.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL`, `stacksize` is below `PTHREAD_STACK_MIN` (256 bytes), or `stacksize` is not 16-byte aligned.

---

## pthread_attr_getstacksize

```c
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize);
```

Retrieve the current stack-size attribute.

**Parameters**

- `attr` -- attribute object.
- `stacksize` -- on success, receives the stack size in bytes.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `stacksize` is `NULL`.

---

## pthread_attr_setstackaddr

```c
int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stackaddr);
```

Set the stack-address attribute. When non-NULL, the thread will use the
caller-provided memory region as its stack instead of kernel allocation.
You must also set `stacksize` via `pthread_attr_setstacksize`; both must
be valid before `pthread_create`.

**Parameters**

- `attr` -- attribute object.
- `stackaddr` -- base address of the stack (low address; stack grows down), or NULL for kernel allocation.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL`.

**Notes**

- The buffer must be at least `PTHREAD_STACK_MIN` bytes and 16-byte aligned in size.
- Caller is responsible for allocation and lifetime; the kernel does not free it.
- Deprecated in POSIX.1-2008 in favor of `pthread_attr_setstack`; provided for compatibility.

---

## pthread_attr_getstackaddr

```c
int pthread_attr_getstackaddr(const pthread_attr_t *attr, void **stackaddr);
```

Retrieve the stack-address attribute.

**Parameters**

- `attr` -- attribute object.
- `stackaddr` -- on success, receives the stack base address (or NULL).

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `stackaddr` is `NULL`.

---

## pthread_attr_setschedpolicy

```c
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy);
```

Set the scheduling policy attribute.

**Parameters**

- `attr` -- attribute object.
- `policy` -- `SCHED_OTHER` (0), `SCHED_FIFO` (1), or `SCHED_RR` (2).

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL` or `policy` is not a recognized value.

---

## pthread_attr_getschedpolicy

```c
int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy);
```

Retrieve the current scheduling policy attribute.

**Parameters**

- `attr` -- attribute object.
- `policy` -- on success, receives the policy value.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `policy` is `NULL`.

---

## pthread_attr_setschedparam

```c
int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param);
```

Set the scheduling parameters attribute. Currently only `sched_priority` is used.

**Parameters**

- `attr` -- attribute object.
- `param` -- scheduling parameters. `sched_priority` must be in range 0--31.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `param` is `NULL`, or priority is out of range.

---

## pthread_attr_getschedparam

```c
int pthread_attr_getschedparam(const pthread_attr_t *attr, struct sched_param *param);
```

Retrieve the current scheduling parameters attribute.

**Parameters**

- `attr` -- attribute object.
- `param` -- on success, receives the scheduling parameters.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `param` is `NULL`.

---

## pthread_attr_setinheritsched

```c
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched);
```

Set the scheduling inheritance attribute.

**Parameters**

- `attr` -- attribute object.
- `inheritsched` -- `PTHREAD_INHERIT_SCHED` (0) or `PTHREAD_EXPLICIT_SCHED` (1).

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` is `NULL` or `inheritsched` is not a recognized value.

**Notes**

- `PTHREAD_INHERIT_SCHED`: new thread inherits policy and priority from the creating thread.
- `PTHREAD_EXPLICIT_SCHED`: new thread uses the policy and priority set in the attribute object.

---

## pthread_attr_getinheritsched

```c
int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched);
```

Retrieve the current scheduling inheritance attribute.

**Parameters**

- `attr` -- attribute object.
- `inheritsched` -- on success, receives the inheritance value.

**Return value**

- `0` on success.

**Errors**

- `EINVAL` -- `attr` or `inheritsched` is `NULL`.

---

## Constants

| Name | Value | Meaning |
|------|-------|---------|
| `PTHREAD_CREATE_JOINABLE` | 0 | Thread can be joined |
| `PTHREAD_CREATE_DETACHED` | 1 | Thread resources released on exit |
| `PTHREAD_STACK_MIN` | 256 | Minimum accepted stack size (bytes) |
| `PTHREAD_INHERIT_SCHED` | 0 | Inherit policy/priority from creating thread |
| `PTHREAD_EXPLICIT_SCHED` | 1 | Use policy/priority from attribute object |
