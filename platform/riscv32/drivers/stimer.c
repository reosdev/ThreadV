/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	stimer.c
* @brief  	S-mode Timer Driver (RISC-V Sstc Extension)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  stimecmp/stimecmph CSRs provide S-mode timer compare. Interrupt
*           fires when {timeh, time} >= {stimecmph, stimecmp}.
*/
#include "stimer.h"

#define MIE_STIE       (1u << 5)
#define MENVCFGH_STCE  (1u << 31)

#define csr_write(csr, val) \
    __asm__ volatile("csrw " #csr ", %0" : : "r"(val) : "memory")

#define csr_read(csr, dest) \
    __asm__ volatile("csrr %0, " #csr : "=r"(dest) : : "memory")

#define csr_set(csr, bits) \
    __asm__ volatile("csrs " #csr ", %0" : : "r"(bits) : "memory")

#define csr_clear(csr, bits) \
    __asm__ volatile("csrc " #csr ", %0" : : "r"(bits) : "memory")

void stimer_set(uint64_t compare)
{
    uint32_t lo = (uint32_t)compare;
    uint32_t hi = (uint32_t)(compare >> 32);

    csr_write(stimecmph, 0xFFFFFFFFu);
    csr_write(stimecmp, lo);
    csr_write(stimecmph, hi);
}

void stimer_enable(void)
{
    csr_set(menvcfgh, MENVCFGH_STCE);
    csr_set(mie, MIE_STIE);
}

void stimer_disable(void)
{
    csr_clear(mie, MIE_STIE);
}

void stimer_clear(void)
{
    csr_write(stimecmph, 0xFFFFFFFFu);
    csr_write(stimecmp, 0xFFFFFFFFu);
}

uint64_t stimer_read_compare(void)
{
    uint32_t lo, hi;
    csr_read(stimecmp, lo);
    csr_read(stimecmph, hi);
    return ((uint64_t)hi << 32) | lo;
}
