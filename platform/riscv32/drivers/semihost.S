/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	semihost.S
* @brief  	RISC-V Virtual Platform semihost driver for ThreadV
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/


.globl sys_console_putc
.globl sys_halt

.equ SYSCALL_ADDR, 0x02010000


# int sys_console_putc(int arg)
# Write single character to host console
# arg is in a0
# note: M-mode only, don't call from lower privileges

sys_console_putc:

	addi sp, sp, -8
	sw   a7, 4(sp)
	li   a7, 5				# syscall_id = 5;
	li   t0, SYSCALL_ADDR
	csrr t1, mhartid
	sw   t1, 0(t0)
	lw   a7, 4(sp)
	addi sp, sp, 8

	ret


# void sys_halt(int arg1, int arg2)
# Stop simulation of the test with number in arg1 (a0) with result in arg2 (a1)
# note: M-mode only, don't call from lower privileges

sys_halt:

	addi sp, sp, -8
	sw   a7, 4(sp)
	li   a7, 2				# syscall_id = 0;
	beq  a1, zero, 1f
	li   a7, 3
1:
	li   t0, SYSCALL_ADDR

	csrr t1, mhartid
	sw   t1, 0(t0)
	lw   a7, 4(sp)
	addi sp, sp, 8

	ret
	
