/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	board.h
* @brief  	ThreadV Board: riscv-vp simulator (riscv32)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#pragma once

#define BOARD_VIRT_RAM_BASE  0x80000000
#define BOARD_VIRT_RAM_SIZE  0x10000

/* CLINT (Core Local Interruptor) - mtime/mtimecmp */
#define CLINT_BASE           0x02000000
#define CLINT_MTIME          (CLINT_BASE + 0xBFF8)
#define CLINT_MTIMECMP(hart) (CLINT_BASE + 0x4000 + (hart) * 8)

/* Timer tick interval (mtime units, platform-dependent) */
#define TIMER_TICK_DELTA     10000
