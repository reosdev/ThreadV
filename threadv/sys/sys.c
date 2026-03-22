/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys.c
* @brief  	ThreadV runtime system state
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#include "sys.h"
#include "sys_vector.h"

extern uint32_t __interrupt_stack_top;

sys_state_t sys_state = {
    .top = 0,
    .cur = 0,
    .active_frame = 0,
    .trap_stack_top = (uint32_t)(uintptr_t)&__interrupt_stack_top,
    .xvt_base = (uint32_t)(uintptr_t)sys_xvector,
    .ivt_base = (uint32_t)(uintptr_t)sys_ivector,
};
