/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kprintf.h
* @brief  	Compact printf() header file
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/

#pragma once

/* print module API */

extern int  kprintf(const char* fmt, ...);
extern int  kputs(const char* str);

/* helpers */

#define VA_ARGS(...)            , ##__VA_ARGS__

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE   "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"

#define CASE(__idx__)           kprintf("%s:%d:%s():" ANSI_COLOR_GREEN "CASE #%d" ANSI_COLOR_RESET "\n", __FILE__, __LINE__, __func__, __idx__)
#define TRACE(__fmt__, ...)     kprintf("%s:%d:%s():" ANSI_COLOR_BLUE "trace" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))
#define ERROR(__fmt__, ...)     kprintf("%s:%d:%s():" ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))
#define WARNING(__fmt__, ...)   kprintf("%s:%d:%s():" ANSI_COLOR_MAGENTA "warning" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))

#define ASSERT(cond)            if (!(cond)) kprintf("%s:%d:%s():" ANSI_COLOR_RED " Assertion \"" #cond "\" failed" ANSI_COLOR_RESET "\n", __FILE__, __LINE__, __func__)
#define TRY(func)               if (!(0 == func)) kprintf("%s:%d:%s():" ANSI_COLOR_RED " error return by " #func ANSI_COLOR_RESET "\n", __FILE__, __LINE__, __func__)