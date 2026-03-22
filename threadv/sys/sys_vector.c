/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_vector.c
* @brief  	ThreadV Kernel Vector Tables
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Exception (xvector) and interrupt (ivector) tables. Exported for
*           ASM dispatch; set via sys_set_*_vector.
*/
#include "sys_vector.h"
#include "sys.h"
#include "irq_port.h"
#include "kconfig.h"

static uint32_t sys_saved_mcause(void)
{
    uint32_t *save = sys_state.active_frame;
    if (!save)
        return 0u;
    return save[CRIT_MCAUSE_IDX];
}

static void sys_default_exception_handler(void)
{
    uint32_t mcause = sys_saved_mcause();
    sys_halt(SYS_PANIC_DEFAULT_EXCEPTION, mcause);
}

static void sys_default_interrupt_handler(void)
{
    uint32_t mcause = sys_saved_mcause();
    sys_halt(SYS_PANIC_DEFAULT_INTERRUPT, mcause);
}

sys_exception_handler_t sys_xvector[VECTOR_TABLE_SIZE] = {
    [0 ... (VECTOR_TABLE_SIZE - 1)] = sys_default_exception_handler
};
sys_interrupt_handler_t sys_ivector[VECTOR_TABLE_SIZE] = {
    [0 ... (VECTOR_TABLE_SIZE - 1)] = sys_default_interrupt_handler
};

void sys_set_exception_vector(uint32_t code, sys_exception_handler_t fn)
{
    if (code < VECTOR_TABLE_SIZE)
        sys_xvector[code] = (fn != 0) ? fn : sys_default_exception_handler;
}

void sys_set_interrupt_vector(uint32_t id, sys_interrupt_handler_t fn)
{
    if (id < VECTOR_TABLE_SIZE)
        sys_ivector[id] = (fn != 0) ? fn : sys_default_interrupt_handler;
}

void kconfig_interrupt_vector(uint32_t id, kconfig_interrupt_handler_t fn)
{
    uint32_t irq_state = sys_irq_save_disable();
    sys_set_interrupt_vector(id, (sys_interrupt_handler_t)fn);
    sys_irq_restore(irq_state);
}

void kconfig_exception_vector(uint32_t code, kconfig_exception_handler_t fn)
{
    uint32_t irq_state = sys_irq_save_disable();
    sys_set_exception_vector(code, (sys_exception_handler_t)fn);
    sys_irq_restore(irq_state);
}
