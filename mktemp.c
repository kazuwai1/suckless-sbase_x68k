/* See LICENSE file for copyright and license details. */
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

#ifdef __human68k__
static int
ends_with_sep(const char *s, size_t len)
{
	size_t i = 0;
	int last_is_sep = 0;

	while (i < len) {
		unsigned char c = (unsigned char)s[i];
		if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) {
			last_is_sep = 0;
			i += 2;
		} else {
			last_is_sep = (c == '/' || c == '\\' || c == ':');
			i += 1;
		}
	}
	return last_is_sep;
}
#endif

static void
usage(void)
{
	eprintf("usage: %s [-dqtu] [-p directory] [template]\n", argv0);
}

int
main(int argc, char *argv[])
{
	int dflag = 0, pflag = 0, qflag = 0, tflag = 0, uflag = 0, fd;
#ifdef __human68k__
	char *template = "tmXXXXXX", *tmpdir = "", *pdir,
#else
	char *template = "tmp.XXXXXXXXXX", *tmpdir = "", *pdir,
#endif
	     *p, path[PATH_MAX], tmp[PATH_MAX];
	size_t len;

	ARGBEGIN {
	case 'd':
		dflag = 1;
		break;
	case 'p':
		pflag = 1;
		pdir = EARGF(usage());
		break;
	case 'q':
		qflag = 1;
		break;
	case 't':
		tflag = 1;
		break;
	case 'u':
		uflag = 1;
		break;
	default:
		usage();
	} ARGEND

	if (argc > 1)
		usage();
	else if (argc == 1)
		template = argv[0];

	if (!argc || pflag || tflag) {
		if ((p = getenv("TMPDIR")))
			tmpdir = p;
#ifdef __human68k__
		else if ((p = getenv("TEMP")))
			tmpdir = p;
		else if ((p = getenv("TMP")))
			tmpdir = p;
		else if (pflag)
			tmpdir = pdir;
		else
			tmpdir = "";
#else
		else if (pflag)
			tmpdir = pdir;
		else
			tmpdir = "/tmp";
#endif
	}

#ifdef __human68k__
	if (strcmp(tmpdir, ".") == 0)
		tmpdir = "";
#endif
	len = estrlcpy(path, tmpdir, sizeof(path));
#ifdef __human68k__
	if (len > 0 && !ends_with_sep(path, len))
		estrlcat(path, "\\", sizeof(path));
#else
	if (path[0] && path[len - 1] != '/')
		estrlcat(path, "/", sizeof(path));
#endif

	estrlcpy(tmp, template, sizeof(tmp));
	p = dirname(tmp);
	if (!(p[0] == '.' && p[1] == '\0')) {
		if (tflag && !pflag)
			eprintf("template must not contain directory separators in -t mode\n");
	}
	estrlcat(path, template, sizeof(path));

	if (dflag) {
		if (!mkdtemp(path)) {
			if (!qflag)
				eprintf("mkdtemp %s:", path);
			return 1;
		}
	} else {
		if ((fd = mkstemp(path)) < 0) {
			if (!qflag)
				eprintf("mkstemp %s:", path);
			return 1;
		}
		if (close(fd))
			eprintf("close %s:", path);
	}
	if (uflag) {
#ifdef __human68k__
		if (dflag)
			rmdir(path);
		else
			unlink(path);
#else
		unlink(path);
#endif
	}
	puts(path);

	efshut(stdout, "<stdout>");
	return 0;
}
