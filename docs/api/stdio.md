# Console Output (stdio)

> Header: `<stdio.h>` | Mode: U-mode | Minimal POSIX subset

Lightweight character and string output for user-mode code.
`putchar` is `static inline` in the header; `puts` and `printf` are
implemented in stdio.c. Each character output triggers a separate
syscall into the kernel.

---

## putchar

```c
int putchar(int c);
```

Write a single character to the system console.

**Parameters**

- `c` -- character to output (low 8 bits used).

**Return value**

- The character written on success (as `unsigned char` cast to `int`).
- Negative value on failure.

**Notes**

- Enters the kernel for each character; the output backend is platform-dependent.

---

## puts

```c
int puts(const char *s);
```

Write a string followed by a newline to the system console.

**Parameters**

- `s` -- null-terminated string to output. Must not be `NULL`.

**Return value**

- `0` on success.
- `-1` if `s` is `NULL` or a character write fails.

**Notes**

- Implemented in stdio.c; each character is a separate syscall.
- A trailing `'\n'` is always appended, per POSIX `puts` semantics.
- Not performance-oriented; intended for prototype-stage diagnostics and sanity output.

---

## printf

```c
int printf(const char *fmt, ...);
```

Formatted output to the system console.

**Standard format specifiers**

| Specifier | Description |
|-----------|-------------|
| `%c` | Character |
| `%s` | String (null pointer prints `"(null)"`) |
| `%d` | Signed decimal integer |
| `%u` | Unsigned decimal integer |
| `%o` | Unsigned octal integer |
| `%x` | Unsigned hexadecimal integer (lowercase) |
| `%%` | Literal percent sign |

**Length modifiers**

- `l` — long (e.g. `%ld`, `%lu`, `%lo`, `%lx`)
- `ll` — long long (e.g. `%lld`, `%llu`, `%llo`, `%llx`)

**Width and padding**

- `%5d` — minimum width 5, space-padded
- `%05d` — minimum width 5, zero-padded

**Non-standard: %K (ANSI color palette)**

ThreadV extends printf with a `%K` specifier for ANSI escape sequences.
This is **not** part of C or POSIX.

| Format | Effect |
|--------|--------|
| `%K` | Reset to default color |
| `%K0` | Black |
| `%K1` | Red |
| `%K2` | Green |
| `%K3` | Yellow |
| `%K4` | Blue |
| `%K5` | Magenta |
| `%K6` | Cyan |
| `%K7` | White |
| `%K8` | Bright Black |
| `%K9` | Bright Red |

When `%K` is followed by a digit 0–9, that palette color is applied.
When `%K` is followed by any other character (or end of format), the default/reset
sequence is emitted. Example: `printf("%K1error%K: %s\n", msg)` prints "error" in red,
then resets and prints the rest in default color.
