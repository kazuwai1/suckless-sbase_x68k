/* See LICENSE file for copyright and license details. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utf.h"
#include "util.h"

#ifdef __human68k__
static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

/* Shift_JIS の 2バイト目 (0x5C) を誤認せずに "\c" を検索する */
static char *
sjis_find_backslash_c(char *s)
{
	while (*s) {
		unsigned char c = (unsigned char)*s;
		if (is_sjis_lead(c) && s[1] != '\0') {
			s += 2;
		} else if (c == '\\' && s[1] == 'c') {
			return s;
		} else {
			s += 1;
		}
	}
	return NULL;
}
#endif

static void
usage(void)
{
	eprintf("usage: %s format [arg ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
#ifndef __human68k__
	Rune *rarg;
#endif
	size_t i, j, f, argi, lastargi, formatlen, blen, nflags;
	long long num;
	double dou;
	int cooldown = 0, width, precision, ret = 0;
	char *format, *tmp, *arg, *fmt;

	argv0 = argv[0];
	if (argc < 2)
		usage();

	format = argv[1];
#ifdef __human68k__
	if ((tmp = sjis_find_backslash_c(format))) {
#else
	if ((tmp = strstr(format, "\\c"))) {
#endif
		*tmp = 0;
		cooldown = 1;
	}
	formatlen = unescape(format);
	if (formatlen == 0)
		return 0;
	lastargi = 0;
	for (i = 0, argi = 2; !cooldown || i < formatlen; i++, i = cooldown ? i : (i % formatlen)) {
		if (i == 0) {
			if (lastargi == argi)
				break;
			lastargi = argi;
		}

#ifdef __human68k__
		if (is_sjis_lead((unsigned char)format[i]) && i + 1 < formatlen) {
			putchar(format[i]);
			putchar(format[i + 1]);
			i++;
			continue;
		}
#endif
		if (format[i] != '%') {
			putchar(format[i]);
			continue;
		}

		/* flag */
		f = ++i;
		nflags = strspn(&format[f], "#-+ 0");
		i += nflags;

		if (nflags > INT_MAX)
			eprintf("Too many flags in format\n");

		/* field width */
		width = -1;
		if (format[i] == '*') {
			if (argi < argc)
				width = estrtonum(argv[argi++], 0, INT_MAX);
			else
				cooldown = 1;
			i++;
		} else {
			j = i;
			i += strspn(&format[i], "+-0123456789");
			if (j != i) {
				tmp = estrndup(format + j, i - j);
				width = estrtonum(tmp, 0, INT_MAX);
				free(tmp);
			} else {
				width = 0;
			}
		}

		/* field precision */
		precision = -1;
		if (format[i] == '.') {
			if (format[++i] == '*') {
				if (argi < argc)
					precision = estrtonum(argv[argi++], 0, INT_MAX);
				else
					cooldown = 1;
				i++;
			} else {
				j = i;
				i += strspn(&format[i], "+-0123456789");
				if (j != i) {
					tmp = estrndup(format + j, i - j);
					precision = estrtonum(tmp, 0, INT_MAX);
					free(tmp);
				} else {
					precision = 0;
				}
			}
		}

		if (format[i] != '%') {
			if (argi < argc)
				arg = argv[argi++];
			else {
				arg = "";
				cooldown = 1;
			}
		} else {
			putchar('%');
			continue;
		}

		switch (format[i]) {
		case 'b':
#ifdef __human68k__
			if ((tmp = sjis_find_backslash_c(arg))) {
#else
			if ((tmp = strstr(arg, "\\c"))) {
#endif
				*tmp = 0;
				blen = unescape(arg);
				fwrite(arg, sizeof(*arg), blen, stdout);
				return 0;
			}
			blen = unescape(arg);
			fwrite(arg, sizeof(*arg), blen, stdout);
			break;
		case 'c':
			unescape(arg);
#ifdef __human68k__
			if (arg[0] != '\0') {
				if (is_sjis_lead((unsigned char)arg[0]) && arg[1] != '\0')
					fwrite(arg, 1, 2, stdout);
				else
					putchar((unsigned char)arg[0]);
			}
#else
			rarg = ereallocarray(NULL, utflen(arg) + 1, sizeof(*rarg));
			utftorunestr(arg, rarg);
			efputrune(rarg, stdout, "<stdout>");
			free(rarg);
#endif
			break;
		case 's':
			fmt = emalloc(sizeof("%*.*s") + nflags);
			sprintf(fmt, "%%%.*s*.*s", (int)nflags, &format[f]);
			printf(fmt, width, precision, arg);
			free(fmt);
			break;
		case 'd': case 'i': case 'o': case 'u': case 'x': case 'X':
			for (j = 0; isspace((unsigned char)arg[j]); j++);
			if (arg[j] == '\'' || arg[j] == '\"') {
				arg += j + 1;
				unescape(arg);
#ifdef __human68k__
				if (is_sjis_lead((unsigned char)arg[0]) && arg[1] != '\0')
					num = ((unsigned char)arg[0] << 8) | (unsigned char)arg[1];
				else
					num = (unsigned char)arg[0];
#else
				rarg = ereallocarray(NULL, utflen(arg) + 1, sizeof(*rarg));
				utftorunestr(arg, rarg);
				num = rarg[0];
				free(rarg);
#endif
			} else if (arg[0]) {
				errno = 0;
				if (format[i] == 'd' || format[i] == 'i')
					num = strtol(arg, &tmp, 0);
				else
					num = strtoul(arg, &tmp, 0);

				if (tmp == arg || *tmp != '\0') {
					ret = 1;
					weprintf("%%%c %s: conversion error\n",
					    format[i], arg);
				}
				if (errno == ERANGE) {
					ret = 1;
					weprintf("%%%c %s: out of range\n",
					    format[i], arg);
				}
			} else {
					num = 0;
			}
			fmt = emalloc(sizeof("%*.*ll#") + nflags);
			sprintf(fmt, "%%%.*s*.*ll%c", (int)nflags, &format[f], format[i]);
			printf(fmt, width, precision, num);
			free(fmt);
			break;
		case 'a': case 'A': case 'e': case 'E': case 'f': case 'F': case 'g': case 'G':
			fmt = emalloc(sizeof("%*.*#") + nflags);
			sprintf(fmt, "%%%.*s*.*%c", (int)nflags, &format[f], format[i]);
			dou = (strlen(arg) > 0) ? estrtod(arg) : 0;
			printf(fmt, width, precision, dou);
			free(fmt);
			break;
		case '\0':
			eprintf("Missing format specifier.\n");
		default:
			eprintf("Invalid format specifier '%c'.\n", format[i]);
		}
		if (argi >= argc)
			cooldown = 1;
	}

	return fshut(stdout, "<stdout>") | ret;
}
