/* See LICENSE file for copyright and license details. */
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

#ifdef __human68k__
static int
has_dir_sep(const char *s)
{
	while (*s) {
		unsigned char c = (unsigned char)*s;
		if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) {
			if (s[1] == '\0')
				break;
			s += 2;
		} else {
			if (c == '/' || c == '\\' || c == ':')
				return 1;
			s += 1;
		}
	}
	return 0;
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
	char *template = "tmXXXXXX", *pdir = NULL,
	     tmpdir[PATH_MAX], path[PATH_MAX];
#else
	char *template = "tmp.XXXXXXXXXX", *tmpdir = "", *pdir,
	     *p, path[PATH_MAX], tmp[PATH_MAX];
#endif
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

#ifdef __human68k__
	tmpdir[0] = '\0';
	if (!argc || pflag || tflag) {
		if (pflag && pdir && pdir[0] != '\0') {
			len = estrlcpy(tmpdir, pdir, sizeof(tmpdir));
			len = x68_trim_trailing_sep(tmpdir, len);
		} else {
			len = x68_get_tmpdir(tmpdir, sizeof(tmpdir), ".");
			if (len == 0)
				eprintf("tmpdir path too long\n");
		}
	}

	if (strcmp(tmpdir, ".") == 0)
		tmpdir[0] = '\0';

	len = estrlcpy(path, tmpdir, sizeof(path));
	if (len > 0 && !x68_ends_with_sep(path, len))
		estrlcat(path, "\\", sizeof(path));

	if (has_dir_sep(template)) {
		if (tflag && !pflag)
			eprintf("template must not contain directory separators in -t mode\n");
	}
#else
	if (!argc || pflag || tflag) {
		if ((p = getenv("TMPDIR")))
			tmpdir = p;
		else if (pflag)
			tmpdir = pdir;
		else
			tmpdir = "/tmp";
	}

	len = estrlcpy(path, tmpdir, sizeof(path));
	if (path[0] && path[len - 1] != '/')
		estrlcat(path, "/", sizeof(path));

	estrlcpy(tmp, template, sizeof(tmp));
	p = dirname(tmp);
	if (!(p[0] == '.' && p[1] == '\0')) {
		if (tflag && !pflag)
			eprintf("template must not contain directory separators in -t mode\n");
	}
#endif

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