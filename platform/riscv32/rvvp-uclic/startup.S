/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	startup.S
* @brief  	ThreadV Startup - Boot, mtvec setup, first thread launch
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* TODO: UCLIC init — domaincfg, idelivery, ithreshold; mtvec/xtvec setup
*       for vectored mode when Smenvi/Ssenvi extension is used.
*/
.section .text.init
.globl _start

.extern sys_trap_entry
.extern sys_init
.extern __bss_start
.extern __bss_end

_start:
    /* Zero BSS */
    la      t0, __bss_start
    la      t1, __bss_end
1:
    bgeu    t0, t1, 2f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       1b
2:
    /* Set mtvec to trap entry (direct mode) */
    la      t0, sys_trap_entry
    csrw    mtvec, t0

    /* Call C init: sys_init() */
    call    sys_init

    /* sys_init should not return; if it does, loop */
1:
    wfi
    j       1b
