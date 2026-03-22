# rvvp-generic — RISC-V 32-bit, riscv-vp, CLINT

ThreadV target platform for RISC-V 32-bit running on [riscv-vp](https://github.com/foss-for-synopsys-dwc-arc-processors/riscv-vp) simulator with standard CLINT interrupt controller.

## arch

- **ISA**: rv32i
- **Privilege**: M-mode, U-mode 

## arch_abi

- **ABI**: ilp32
- **Compile flags**: `-march=rv32i -mabi=ilp32`

## MMIO map

| Base | Peripheral | Description |
|------|------------|-------------|
| 0x02000000 | CLINT | Core Local Interruptor (mtime, mtimecmp) |
| 0x02010000 | Semihosting | Host I/O (putchar, halt) |
| 0xc000000 | PLIC | Platform-Level Interrupt Controller (not used) |

### CLINT

- `mtime` @ CLINT_BASE + 0xBFF8
- `mtimecmp(hart)` @ CLINT_BASE + 0x4000 + hart*8
- Machine timer interrupt (IRQ 7) for OS tick
- Supervisor timer interrupt (IRQ 5) for stimer example

### Semihosting

- Syscall address: 0x02010000
- Operations: halt (2/3), writec/putchar (5)

## RISC-V extensions

- Base I only; no M, A, C, F, D
- **Zicsr**: CSR access (mstatus, mtvec, mcause, mepc, mscratch)
- **Zifencei**: Fence.i (if used)
- **Sstc**: S-mode timer extension (stimer example)

## Interrupt controller

- **Type**: CLINT (Core Local Interruptor)
- **Trap handling**: Direct mode (mtvec.MODE = 0)
- **Dispatch**: mcause-based; software vector tables (XVT, IVT)
- **IRQ save/restore**: mstatus.MIE

## Toolchain

- **Compiler**: riscv32-unknown-elf-gcc
- **Linker script**: `platform/riscv32/example/common/link.ld`
- **Simulator**: riscv-vp
