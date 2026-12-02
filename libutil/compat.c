/* See LICENSE file for copyright and license details. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>

#ifdef __human68k__

int
lstat(const char *path, struct stat *buf)
{
	return stat(path, buf);
}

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

/*
 * Shift-JIS 対応のパス解析ヘルパー:
 * 1. 先頭のドライブレター ("A:") を分離
 * 2. 末尾の連続するセパレータをマルチバイト安全に除去
 * 3. 残った部分から最後のセパレータ位置（開始・末尾）を特定
 */
static void
scan_path_sjis(char *path, char **out_base, int *out_has_drv,
               int *out_only_sep, char **out_last_sep_start,
               char **out_last_sep_char)
{
	char *base = path;
	char *p, *trim_end;
	char *cur_sep_start = NULL, *last_sep_start = NULL, *last_sep_char = NULL;
	int has_drv = 0, in_sep = 0;

	if (path[0] && path[1] == ':') {
		has_drv = 1;
		base = path + 2;
	}

	*out_base = base;
	*out_has_drv = has_drv;
	*out_only_sep = 0;
	*out_last_sep_start = NULL;
	*out_last_sep_char = NULL;

	if (!*base)
		return;

	/* 末尾のセパレータを除いた終端位置を先頭走査で求める */
	trim_end = base;
	p = base;
	while (*p) {
		if (is_sjis_lead((unsigned char)*p) && p[1] != '\0') {
			p += 2;
			trim_end = p;
		} else if (is_sep(*p)) {
			p++;
		} else {
			p++;
			trim_end = p;
		}
	}

	if (trim_end == base) {
		*out_only_sep = 1;
		return;
	}
	*trim_end = '\0';

	/* 最後のセパレータ群の開始位置と最後のセパレータ文字を特定 */
	p = base;
	while (*p) {
		if (is_sjis_lead((unsigned char)*p) && p[1] != '\0') {
			in_sep = 0;
			p += 2;
		} else if (is_sep(*p)) {
			if (!in_sep) {
				cur_sep_start = p;
				in_sep = 1;
			}
			last_sep_start = cur_sep_start;
			last_sep_char = p;
			p++;
		} else {
			in_sep = 0;
			p++;
		}
	}

	*out_last_sep_start = last_sep_start;
	*out_last_sep_char = last_sep_char;
}

char *
basename(char *path)
{
	static char dot[] = ".";
	static char slash[] = "/";
	char *base, *last_sep_start, *last_sep_char;
	int has_drv, only_sep;

	if (!path || !*path)
		return dot;

	scan_path_sjis(path, &base, &has_drv, &only_sep,
	               &last_sep_start, &last_sep_char);

	if (!*base)
		return dot;
	if (only_sep) {
		slash[0] = *base;
		return slash;
	}
	if (last_sep_char)
		return last_sep_char + 1;
	return base;
}

char *
dirname(char *path)
{
	static char dot[] = ".";
	static char slash[] = "/";
	static char drv_dot[] = "A:.";
	static char drv_slash[] = "A:/";
	char *base, *last_sep_start, *last_sep_char;
	int has_drv, only_sep;

	if (!path || !*path)
		return dot;

	scan_path_sjis(path, &base, &has_drv, &only_sep,
	               &last_sep_start, &last_sep_char);

	if (!*base) {
		if (has_drv) {
			drv_dot[0] = path[0];
			return drv_dot;
		}
		return dot;
	}
	if (only_sep || last_sep_start == base) {
		if (has_drv) {
			drv_slash[0] = path[0];
			drv_slash[2] = *base;
			return drv_slash;
		}
		slash[0] = *base;
		return slash;
	}
	if (last_sep_start) {
		*last_sep_start = '\0';
		return path;
	}
	if (has_drv) {
		drv_dot[0] = path[0];
		return drv_dot;
	}
	return dot;
}

int
chmod(const char *path, mode_t mode)
{
	(void)path;
	(void)mode;
	return 0;
}

mode_t
umask(mode_t mask)
{
	(void)mask;
	return 0022;
}

int
faccessat(int dirfd, const char *pathname, int mode, int flags)
{
	struct stat st;

	(void)dirfd;
	(void)flags;
	if (stat(pathname, &st) < 0)
		return -1;
	if ((mode & W_OK) && !(st.st_mode & S_IWUSR)) {
		errno = EACCES;
		return -1;
	}
	return 0;
}

ssize_t
getline(char **lineptr, size_t *n, FILE *stream)
{
	size_t pos = 0;
	int c;
	char *new_ptr;

	if (!lineptr || !n || !stream) {
		errno = EINVAL;
		return -1;
	}
	if (!*lineptr || *n == 0) {
		*n = 128;
		*lineptr = malloc(*n);
		if (!*lineptr)
			return -1;
	}
	while ((c = fgetc(stream)) != EOF) {
		if (pos + 2 > *n) {
			size_t new_size = *n * 2;
			new_ptr = realloc(*lineptr, new_size);
			if (!new_ptr)
				return -1;
			*lineptr = new_ptr;
			*n = new_size;
		}
		(*lineptr)[pos++] = (char)c;
		if (c == '\n')
			break;
	}
	if (pos == 0)
		return -1;
	(*lineptr)[pos] = '\0';
	return (ssize_t)pos;
}

char *
x68_mkdtemp(char *template)
{
	static const char chars[] =
		"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
	static unsigned int seed = 0;
	size_t len;
	char *p;
	int attempt, i;

	if (!template) {
		errno = EINVAL;
		return NULL;
	}
	len = strlen(template);
	if (len < 6 || strcmp(template + len - 6, "XXXXXX") != 0) {
		errno = EINVAL;
		return NULL;
	}

	if (seed == 0)
		seed = (unsigned int)time(NULL) ^ (unsigned int)getpid();

	p = template + len - 6;
	for (attempt = 0; attempt < 1000; attempt++) {
		for (i = 0; i < 6; i++) {
			seed = seed * 1103515245U + 12345U;
			p[i] = chars[(seed >> 16) % (sizeof(chars) - 1)];
		}
		if (mkdir(template, 0700) == 0)
			return template;
		if (errno != EEXIST)
			return NULL;
	}

	errno = EEXIST;
	return NULL;
}

#endif
