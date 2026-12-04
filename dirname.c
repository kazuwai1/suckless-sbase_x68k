/* See LICENSE file for copyright and license details. */
#include <libgen.h>
#include <stdio.h>
#include <string.h>

#include "util.h"

#ifdef __human68k__
static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

static char *
x68_dirname(char *path)
{
	static char dot[] = ".";
	static char drv_dot[4] = "A:.";
	char *p, *last_sep = NULL, *start;
	size_t len;
	int has_drive = 0;

	if (!path || !*path)
		return dot;

	start = path;
	if (((path[0] >= 'A' && path[0] <= 'Z') ||
	     (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':') {
		has_drive = 1;
		start = path + 2;
		if (!*start) {
			drv_dot[0] = path[0];
			return drv_dot;
		}
	}

	/* 末尾の連続する区切り文字を除去（ルート直下の1文字は残す） */
	len = strlen(start);
	while (len > 1) {
		size_t pos = 0, last_pos = 0;
		int last_is_sep = 0;
		while (pos < len) {
			unsigned char c = (unsigned char)start[pos];
			last_pos = pos;
			if (is_sjis_lead(c) && pos + 1 < len) {
				last_is_sep = 0;
				pos += 2;
			} else {
				last_is_sep = (c == '/' || c == '\\');
				pos += 1;
			}
		}
		if (!last_is_sep)
			break;
		len = last_pos;
		start[len] = '\0';
	}

	/* ルートのみ ("\" または "/" または "A:\" 等) */
	if (len == 1 && (start[0] == '/' || start[0] == '\\')) {
		start[1] = '\0';
		return path;
	}

	/* 最後の区切り文字を探す */
	for (p = start; *p; ) {
		unsigned char c = (unsigned char)*p;
		if (is_sjis_lead(c) && p[1] != '\0') {
			p += 2;
		} else {
			if (c == '/' || c == '\\')
				last_sep = p;
			p += 1;
		}
	}

	if (!last_sep) {
		if (has_drive) {
			drv_dot[0] = path[0];
			return drv_dot;
		}
		return dot;
	}

	/* 区切り文字の連続を削る（先頭のルート区切りは1文字残す） */
	{
		char *sep_run_start = NULL;
		for (p = start; p <= last_sep; ) {
			unsigned char c = (unsigned char)*p;
			if (is_sjis_lead(c) && p[1] != '\0') {
				sep_run_start = NULL;
				p += 2;
			} else if (c == '/' || c == '\\') {
				if (!sep_run_start)
					sep_run_start = p;
				p += 1;
			} else {
				sep_run_start = NULL;
				p += 1;
			}
		}
		if (sep_run_start)
			last_sep = sep_run_start;
	}

	if (last_sep == start)
		last_sep[1] = '\0';
	else
		*last_sep = '\0';
	
	return path;
}
#endif

static void
usage(void)
{
	eprintf("usage: %s path\n", argv0);
}

int
main(int argc, char *argv[])
{
	ARGBEGIN {
	default:
		usage();
	} ARGEND

	if (argc != 1)
		usage();

#ifdef __human68k__
	puts(x68_dirname(argv[0]));
#else
	puts(dirname(argv[0]));
#endif

	return fshut(stdout, "<stdout>");
}
