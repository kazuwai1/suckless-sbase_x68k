/* See LICENSE file for copyright and license details. */
#include <sys/stat.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

#define PORTABLE_CHARACTER_SET "0123456789._-qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM"
/* If your system supports more other characters, but not all non-NUL characters, define SYSTEM_CHARACTER_SET. */

static int most = 0;
static int extra = 0;

#ifdef __human68k__
static int
is_sep(char c)
{
	return c == '/' || c == '\\';
}

static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

static const char *
skip_drive(const char *path)
{
	if (((path[0] >= 'A' && path[0] <= 'Z') ||
	     (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':')
		return path + 2;
	return path;
}
#endif

static int
pathchk(char *filename)
{
	char *invalid, *invalid_end, *p, *q;
	const char *character_set;
	size_t len, maxlen;
	struct stat st;

	/* Empty? */
	if (extra && !*filename)
		eprintf("empty filename\n");

#ifdef __human68k__
	{
		const char *body = skip_drive(filename);
		const char *s;

		/* Leading hyphen? */
		if (extra) {
			if (*body == '-')
				eprintf("%s: leading '-' in component of filename\n", filename);
			for (s = body; *s; ) {
				if (is_sjis_lead((unsigned char)*s) && s[1] != '\0') {
					s += 2;
				} else if (is_sep(*s)) {
					if (s[1] == '-')
						eprintf("%s: leading '-' in component of filename\n", filename);
					s++;
				} else {
					s++;
				}
			}
		}

		/* Nonportable character? */
#ifdef SYSTEM_CHARACTER_SET
		character_set = "/\\" SYSTEM_CHARACTER_SET;
#else
		character_set = 0;
#endif
		if (most)
			character_set = "/\\" PORTABLE_CHARACTER_SET;
		if (character_set) {
			for (s = body; *s; ) {
				if (is_sjis_lead((unsigned char)*s) && s[1] != '\0') {
					p = estrdup(filename);
					p[(s - filename) + 2] = '\0';
					eprintf("%s: nonportable character '%s'\n",
					        filename, p + (s - filename));
				}
				if (!strchr(character_set, *s)) {
					p = estrdup(filename);
					p[(s - filename) + 1] = '\0';
					eprintf("%s: nonportable character '%s'\n",
					        filename, p + (s - filename));
				}
				s++;
			}
		}

		/* Symlink error? Non-searchable directory? */
		if (lstat(filename, &st) && errno != ENOENT)
			eprintf("%s:", filename);

		/* Too long pathname? */
		maxlen = most ? _POSIX_PATH_MAX : PATH_MAX;
		if (strlen(filename) >= maxlen)
			eprintf("%s: is longer than %zu bytes\n", filename, maxlen);

		/* Too long component? */
		maxlen = most ? _POSIX_NAME_MAX : NAME_MAX;
		s = body;
		while (*s) {
			const char *comp_start;
			while (*s && is_sep(*s))
				s++;
			if (!*s)
				break;
			comp_start = s;
			while (*s && !is_sep(*s)) {
				if (is_sjis_lead((unsigned char)*s) && s[1] != '\0')
					s += 2;
				else
					s++;
			}
			len = (size_t)(s - comp_start);
			if (len > maxlen)
				eprintf("%s: includes component longer than %zu bytes\n",
				        filename, maxlen);
		}
	}
	(void)invalid;
	(void)invalid_end;
	(void)q;
#else
	/* Leading hyphen? */
	if (extra && ((*filename == '-') || strstr(filename, "/-")))
		eprintf("%s: leading '-' in component of filename\n", filename);

	/* Nonportable character? */
#ifdef SYSTEM_CHARACTER_SET
	character_set = "/"SYSTEM_CHARACTER_SET;
#else
	character_set = 0;
#endif
	if (most)
		character_set = "/"PORTABLE_CHARACTER_SET;
	if (character_set && *(invalid = filename + strspn(filename, character_set))) {
		for (invalid_end = invalid + 1; *invalid_end & 0x80; invalid_end++);
		p = estrdup(filename);
		*invalid_end = 0;
		eprintf("%s: nonportable character '%s'\n", p, invalid);
	}

	/* Symlink error? Non-searchable directory? */
	if (lstat(filename, &st) && errno != ENOENT) {
		/* lstat rather than stat, so that if filename is a bad symlink, but
		 * all parents are OK, no error will be detected. */
		eprintf("%s:", filename);
	}

	/* Too long pathname? */
	maxlen = most ? _POSIX_PATH_MAX : PATH_MAX;
	if (strlen(filename) >= maxlen)
		eprintf("%s: is longer than %zu bytes\n", filename, maxlen);

	/* Too long component? */
	maxlen = most ? _POSIX_NAME_MAX : NAME_MAX;
	for (p = filename; p; p = q) {
		q = strchr(p, '/');
		len = q ? (size_t)(q++ - p) : strlen(p);
		if (len > maxlen)
			eprintf("%s: includes component longer than %zu bytes\n",
			         filename, maxlen);
	}
#endif

	return 0;
}

static void
usage(void)
{
	eprintf("usage: %s [-pP] filename...\n", argv0);
}

int
main(int argc, char *argv[])
{
	int ret = 0;

	ARGBEGIN {
	case 'p':
		most = 1;
		break;
	case 'P':
		extra = 1;
		break;
	default:
		usage();
	} ARGEND

	if (!argc)
		usage();

	for (; argc--; argv++)
		ret |= pathchk(*argv);

	return ret;
}
