/* See LICENSE file for copyright and license details. */
#include <limits.h>

#ifndef HOST_NAME_MAX
#define HOST_NAME_MAX _POSIX_HOST_NAME_MAX
#endif

#if !defined(PATH_MAX) && defined(__human68k__)
#define PATH_MAX 1024
#endif

#if !defined(SSIZE_MAX) && defined(__human68k__)
#define SSIZE_MAX LONG_MAX
#endif

#if !defined(_POSIX_PATH_MAX) && defined(__human68k__)
#define _POSIX_PATH_MAX 256
#endif

#if !defined(_POSIX_NAME_MAX) && defined(__human68k__)
#define _POSIX_NAME_MAX 14
#endif

#if !defined(NAME_MAX) && defined(__human68k__)
#define NAME_MAX 255
#endif

#ifdef __human68k__
#include <sys/stat.h>
int lstat(const char *path, struct stat *buf);
int chmod(const char *path, mode_t mode);
mode_t umask(mode_t mask);
char *x68_mkdtemp(char *template);
#define mkdtemp x68_mkdtemp
#endif
