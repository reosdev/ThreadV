/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kconfig.h
* @brief  	ThreadV K-mode vector configuration API
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Public wrappers for exception/interrupt vector registration.
*           Protected by critical section. Callable from threadv_app_bootstrap
*           or kthread context.
*/
#pragma once

#include <stdint.h>

typedef void (*kconfig_interrupt_handler_t)(void);
typedef void (*kconfig_exception_handler_t)(void);

void kconfig_interrupt_vector(uint32_t irq_id, kconfig_interrupt_handler_t handler);
void kconfig_exception_vector(uint32_t code, kconfig_exception_handler_t handler);
