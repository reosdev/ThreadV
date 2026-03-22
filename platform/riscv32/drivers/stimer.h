/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	stimer.h
* @brief  	S-mode Timer Driver (RISC-V Sstc Extension)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Second timer interrupt source via stimecmp/stimecmph CSRs.
*           S-mode timer (cause 5) traps to M-mode when not delegated.
*/
#pragma once

#include <stdint.h>

void     stimer_set(uint64_t compare);
void     stimer_enable(void);
void     stimer_disable(void);
void     stimer_clear(void);
uint64_t stimer_read_compare(void);
