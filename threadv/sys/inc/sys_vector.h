/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	sys_vector.h
* @brief  	ThreadV Kernel Vector API
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Exception and interrupt vector tables with set_vector functionality.
*           ASM trap entry dispatches via these tables.
*/
#pragma once

#include <stdint.h>

#define VECTOR_TABLE_SIZE 16

typedef void (*sys_exception_handler_t)(void);
typedef void (*sys_interrupt_handler_t)(void);

extern sys_exception_handler_t sys_xvector[VECTOR_TABLE_SIZE];
extern sys_interrupt_handler_t sys_ivector[VECTOR_TABLE_SIZE];

void sys_set_exception_vector(uint32_t code, sys_exception_handler_t fn);
void sys_set_interrupt_vector(uint32_t id, sys_interrupt_handler_t fn);
