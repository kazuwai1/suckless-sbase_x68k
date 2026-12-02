/* See LICENSE file for copyright and license details. */
#include <sys/stat.h>
#include <sys/types.h>

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

static int aflag;

#ifdef __human68k__
static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

static int
has_path_sep(const char *s)
{
	size_t i = 0;

	while (s[i]) {
		unsigned char c = (unsigned char)s[i];
		if (is_sjis_lead(c) && s[i + 1]) {
			i += 2;
		} else {
			if (c == '/' || c == '\\' || c == ':')
				return 1;
			i += 1;
		}
	}
	return 0;
}

static int
ends_with_sep(const char *s)
{
	size_t i = 0;
	int last_is_sep = 0;

	while (s[i]) {
		unsigned char c = (unsigned char)s[i];
		if (is_sjis_lead(c) && s[i + 1]) {
			last_is_sep = 0;
			i += 2;
		} else {
			last_is_sep = (c == '/' || c == '\\' || c == ':');
			i += 1;
		}
	}
	return last_is_sep;
}

static int
canexec_path(const char *path)
{
	struct stat st;

	if (stat(path, &st) < 0 || !S_ISREG(st.st_mode))
		return 0;
	return 1;
}

static int
has_extension(const char *name)
{
	const char *p = name, *dot = NULL;

	while (*p) {
		unsigned char c = (unsigned char)*p;
		if (is_sjis_lead(c) && p[1] != '\0') {
			p += 2;
		} else {
			if (*p == '/' || *p == '\\' || *p == ':')
				dot = NULL;
			else if (*p == '.')
				dot = p;
			p++;
		}
	}
	return dot != NULL;
}

static int
try_dir_and_name(const char *dir, const char *name)
{
	static const char *exts_with_dot[] = { "", NULL };
	static const char *exts_no_dot[]   = { ".r", ".z", ".x", ".bat", NULL };
	const char **exts;
	char full[PATH_MAX];
	size_t base_len;
	int k, found = 0;

	if (dir && *dir) {
		estrlcpy(full, dir, sizeof(full));
		if (!ends_with_sep(full))
			estrlcat(full, "\\", sizeof(full));
		estrlcat(full, name, sizeof(full));
	} else {
		estrlcpy(full, name, sizeof(full));
	}

	exts = has_extension(name) ? exts_with_dot : exts_no_dot;
	base_len = strlen(full);
	for (k = 0; exts[k]; k++) {
		full[base_len] = '\0';
		estrlcat(full, exts[k], sizeof(full));
		if (canexec_path(full)) {
			puts(full);
			found = 1;
			if (!aflag)
				return 1;
		}
	}
	return found;
}

static int
which(const char *path, const char *name)
{
	char *ptr, *p;
	size_t i, len;
	int found = 0;

	if (has_path_sep(name))
		return try_dir_and_name("", name);

	/* カレントディレクトリを最初に検索 */
	if (try_dir_and_name("", name)) {
		found = 1;
		if (!aflag)
			return 1;
	}

	ptr = p = enstrdup(3, path);
	len = strlen(p);
	for (i = 0; i < len + 1; i++) {
		if (ptr[i] != ';' && ptr[i] != '\0')
			continue;
		ptr[i] = '\0';
		if (*p && strcmp(p, ".") != 0) {
			if (try_dir_and_name(p, name)) {
				found = 1;
				if (!aflag)
					break;
			}
		}
		p = ptr + i + 1;
	}
	free(ptr);

	return found;
}
#else
static int
canexec(int fd, const char *name)
{
	struct stat st;

	if (fstatat(fd, name, &st, 0) < 0 || !S_ISREG(st.st_mode))
		return 0;
	return faccessat(fd, name, X_OK, AT_EACCESS) == 0;
}

static int
which(const char *path, const char *name)
{
	char *ptr, *p;
	size_t i, len;
	int dirfd, found = 0;

	if (strchr(name, '/')) {
		found = canexec(AT_FDCWD, name);
		if (found)
			puts(name);
		return found;
	}

	ptr = p = enstrdup(3, path);
	len = strlen(p);
	for (i = 0; i < len + 1; i++) {
		if (ptr[i] != ':' && ptr[i] != '\0')
			continue;
		ptr[i] = '\0';
		if ((dirfd = open(p, O_RDONLY)) >= 0) {
			if (canexec(dirfd, name)) {
				found = 1;
				fputs(p, stdout);
				if (i && ptr[i - 1] != '/')
					fputc('/', stdout);
				puts(name);
			}
			close(dirfd);
			if (!aflag && found)
				break;
		}
		p = ptr + i + 1;
	}
	free(ptr);

	return found;
}
#endif

static void
usage(void)
{
	eprintf("usage: %s [-a] name ...\n", argv0);
}

int
main(int argc, char *argv[])
{
	char *path;
	int found = 0, foundall = 1;

	ARGBEGIN {
	case 'a':
		aflag = 1;
		break;
	default:
		usage();
	} ARGEND

	if (!argc)
		usage();

#ifdef __human68k__
	if (!(path = getenv("PATH")) && !(path = getenv("path")))
		path = "";
#else
	if (!(path = getenv("PATH")))
		enprintf(3, "$PATH is not set\n");
#endif

	for (; *argv; argc--, argv++) {
		if (which(path, *argv)) {
			found = 1;
		} else {
			weprintf("%s: not an external command\n", *argv);
			foundall = 0;
		}
	}

	return found ? foundall ? 0 : 1 : 2;
}