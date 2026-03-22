/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	link.ld
* @brief  	ThreadV example linker script for riscv-vp simulator
* @authors  Alexey Khomich <reosdev@gmail.com>
*
*/
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    RAM  (rwx) : ORIGIN = 0x00000000, LENGTH = 0x10000
	HTIF (rw ) : ORIGIN = 0x02010000, LENGTH = 4K
}

SECTIONS
{
    . = ORIGIN(RAM);

    .text : {
        *(.text.init)
        *(.text .text.*)
    } > RAM

    .rodata : {
        *(.rodata .rodata.*)
    } > RAM

    .data : {
        *(.data .data.*)
        *(.sdata .sdata.*)
    } > RAM

    .tdata : {
        __tdata_start = .;
        *(.tdata .tdata.*)
        __tdata_end = .;
    } > RAM

    .tbss (NOLOAD) : {
        __tbss_start = .;
        *(.tbss .tbss.*)
        *(.tcommon)
        __tbss_end = .;
        __tls_end = .;
    } > RAM

    .bss : {
        __bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        __bss_end = .;
        __heap_start = .;
    } > RAM

    .interrupt_stack (NOLOAD) : {
        . = ALIGN(16);
        __interrupt_stack = .;
        . += 2048;
        __interrupt_stack_top = .;
    } > RAM

	.htif (NOLOAD) : AT(ORIGIN(HTIF))
	{ 
		PROVIDE( __htif_base = ORIGIN(HTIF) ); 
		*(.htif) 
		. = ORIGIN(HTIF) + LENGTH(HTIF);
	} > HTIF

    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
