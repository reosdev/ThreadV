# Vector Config (kconfig)

> Header: `kconfig.h` | Mode: K-mode | Non-POSIX

Public API for registering exception and interrupt handlers. Wraps internal
vector tables with critical-section protection. Callable from
`threadv_app_bootstrap` or kthread context.

---

## kconfig_interrupt_vector

```c
void kconfig_interrupt_vector(uint32_t irq_id, kconfig_interrupt_handler_t handler);
```

Register an interrupt handler. The call is protected by a critical section
(IRQ disable/restore).

**Parameters**

- `irq_id` -- RISC-V interrupt cause (e.g. 5 for S-mode timer, 7 for machine timer).
- `handler` -- C function, no args, no return. Runs in M-mode trap context.

**Note:** Replaces any existing handler for that vector. Pass `NULL` to restore
the default (panic) handler.

---

## kconfig_exception_vector

```c
void kconfig_exception_vector(uint32_t code, kconfig_exception_handler_t handler);
```

Register an exception handler. The call is protected by a critical section
(IRQ disable/restore).

**Parameters**

- `code` -- RISC-V exception cause (e.g. 8 for ecall from U-mode, 11 for ecall from M-mode).
- `handler` -- C function, no args, no return. Runs in M-mode trap context.

**Note:** Replaces any existing handler for that vector. Pass `NULL` to restore
the default (panic) handler. The kernel registers ecall handlers during
`sys_exception_init`; use this only for application-specific exception handling.
