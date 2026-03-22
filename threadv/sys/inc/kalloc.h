/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kalloc.h
* @brief  	ThreadV Buddy allocator for stack memory
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Naturally aligned blocks: 256, 512, 1024, 2048 bytes.
*/
#pragma once

#include <stdint.h>
#include "sys.h"

#define KALLOC_MIN_BLOCK   256
#define KALLOC_MAX_BLOCK   2048
#ifndef KTHREAD_STACK_POOL_SIZE
#define KTHREAD_STACK_POOL_SIZE 8192
#endif

/* Initialize allocator with region [base, base+size). Size must be power-of-2. */
int kalloc_init(void *base, uint32_t size);

/* Allocate block of size bytes. Rounded up to 256, 512, 1024, or 2048. Returns 0 on failure. */
void *kalloc_alloc(uint32_t size);

/* Free block. ptr must be from kalloc_alloc. */
void kalloc_free(void *ptr);

/* Return block size in bytes. ptr must be from kalloc_alloc. */
uint32_t kalloc_block_size(void *ptr);
