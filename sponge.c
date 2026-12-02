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
	char tmp[PATH_MAX];
	const char *tmpdir;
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
	tmpdir = getenv("TEMP");
	if (!tmpdir || !*tmpdir)
		tmpdir = getenv("TMP");
	if (tmpdir && *tmpdir) {
		len = strlen(tmpdir);
		if (tmpdir[len - 1] == '/' || tmpdir[len - 1] == '\\' || tmpdir[len - 1] == ':')
			snprintf(tmp, sizeof(tmp), "%ssponge-XXXXXX", tmpdir);
		else
			snprintf(tmp, sizeof(tmp), "%s\\sponge-XXXXXX", tmpdir);
	} else {
		strcpy(tmp, "sponge-XXXXXX");
	}
#endif

	if ((tmpfd = mkstemp(tmp)) < 0)
		eprintf("mkstemp:");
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
	if (lseek(tmpfd, 0, SEEK_SET) < 0)
		eprintf("lseek:");

	if ((fd = creat(argv[0], 0666)) < 0)
		eprintf("creat %s:", argv[0]);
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
