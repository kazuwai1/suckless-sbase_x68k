/* See LICENSE file for copyright and license details. */
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

static void
usage(void)
{
	eprintf("usage: %s file\n", argv0);
}

int
main(int argc, char *argv[])
{
#ifdef __human68k__
	char tmpdir[PATH_MAX];
	char tmp[PATH_MAX];
	size_t len;
#else
	char tmp[] = "/tmp/sponge-XXXXXX";
#endif
	int fd, tmpfd;

	ARGBEGIN {
	default:
		usage();
	} ARGEND

	if (argc != 1)
		usage();

#ifdef __human68k__
	len = x68_get_tmpdir(tmpdir, sizeof(tmpdir), ".");
	if (len == 0)
		eprintf("tmpdir path too long\n");

	if (strcmp(tmpdir, ".") == 0) {
		estrlcpy(tmp, "spXXXXXX", sizeof(tmp));
	} else {
		estrlcpy(tmp, tmpdir, sizeof(tmp));
		if (!x68_ends_with_sep(tmp, len))
			estrlcat(tmp, "\\", sizeof(tmp));
		estrlcat(tmp, "spXXXXXX", sizeof(tmp));
	}
#endif

	if ((tmpfd = mkstemp(tmp)) < 0)
		eprintf("mkstemp %s:", tmp);
#ifndef __human68k__
	unlink(tmp);
#endif
	if (concat(0, "<stdin>", tmpfd, "<tmpfile>") < 0) {
#ifdef __human68k__
		close(tmpfd);
		unlink(tmp);
#endif
		return 1;
	}
	if (lseek(tmpfd, 0, SEEK_SET) < 0) {
#ifdef __human68k__
		close(tmpfd);
		unlink(tmp);
#endif
		eprintf("lseek:");
	}

	if ((fd = creat(argv[0], 0666)) < 0) {
#ifdef __human68k__
		close(tmpfd);
		unlink(tmp);
#endif
		eprintf("creat %s:", argv[0]);
	}
	if (concat(tmpfd, "<tmpfile>", fd, argv[0]) < 0) {
#ifdef __human68k__
		close(tmpfd);
		close(fd);
		unlink(tmp);
#endif
		return 1;
	}

#ifdef __human68k__
	close(tmpfd);
	close(fd);
	unlink(tmp);
#endif

	return 0;
}
