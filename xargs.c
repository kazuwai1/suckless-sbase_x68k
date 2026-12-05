/* See LICENSE file for copyright and license details. */
#ifndef __human68k__
#include <sys/wait.h>
#else
#include "spawn.h"
#endif

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "util.h"

#define NARGS 10000

static int inputc(void);
static void fillargbuf(int);
static int eatspace(void);
static int parsequote(int);
#ifndef __human68k__
static int parseescape(void);
#endif
static char *poparg(void);
static void waitchld(int);
static void spawn(void);

static size_t argbsz;
static size_t argbpos;
static size_t maxargs;
#ifndef __human68k__
static size_t curprocs;
#endif
static size_t maxprocs = 1;
static int    nerrors;
static int    nulflag, nflag, pflag, rflag, tflag, xflag, Iflag;
static char  *argb;
static char  **cmd;
static char  *eofstr;

#ifdef __human68k__
static char  *inbuf;
static size_t inlen;
static size_t inpos;

static void
slurp_stdin(void)
{
	size_t cap = 4096;
	int ch;

	inbuf = emalloc(cap);
	inlen = 0;
	inpos = 0;
	while ((ch = getc(stdin)) != EOF) {
		if (inlen >= cap) {
			cap *= 2;
			inbuf = erealloc(inbuf, cap);
		}
		inbuf[inlen++] = (char)ch;
	}
	if (ferror(stdin))
		eprintf("getc <stdin>:");
}

static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}
#endif

static int
inputc(void)
{
#ifdef __human68k__
	if (inpos >= inlen)
		return EOF;
	return (unsigned char)inbuf[inpos++];
#else
	int ch;

	ch = getc(stdin);
	if (ch == EOF && ferror(stdin))
		eprintf("getc <stdin>:");

	return ch;
#endif
}

static void
fillargbuf(int ch)
{
	if (argbpos >= argbsz) {
		argbsz = argbpos == 0 ? 1 : argbsz * 2;
		argb = erealloc(argb, argbsz);
	}
	argb[argbpos] = ch;
}

static int
eatspace(void)
{
	int ch;

	while ((ch = inputc()) != EOF) {
#ifdef __human68k__
		if (nulflag || !(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r')) {
			inpos--;
			return ch;
		}
#else
		if (nulflag || !(ch == ' ' || ch == '\t' || ch == '\n')) {
			ungetc(ch, stdin);
			return ch;
		}
#endif
	}
	return -1;
}

static int
parsequote(int q)
{
	int ch;

	while ((ch = inputc()) != EOF) {
#ifdef __human68k__
		if (is_sjis_lead((unsigned char)ch)) {
			int ch2 = inputc();
			fillargbuf(ch);
			argbpos++;
			if (ch2 != EOF && ch2 != '\n' && ch2 != '\r') {
				fillargbuf(ch2);
				argbpos++;
			}
			continue;
		}
		if (ch == '\r')
			continue;
#endif
		if (ch == q)
			return 0;
		if (ch != '\n') {
			fillargbuf(ch);
			argbpos++;
		}
	}

	return -1;
}

#ifndef __human68k__
static int
parseescape(void)
{
	int ch;

	if ((ch = inputc()) != EOF) {
		fillargbuf(ch);
		argbpos++;
		return ch;
	}

	return -1;
}
#endif

static char *
poparg(void)
{
	int ch;

	argbpos = 0;
	if (eatspace() < 0)
		return NULL;
	while ((ch = inputc()) != EOF) {
		/* NUL separator: no escaping */
		if (nulflag) {
			if (ch == '\0')
				goto out;
			else
				goto fill;
		}

#ifdef __human68k__
		if (is_sjis_lead((unsigned char)ch)) {
			int ch2 = inputc();
			fillargbuf(ch);
			argbpos++;
			if (ch2 != EOF) {
				fillargbuf(ch2);
				argbpos++;
			}
			continue;
		}
#endif

		switch (ch) {
		case ' ':
		case '\t':
			if (Iflag)
				goto fill;
#ifdef __human68k__
		case '\r':
#endif
		case '\n':
			goto out;
		case '\'':
			if (parsequote('\'') < 0)
				eprintf("unterminated single quote\n");
			break;
		case '\"':
			if (parsequote('\"') < 0)
				eprintf("unterminated double quote\n");
			break;
#ifndef __human68k__
		case '\\':
			if (parseescape() < 0)
				eprintf("backslash at EOF\n");
			break;
#endif
		default:
		fill:
			fillargbuf(ch);
			argbpos++;
			break;
		}
	}
out:
	fillargbuf('\0');

	return (eofstr && !strcmp(argb, eofstr)) ? NULL : argb;
}

static void
waitchld(int waitall)
{
#ifdef __human68k__
	(void)waitall;
#else
	pid_t pid;
	int status;

	while ((pid = waitpid(-1, &status, !waitall && curprocs < maxprocs ?
	       WNOHANG : 0)) > 0) {
	       curprocs--;

		if (WIFEXITED(status)) {
			if (WEXITSTATUS(status) == 255)
				exit(124);
			if (WEXITSTATUS(status) == 127 ||
			    WEXITSTATUS(status) == 126)
				exit(WEXITSTATUS(status));
			if (WEXITSTATUS(status))
				nerrors++;
		}
		if (WIFSIGNALED(status))
			exit(125);
	}
	if (pid == -1 && errno != ECHILD)
		eprintf("waitpid:");
#endif
}

static int
prompt(void)
{
	FILE *fp;
	int ch, ret;

#ifdef __human68k__
	if (!(fp = fopen("CON", "r")))
#else
	if (!(fp = fopen("/dev/tty", "r")))
#endif
		return -1;

	fputs("?...", stderr);
	fflush(stderr);

	ch = fgetc(fp);
	ret = (ch == 'y' || ch == 'Y');
	if (ch != EOF && ch != '\n') {
		while ((ch = fgetc(fp)) != EOF) {
			if (ch == '\n')
				break;
		}
	}

	fclose(fp);

	return ret;
}

static void
spawn(void)
{
	int savederrno;
	int first = 1;
	char **p;

	if (pflag || tflag) {
		for (p = cmd; *p; p++) {
			if (!first)
				fputc(' ', stderr);
			fputs(*p, stderr);
			first = 0;
		}
		if (pflag) {
			switch (prompt()) {
			case -1: break; /* error */
			case 0: return; /* no */
			case 1: goto dospawn; /* yes */
			}
		}
		fputc('\n', stderr);
		fflush(stderr);
	}

dospawn:
#ifdef __human68k__
	{
		int rc, status;
		fflush(stdout);
		fflush(stderr);
		rc = spawnvp(P_WAIT, *cmd, cmd);
		if (rc < 0) {
			savederrno = errno;
			weprintf("spawnvp %s:", *cmd);
			exit(126 + (savederrno == ENOENT));
		}
		status = rc & 0xff;
		if (status == 255)
			exit(124);
		if (status == 127 || status == 126)
			exit(status);
		if (status)
			nerrors++;
	}
#else
	switch (fork()) {
	case -1:
		eprintf("fork:");
	case 0:
		execvp(*cmd, cmd);
		savederrno = errno;
		weprintf("execvp %s:", *cmd);
		_exit(126 + (savederrno == ENOENT));
	}
	curprocs++;
	waitchld(0);
#endif
}

static void
usage(void)
{
	eprintf("usage: %s [-0prtx] [-E eofstr] [-n num] [-P maxprocs] [-s num] "
	        "[cmd [arg ...]]\n", argv0);
}

int
main(int argc, char *argv[])
{
	int ret = 0, leftover = 0, i, j;
	size_t argsz, argmaxsz;
	size_t arglen, a;
	char *arg = "";
	char *replstr = NULL;

#ifdef __human68k__
	argmaxsz = 8192;
#else
	if ((argmaxsz = sysconf(_SC_ARG_MAX)) == (size_t)-1)
		argmaxsz = _POSIX_ARG_MAX;
	/* Leave some room for environment variables */
	argmaxsz -= 4096;
#endif
	cmd = emalloc(NARGS * sizeof(*cmd));

	ARGBEGIN {
	case '0':
		nulflag = 1;
		break;
	case 'n':
		nflag = 1;
		maxargs = estrtonum(EARGF(usage()), 1, MIN(SIZE_MAX, LLONG_MAX));
		break;
	case 'p':
		pflag = 1;
		break;
	case 'r':
		rflag = 1;
		break;
	case 's':
		argmaxsz = estrtonum(EARGF(usage()), 1, MIN(SIZE_MAX, LLONG_MAX));
		break;
	case 't':
		tflag = 1;
		break;
	case 'x':
		xflag = 1;
		break;
	case 'E':
		eofstr = EARGF(usage());
		break;
	case 'I':
		Iflag = 1;
		xflag = 1;
		nflag = 1;
		maxargs = 1;
		replstr = EARGF(usage());
		break;
	case 'P':
		maxprocs = estrtonum(EARGF(usage()), 1, MIN(SIZE_MAX, LLONG_MAX));
		break;
	default:
		usage();
	} ARGEND

#ifdef __human68k__
	slurp_stdin();
#endif

	do {
		argsz = 0; i = 0; a = 0;
		if (argc) {
			for (; i < argc; i++) {
				cmd[i] = estrdup(argv[i]);
				argsz += strlen(cmd[i]) + 1;
			}
		} else {
#ifdef __human68k__
			cmd[i] = estrdup("echo");
			argsz += strlen("echo") + 1;
#else
			cmd[i] = estrdup("/bin/echo");
			argsz += strlen("/bin/echo") + 1;
#endif
			i++;
		}
		while (leftover || (arg = poparg())) {
			arglen = strlen(arg);
			if (argsz + arglen >= argmaxsz || i >= NARGS - 1) {
				if (xflag || arglen >= argmaxsz || leftover)
					eprintf("insufficient argument space\n");
				leftover = 1;
				break;
			}

			if (!Iflag) {
				cmd[i] = estrdup(arg);
				argsz += arglen + 1;
				i++;
			} else {
				for (j = 1; j < i; j++) {
					char *p = cmd[j];
					argsz -= strlen(cmd[j]);
					strnsubst(&cmd[j], replstr, arg, 255);
					argsz += strlen(cmd[j]);
					free(p);
				}
			}

			a++;
			leftover = 0;
			if (nflag && a >= maxargs)
				break;
		}
		cmd[i] = NULL;
		if (a >= maxargs && nflag)
			spawn();
		else if (!a || (i == 1 && rflag))
			;
		else
			spawn();
		for (; i >= 0; i--)
			free(cmd[i]);
	} while (arg);

	free(argb);
#ifdef __human68k__
	free(inbuf);
#endif

	waitchld(1);

#ifdef __human68k__
	if (nerrors || fshut(stdout, "<stdout>"))
#else
	if (nerrors || (fshut(stdin, "<stdin>") | fshut(stdout, "<stdout>")))
#endif
		ret = 123;

	return ret;
}
