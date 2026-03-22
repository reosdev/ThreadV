/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kmutex.h
* @brief  	ThreadV internal mutex core helpers shared by syscall and K-mode API
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
#pragma once

#include "sys.h"

void sys_mutex_pool_init(void);
int sys_mutex_obj_init(uint32_t *handle_ptr);
int sys_mutex_obj_destroy(uint32_t *handle_ptr);
int sys_mutex_obj_lock(uint32_t *handle_ptr, tcb_t *cur);
int sys_mutex_obj_trylock(uint32_t *handle_ptr, tcb_t *cur);
int sys_mutex_obj_unlock_release(uint32_t *handle_ptr, tcb_t *cur);
int sys_mutex_obj_wake_waiter(uint32_t handle);
