/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kalloc.c
* @brief  	ThreadV Buddy allocator for stack memory
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Block sizes: 256, 512, 1024, 2048 bytes (naturally aligned).
*/
#include "kalloc.h"
#include "errno.h"

#define KALLOC_ORDER_MIN  0   /* 256 */
#define KALLOC_ORDER_MAX  3  /* 2048 */
#define KALLOC_NUM_ORDERS 4

#define BLOCK_SIZE(o)  ((uint32_t)(KALLOC_MIN_BLOCK << (o)))

static void *region_base;
static uint32_t region_size;
static void *free_head[KALLOC_NUM_ORDERS];

/* Metadata: order for each 256-byte slot. Only first slot of each block is used. */
#define MAX_SLOTS  (KTHREAD_STACK_POOL_SIZE / KALLOC_MIN_BLOCK)
static uint8_t slot_order[MAX_SLOTS];

static int order_from_size(uint32_t size)
{
    if (size <= 256u) return 0;
    if (size <= 512u) return 1;
    if (size <= 1024u) return 2;
    return 3;
}

static uint32_t size_from_order(int o)
{
    return BLOCK_SIZE(o);
}

static int is_power_of_two(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

static uint32_t slot_index(void *ptr)
{
    return (uint32_t)((uintptr_t)ptr - (uintptr_t)region_base) / KALLOC_MIN_BLOCK;
}

int kalloc_init(void *base, uint32_t size)
{
    if (!base || size < KALLOC_MAX_BLOCK)
        return -EINVAL;
    if (!is_power_of_two(size))
        return -EINVAL;
    if ((uintptr_t)base & (KALLOC_MAX_BLOCK - 1u))
        return -EINVAL;  /* base must be aligned to max block */

    region_base = base;
    region_size = size;

    for (int i = 0; i < KALLOC_NUM_ORDERS; i++)
        free_head[i] = 0;

    for (uint32_t i = 0; i < MAX_SLOTS; i++)
        slot_order[i] = 0xFF;

    /* Place entire region as one block at max order, then split down to order 3 (2048). */
    uint32_t n = size / KALLOC_MAX_BLOCK;
    for (uint32_t i = 0; i < n; i++) {
        void *block = (char *)base + i * KALLOC_MAX_BLOCK;
        slot_order[(uint32_t)((uintptr_t)block - (uintptr_t)base) / KALLOC_MIN_BLOCK] = KALLOC_ORDER_MAX;
        *(void **)block = free_head[KALLOC_ORDER_MAX];
        free_head[KALLOC_ORDER_MAX] = block;
    }
    return 0;
}

/* Split a block of order o into two blocks of order o-1. Block must be in free_head[o]. */
static void split_block(int o)
{
    void *block = free_head[o];
    if (!block)
        return;
    free_head[o] = *(void **)block;

    uint32_t half = size_from_order(o) / 2;
    void *buddy = (char *)block + half;

    uint32_t si = slot_index(block);
    slot_order[si] = (uint8_t)(o - 1);
    slot_order[slot_index(buddy)] = (uint8_t)(o - 1);

    *(void **)block = free_head[o - 1];
    free_head[o - 1] = block;

    *(void **)buddy = free_head[o - 1];
    free_head[o - 1] = buddy;
}

void *kalloc_alloc(uint32_t size)
{
    if (size < KALLOC_MIN_BLOCK || size > KALLOC_MAX_BLOCK)
        return 0;

    /* Round up to next power of 2 in [256, 2048]. */
    uint32_t s = KALLOC_MIN_BLOCK;
    while (s < size && s < KALLOC_MAX_BLOCK)
        s *= 2;
    if (s > KALLOC_MAX_BLOCK)
        return 0;

    int order = order_from_size(s);

    /* Ensure we have a block: split from larger orders if needed. */
    while (!free_head[order] && order < KALLOC_ORDER_MAX) {
        int found = 0;
        for (int o = KALLOC_ORDER_MAX; o > order; o--) {
            if (free_head[o]) {
                split_block(o);
                found = 1;
                break;
            }
        }
        if (!found)
            return 0;
    }
    if (!free_head[order])
        return 0;

    void *block = free_head[order];
    free_head[order] = *(void **)block;
    slot_order[slot_index(block)] = (uint8_t)order;
    return block;
}

void kalloc_free(void *ptr)
{
    if (!ptr || ptr < region_base)
        return;
    uint32_t off = (uint32_t)((uintptr_t)ptr - (uintptr_t)region_base);
    if (off >= region_size)
        return;

    uint32_t si = off / KALLOC_MIN_BLOCK;
    if (si >= MAX_SLOTS)
        return;
    int order = slot_order[si];
    if (order > KALLOC_ORDER_MAX)
        return; /* already free or invalid */

    slot_order[si] = 0xFF;

    /* Merge with buddy while possible. Buddy formula uses offset from base. */
    while (order < KALLOC_ORDER_MAX) {
        uint32_t blk_size = size_from_order(order);
        uint32_t off_ptr = (uint32_t)((uintptr_t)ptr - (uintptr_t)region_base);
        uint32_t buddy_off = off_ptr ^ blk_size;
        void *buddy = (char *)region_base + buddy_off;

        if (buddy_off >= region_size)
            break;

        uint32_t buddy_si = slot_index(buddy);
        if (slot_order[buddy_si] != (uint8_t)order)
            break; /* buddy not free */

        /* Remove buddy from free list. */
        void **p = &free_head[order];
        while (*p && *p != buddy)
            p = (void **)*p;
        if (!*p)
            break;
        *p = *(void **)buddy;

        slot_order[buddy_si] = 0xFF;
        ptr = (uintptr_t)ptr < (uintptr_t)buddy ? ptr : buddy;
        order++;
    }

    slot_order[slot_index(ptr)] = (uint8_t)order;
    *(void **)ptr = free_head[order];
    free_head[order] = ptr;
}

uint32_t kalloc_block_size(void *ptr)
{
    if (!ptr || ptr < region_base)
        return 0;
    uint32_t off = (uint32_t)((uintptr_t)ptr - (uintptr_t)region_base);
    if (off >= region_size)
        return 0;
    uint32_t si = off / KALLOC_MIN_BLOCK;
    if (si >= MAX_SLOTS)
        return 0;
    int o = slot_order[si];
    if (o > KALLOC_ORDER_MAX)
        return 0;
    return size_from_order(o);
}
