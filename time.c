/* See LICENSE file for copyright and license details. */
#ifdef __human68k__
#include <x68k/iocs.h>
#include "spawn.h"
#else
#include <sys/times.h>
#include <sys/wait.h>
#endif

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

#include "util.h"

static void
usage(void)
{
	eprintf("usage: %s [-p] cmd [arg ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
#ifdef __human68k__
	struct iocs_time t0, t1;
	long diff;
	int rc, savederrno, ret = 0;
#else
	pid_t pid;
	struct tms tms; /* user and sys times */
	clock_t r0, r1; /* real time */
	long ticks;     /* per second */
	int status, savederrno, ret = 0;
#endif

	ARGBEGIN {
	case 'p':
		break;
	default:
		usage();
	} ARGEND

	if (!argc)
		usage();

#ifdef __human68k__
	fflush(stdout);
	fflush(stderr);
	t0 = _iocs_ontime();
	rc = spawnvp(P_WAIT, argv[0], argv);
	t1 = _iocs_ontime();

	if (rc < 0) {
		savederrno = errno;
		weprintf("spawnvp %s:", argv[0]);
		return 126 + (savederrno == ENOENT);
	}

	diff = (long)(t1.day - t0.day) * 8640000L + (long)(t1.sec - t0.sec);
	fprintf(stderr, "real %f\nuser %f\nsys %f\n",
	        diff / 100.0, 0.0, 0.0);

	ret = rc & 0xff;
#else
	if ((ticks = sysconf(_SC_CLK_TCK)) <= 0)
		eprintf("sysconf _SC_CLK_TCK:");

	if ((r0 = times(&tms)) == (clock_t)-1)
		eprintf("times:");

	switch ((pid = fork())) {
	case -1:
		eprintf("fork:");
	case 0:
		execvp(argv[0], argv);
		savederrno = errno;
		weprintf("execvp %s:", argv[0]);
		_exit(126 + (savederrno == ENOENT));
	default:
		break;
	}
	waitpid(pid, &status, 0);

	if ((r1 = times(&tms)) == (clock_t)-1)
		eprintf("times:");

	if (WIFSIGNALED(status)) {
		fprintf(stderr, "Command terminated by signal %d\n",
		        WTERMSIG(status));
		ret = 128 + WTERMSIG(status);
	}

	fprintf(stderr, "real %f\nuser %f\nsys %f\n",
	        (r1 - r0)      / (double)ticks,
	        tms.tms_cutime / (double)ticks,
	        tms.tms_cstime / (double)ticks);

	if (WIFEXITED(status))
		ret = WEXITSTATUS(status);
#endif

	return ret;
}
