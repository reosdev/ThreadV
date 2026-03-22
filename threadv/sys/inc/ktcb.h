/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	ktcb.h
* @brief  	ThreadV TCB pool management
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  O(1) allocation/free via free list.
*/
#pragma once

#include "sys.h"

/* Initialize TCB pool and free list. Call before any thread creation. */
void ktcb_init(void);

/* Allocate TCB from pool. Returns NULL if none free. */
tcb_t *ktcb_alloc(void);

/* Return TCB to pool. */
void ktcb_free(tcb_t *t);

/* 1 if t is valid allocated TCB from pool, 0 otherwise. */
int ktcb_exists(tcb_t *t);

/* Handle <-> TCB (1-based handle; 0 = invalid). */
uint32_t ktcb_ptr_to_handle(tcb_t *t);   /* 0 if invalid or not in pool */
tcb_t *ktcb_handle_to_ptr(uint32_t handle);  /* NULL if invalid */
