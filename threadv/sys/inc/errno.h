/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	errno.h
* @brief  	ThreadV errno definitions (minimal POSIX-facing subset)
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Shared by kernel and user code. POSIX-standard-facing: check
*           compliance and modify with care.
*/
#pragma once

#define EPERM    1
#define ESRCH    3
#define EAGAIN   11
#define ENOMEM   12
#define EBUSY    16
#define EINVAL   22
#define EDEADLK  35
#define ENOSYS   38
