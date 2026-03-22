# rvvp-uclic — RISC-V 32-bit, riscv-vp, uCLIC (stub)

ThreadV target platform for RISC-V 32-bit with [uCLIC](https://github.com/reosdev/riscv-uia/tree/akadev) (Unified Core Local Interrupt Controller). Currently a **stub** — uses mcause-based dispatch like rvvp-generic; UCLIC-specific handling (claimi, topi, ithreshold) is deferred.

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

### UIA uCLIC memory map

Per [RISC-V UIA uCLIC spec](https://github.com/reosdev/riscv-uia/tree/akadev): domaincfg, sourcecfg1..1023, setipnum, clripnum, setienum, clrienum, idelivery, iforce, ithreshold, topi, claimi.

```
// M-domain uCLIC registers
APLIC_M_DOMAIN_BASE          0x40000000
APLIC_M_IDC_BASE             0x40004000
// M-domain non-standard IDC registers
IDC_DEBUG_HW_THRESHOLD       0x40004020
IDC_ONLY_COMPLETE            0x40004010
IDC_ONLY_CLAIM               0x40004014

// S-domain uCLIC registers
APLIC_S_DOMAIN_BASE          0x40010000
APLIC_S_IDC_BASE             0x40014000
// S-domain non-standard IDC registers
IDC_DEBUG_HW_THRESHOLD       0x40014020
IDC_ONLY_COMPLETE            0x40014010
IDC_ONLY_CLAIM               0x40014014
```

## RISC-V extensions

- Base I only; no M, A, C, F, D
- **Zicsr**: CSR access
- **Zifencei**: Fence.i (if used)
- **Smuclic/Ssuclic** (uCLIC): When uCLIC is fully integrated
- **Smenvi/Ssenvi** (uCLIC, optional): Nested vectored interrupts

## Interrupt controller

- **Type**: uCLIC (stub — currently behaves like CLINT)
- **Trap handling**: Direct mode (mtvec.MODE = 0)
- **Dispatch**: mcause-based (stub); TODO: claimi/topi for interrupt ID
- **IRQ save/restore**: mstatus.MIE (stub); TODO: domaincfg.IE / idelivery.ENABLE

## Toolchain

- **Compiler**: riscv32-unknown-elf-gcc
- **Linker script**: `platform/riscv32/example/common/link.ld`
- **Simulator**: riscv-vp (uCLIC support TBD)
