/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	syscall_port.h
* @brief  	ThreadV RISC-V/GCC syscall wrapper backend
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Toolchain/arch-specific ecall inline wrappers.
*/
#pragma once

#include <stdint.h>

static inline int syscall1(uint32_t n, uint32_t a0)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7) : "memory");
    return (int)a0_r;
}

static inline int syscall2(uint32_t n, uint32_t a0, uint32_t a1)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    register uint32_t a1_r asm("a1") = a1;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7), "r"(a1_r) : "memory");
    return (int)a0_r;
}

static inline int syscall3(uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    register uint32_t a1_r asm("a1") = a1;
    register uint32_t a2_r asm("a2") = a2;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7), "r"(a1_r), "r"(a2_r) : "memory");
    return (int)a0_r;
}

static inline int syscall4(uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    register uint32_t a1_r asm("a1") = a1;
    register uint32_t a2_r asm("a2") = a2;
    register uint32_t a3_r asm("a3") = a3;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7), "r"(a1_r), "r"(a2_r), "r"(a3_r) : "memory");
    return (int)a0_r;
}

static inline int syscall6(uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2,
                           uint32_t a3, uint32_t a4, uint32_t a5)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    register uint32_t a1_r asm("a1") = a1;
    register uint32_t a2_r asm("a2") = a2;
    register uint32_t a3_r asm("a3") = a3;
    register uint32_t a4_r asm("a4") = a4;
    register uint32_t a5_r asm("a5") = a5;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7), "r"(a1_r), "r"(a2_r), "r"(a3_r), "r"(a4_r), "r"(a5_r) : "memory");
    return (int)a0_r;
}

static inline int syscall7(uint32_t n, uint32_t a0, uint32_t a1, uint32_t a2,
                           uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6)
{
    register uint32_t a7 asm("a7") = n;
    register uint32_t a0_r asm("a0") = a0;
    register uint32_t a1_r asm("a1") = a1;
    register uint32_t a2_r asm("a2") = a2;
    register uint32_t a3_r asm("a3") = a3;
    register uint32_t a4_r asm("a4") = a4;
    register uint32_t a5_r asm("a5") = a5;
    register uint32_t a6_r asm("a6") = a6;
    __asm__ volatile("ecall" : "+r"(a0_r) : "r"(a7), "r"(a1_r), "r"(a2_r), "r"(a3_r), "r"(a4_r), "r"(a5_r), "r"(a6_r) : "memory");
    return (int)a0_r;
}
