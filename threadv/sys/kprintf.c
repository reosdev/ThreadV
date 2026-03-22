/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	kprintf.c
* @brief  	Compact printf() implementation - RV32I Embedded Optimized
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  Supported format specifiers: %c %s %d %u %o %x %%.
*           Length modifiers: l, ll. Width and padding: %5d, %05d.
*/

#include <stdint.h>
#include <stdarg.h>

#include "sys_console.h"

/* Keep implementation compact while redirecting output to backend API. */
#define putchar(__ch__) sys_console_putc((__ch__))

int kprintf(const char* fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	
	int lflag, width, zero_pad;
	const char *p;
	char c;

	for (;;) {
		/* Scan literal text */
		while ((c = *fmt) && c != '%') {
			putchar(c);
			fmt++;
		}
		if (!c) break;

		fmt++;  /* skip '%' */
		lflag = 0;
		width = 0;
		zero_pad = 0;

		/* Parse flags and width */
		c = *fmt;
		if (c == '0') {
			zero_pad = 1;
			c = *++fmt;
		}
		if (c >= '1' && c <= '9') {
			width = c - '0';
			while ((c = *++fmt) >= '0' && c <= '9')
				width = width * 10 + (c - '0');
		}

		/* Parse length modifiers */
		while (*fmt == 'l') {
			lflag++;
			fmt++;
		}

		/* Process format specifier */
		c = *fmt++;
		switch (c) {
		case 'c':
			putchar(va_arg(ap, int));
			break;

		case 's':
			p = va_arg(ap, char *);
			if (!p) p = "(null)";
			while (*p) putchar(*p++);
			break;

		case 'd':
		case 'u':
		case 'o':
		case 'x': {
			unsigned long long un;
			signed long long sn;
			unsigned base = (c == 'd' || c == 'u') ? 10 : (c == 'o' ? 8 : 16);
			int has_sign  = 0;
			
			/* Common: buffer setup */
			char buf[22];
			char *p = buf + sizeof(buf) - 1;
			*p = '\0';

			/* Extract value from stack - use correct type for signed/unsigned */
			if (c == 'd') {
				/* Extract as signed type to preserve sign information */
				if (lflag >= 2)	sn = va_arg(ap, signed long long);
				else if (lflag)	sn = va_arg(ap, signed long);
				else            sn = va_arg(ap, signed int);
				
				/* remember sign */
				has_sign = (sn < 0) ? 1 : 0;
				/* convert to unsigned */
				un = (unsigned long long)((has_sign) ? -sn : sn);
			} else {
				/* Extract as unsigned type */
				if (lflag >= 2)	un = va_arg(ap, unsigned long long);
				else if (lflag) un = va_arg(ap, unsigned long);
				else            un = va_arg(ap, unsigned int);
			}

			/* Common: build digits */
			do {
				*--p = "0123456789abcdef"[un % base];
				un /= base;
			} while (un);

			if (!(width == 0 && zero_pad == 0)) {
				/* handle width/padding */
				int len = (buf + sizeof(buf) - 1) - p;
				int pad_len = width > len ? width - len - has_sign : 0;

				if (pad_len > 0) {
					if (has_sign && zero_pad) {
						putchar('-');
						has_sign = 0;
					}
					char pad = zero_pad ? '0' : ' ';
					while (pad_len-- > 0) putchar(pad);
				}
			}

			/* Common: print the digits */
			if (has_sign) putchar('-');
			while (*p) putchar(*p++);
			
			break;
		}

		case '%':
			putchar('%');
			break;

		default:
			putchar('%');
			fmt--;  /* re-process char */
			break;
		}
	}

	va_end(ap);
	return 0;
}

int kputs(const char *s)
{
	while (*s) putchar(*s++);
	putchar('\n');
	return 0;
}
