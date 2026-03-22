# ThreadV Real-Time Operating System for RISC-V embedded applications

ThreadV is a research-oriented RTOS prototype designed to leverage modern RISC-V hardware: kernel threads (M-mode or S-mode) and user threads (U-mode) run in separate privilege domains. It offers a POSIX-aligned API for user space and a lightweight kernel API for system code. The design targets platforms with at least two privilege levels and explores real-time performance and address space isolation. 

## License

This work is licensed under a MIT license. See the LICENSE file for details.

## Motivation

- **Predictable Low Latency** — Exploit modern hardware capabilities (interrupt preemption, latency optimizations).
- **Safety** — Strict kernel/user isolation (privilege levels, address space isolation).
- **Architectural exploration** — Identify weaknesses in subsystems that limit safety and/or real-time performance and provide feedback to the RISC-V architecture.
- **Best practices** — Adopt and refine approaches from existing RTOS designs.

## Features

**Implemented (current prototype):**

- **Kernel/user separation** — kthreads run in M-mode, pthreads in U-mode; syscalls via ecall.
- **POSIX-aligned user API** — pthread_create, join, detach, exit, mutex, sched_yield, sched_get_priority_max/min.
- **Scheduling** — SCHED_FIFO, SCHED_RR, SCHED_OTHER; 32 priority levels; round-robin quantum.
- **Kernel threads** — kthread_create, suspend, resume, sleep, yield; non-blocking (no wait on user).
- **Mutex** — pthread_mutex (U-mode blocking) and kmutex (K-mode trylock); K-to-U handoff.
- **TLS** — `__thread` for pthreads (local-exec model).
- **Console** — putchar, puts, printf (semihosting on riscv-vp).

**Planned:** condvars, semaphores, IPC, malloc/free, clock_gettime, MPU/MMU protection. 

## Platform Support

| Name | Platform | Privileges | Interrupt Controller | Description |
|------|----------|------------|----------------------|-------------|
| [rvvp-generic](platform/riscv32/rvvp-generic/README.md) | riscv-vp | M/U | CLINT, direct mode | RISC-V 32-bit virtual platform; standard CLINT (mtime, mtimecmp) |
| [rvvp-uclic](platform/riscv32/rvvp-uclic/README.md) | riscv-vp | M/U | uCLIC (stub) | RISC-V 32-bit with uCLIC; currently stub (mcause dispatch) |

## Building and Running

**Prerequisites:** RISC-V toolchain (e.g. `riscv32-unknown-elf-gcc`) and [riscv-vp](https://github.com/foss-for-synopsys-dwc-arc-processors/riscv-vp) for simulation.

**Paths (CMake variables):** Override defaults by passing `-DVAR=value` to cmake:

| Variable | Description |
|----------|-------------|
| `CROSS` | Toolchain prefix (gcc, as) |
| `SIM` | riscv-vp simulator binary, relative to project root |

Example: `cmake -B build -DCROSS=/usr/local/riscv/bin/riscv32-unknown-elf- -DSIM=/opt/riscv-vp/bin/riscv-vp`

```bash
make                          # default: pthreads example, rvvp-generic platform
make run                      # run on riscv-vp simulator
make run EXAMPLE=mutex        # run specific example
make PLATFORM=rvvp-uclic      # select target platform
make dbg                      # debug with GDB (simulator + gdb)
make test                     # run kalloc unit tests (host)
make clean                    # clean before switching examples
```

### Examples

| Name | Description |
|------|-------------|
| `pthreads` | Pure U-mode: pthread create/join/yield |
| `mutex` | U-mode: pthread_mutex lock/unlock verification |
| `kthread` | Kernel threads: create, suspend, resume, restart |
| `k2u` | Kernel threads + K-to-U mutex synchronization |
| `sched` | SCHED_FIFO, SCHED_RR, priority scheduling |
| `stimer` | S-mode timer (stimecmp) driver demo |
| `tls` | Thread-local storage (`__thread`) |

## Documentation

- [ThreadV API](./docs/threadv-api.md) — API reference and POSIX alignment
