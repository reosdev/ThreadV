/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	irq_port.h
* @brief  	ThreadV RISC-V/uCLIC IRQ control backend
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Toolchain/arch-specific interrupt save/restore helpers.
*
* TODO: UCLIC uses domaincfg.IE / idelivery.ENABLE for interrupt enable;
*       may need MMIO access for save/restore instead of mstatus.MIE.
*/
#pragma once

#include <stdint.h>

static inline uint32_t sys_irq_save_disable(void)
{
    const uint32_t mie_mask = (1u << 3);
    uint32_t mstatus;
    __asm__ volatile("csrrc %0, mstatus, %1" : "=r"(mstatus) : "r"(mie_mask) : "memory");
    return mstatus;
}

static inline void sys_irq_restore(uint32_t mstatus)
{
    const uint32_t mie_mask = (1u << 3);
    if (mstatus & mie_mask)
        __asm__ volatile("csrrs zero, mstatus, %0" : : "r"(mie_mask) : "memory");
}
