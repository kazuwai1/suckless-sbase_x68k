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
x68_basename(char *path)
{
	static char dot[] = ".";
	static char root[] = "\\";
	char *p, *last_sep = NULL, *start;
	size_t len;

	if (!path || !*path)
		return dot;

	/* ドライブレター (A:) をスキップ */
	start = path;
	if (((path[0] >= 'A' && path[0] <= 'Z') ||
	     (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':') {
		start = path + 2;
		if (!*start)
			return dot;
	}

	/* 末尾の連続する区切り文字を Shift_JIS 安全に除去 */
	len = strlen(start);
	while (len > 0) {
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
		if (last_pos == 0) {
			/* ルート ("\" または "/") のみの場合 */
			root[0] = start[0];
			return root;
		}
		len = last_pos;
		start[len] = '\0';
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

	return last_sep ? last_sep + 1 : start;
}

static int
is_sjis_boundary(const char *s, size_t off)
{
	size_t i = 0;
	while (i < off && s[i] != '\0') {
		if (is_sjis_lead((unsigned char)s[i]) && s[i + 1] != '\0')
			i += 2;
		else
			i += 1;
	}
	return i == off;
}
#endif

static void
usage(void)
{
	eprintf("usage: %s path [suffix]\n", argv0);
}

int
main(int argc, char *argv[])
{
	ssize_t off;
	size_t slen;
	char *p = "";

	ARGBEGIN {
	default:
		usage();
	} ARGEND

	if (argc != 1 && argc != 2)
		usage();

	if (argv[0][0])
#ifdef __human68k__
		p = x68_basename(argv[0]);
#else
		p = basename(argv[0]);
#endif
	if (argc == 2 && (slen = strlen(argv[1])) > 0) {
		off = strlen(p) - slen;
#ifdef __human68k__
		if (off > 0 && is_sjis_boundary(p, (size_t)off) && !strcmp(p + off, argv[1]))
#else
		if (off > 0 && !strcmp(p + off, argv[1]))
#endif
			p[off] = '\0';
	}
	puts(p);

	return fshut(stdout, "<stdout>");
}
