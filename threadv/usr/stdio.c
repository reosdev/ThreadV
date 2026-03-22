/*
* Copyright (c) 2022-2026 ThreadV Contributors
* SPDX-License-Identifier: MIT
*
* @file   	stdio.c
* @brief  	ThreadV User Console - printf/puts implementation
* @authors  Alexey Khomich <reosdev@gmail.com>
*
* @details  U-mode; output via SYSCALL_PUTCHAR. printf() format: same as
*           kprintf plus %K palette (%K, %K0-9).
*/
#include <stdint.h>
#include <stdarg.h>
#include "syscall.h"

#define putchar(__ch__) (void)syscall1(SYSCALL_PUTCHAR, (uint32_t)((__ch__) & 0xff))

static const char *printf_palette[10] = {
	"\x1b[30m",  /* 0: Black */
	"\x1b[31m",  /* 1: Red */
	"\x1b[32m",  /* 2: Green */
	"\x1b[33m",  /* 3: Yellow */
	"\x1b[34m",  /* 4: Blue */
	"\x1b[35m",  /* 5: Magenta */
	"\x1b[36m",  /* 6: Cyan */
	"\x1b[37m",  /* 7: White */
	"\x1b[90m",  /* 8: Bright Black */
	"\x1b[91m",  /* 9: Bright Red */
};

static const char *printf_default = "\x1b[0m";

int printf(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);

	int lflag, width, zero_pad;
	const char *p;
	char c;

	for (;;) {
		while ((c = *fmt) && c != '%') {
			putchar(c);
			fmt++;
		}
		if (!c) break;

		fmt++;
		lflag = 0;
		width = 0;
		zero_pad = 0;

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

		while (*fmt == 'l') {
			lflag++;
			fmt++;
		}

		c = *fmt++;
		switch (c) {
		case 'K': {
			char next = *fmt;
			if (next >= '0' && next <= '9') {
				int color_idx = next - '0';
				p = printf_palette[color_idx];
				while (*p) putchar(*p++);
				fmt++;
			} else {
				p = printf_default;
				while (*p) putchar(*p++);
			}
			break;
		}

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
			int has_sign = 0;

			char buf[22];
			char *bp = buf + sizeof(buf) - 1;
			*bp = '\0';

			if (c == 'd') {
				if (lflag >= 2) sn = va_arg(ap, signed long long);
				else if (lflag) sn = va_arg(ap, signed long);
				else            sn = va_arg(ap, signed int);
				has_sign = (sn < 0) ? 1 : 0;
				un = (unsigned long long)(has_sign ? -sn : sn);
			} else {
				if (lflag >= 2) un = va_arg(ap, unsigned long long);
				else if (lflag) un = va_arg(ap, unsigned long);
				else            un = (unsigned int)va_arg(ap, int);
			}

			do {
				*--bp = "0123456789abcdef"[un % base];
				un /= base;
			} while (un);

			if (!(width == 0 && zero_pad == 0)) {
				int len = (buf + sizeof(buf) - 1) - bp;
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

			if (has_sign) putchar('-');
			while (*bp) putchar(*bp++);
			break;
		}

		case '%':
			putchar('%');
			break;

		default:
			putchar('%');
			fmt--;
			break;
		}
	}

	va_end(ap);
	return 0;
}

int puts(const char *s)
{
	while (*s) putchar(*s++);
	putchar('\n');
	return 0;
}
