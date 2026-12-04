/* See LICENSE file for copyright and license details. */
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "queue.h"
#include "util.h"

enum { Match = 0, NoMatch = 1, Error = 2 };

static void addpattern(const char *);
static void addpatternfile(FILE *);
static int grep(FILE *, const char *);

static int Eflag;
static int Fflag;
static int Hflag;
static int eflag;
static int fflag;
static int hflag;
static int iflag;
static int sflag;
static int vflag;
static int wflag;
static int xflag;
static int many;
static int mode;

#ifdef __human68k__
static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

static size_t
sjis_charlen(const char *s)
{
	if (is_sjis_lead((unsigned char)s[0]) && s[1] != '\0')
		return 2;
	return 1;
}

static int
sjis_casecmp_n(const char *a, const char *b, size_t n, int icase)
{
	size_t i = 0;

	while (i < n) {
		unsigned char ca = (unsigned char)a[i];
		unsigned char cb = (unsigned char)b[i];

		if (is_sjis_lead(ca) && i + 1 < n && a[i + 1] != '\0') {
			if (ca != cb || a[i + 1] != b[i + 1])
				return 1;
			i += 2;
		} else if (is_sjis_lead(cb) && i + 1 < n && b[i + 1] != '\0') {
			return 1;
		} else {
			if (icase) {
				if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
				if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
			}
			if (ca != cb)
				return 1;
			i += 1;
		}
	}
	return 0;
}

static int
sjis_streq(const char *s1, const char *s2, int icase)
{
	size_t len1 = strlen(s1);
	size_t len2 = strlen(s2);

	if (len1 != len2)
		return 0;
	return sjis_casecmp_n(s1, s2, len1, icase) == 0;
}

static const char *
sjis_strstr(const char *haystack, const char *needle, int icase)
{
	size_t hlen = strlen(haystack);
	size_t nlen = strlen(needle);
	size_t pos = 0;

	if (nlen == 0)
		return haystack;
	while (pos + nlen <= hlen) {
		if (sjis_casecmp_n(haystack + pos, needle, nlen, icase) == 0)
			return haystack + pos;
		pos += sjis_charlen(haystack + pos);
	}
	return NULL;
}
#endif

struct pattern {
	regex_t preg;
	SLIST_ENTRY(pattern) entry;
	char pattern[];
};

static SLIST_HEAD(phead, pattern) phead;

static void
addpattern(const char *pattern)
{
	struct pattern *pnode;
	size_t patlen;

	patlen = strlen(pattern);

	pnode = enmalloc(Error, sizeof(*pnode) + patlen + 9);
	SLIST_INSERT_HEAD(&phead, pnode, entry);

	if (Fflag || (!xflag && !wflag)) {
		memcpy(pnode->pattern, pattern, patlen + 1);
	} else {
		sprintf(pnode->pattern, "%s%s%s%s%s",
			xflag ? "^" : "\\<",
			Eflag ? "(" : "\\(",
			pattern,
			Eflag ? ")" : "\\)",
			xflag ? "$" : "\\>");
	}
}

static void
addpatternfile(FILE *fp)
{
	static char *buf = NULL;
	static size_t size = 0;
	ssize_t len = 0;

	while ((len = getline(&buf, &size, fp)) > 0) {
#ifdef __human68k__
		while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		    buf[--len] = '\0';
#else
		if (buf[len - 1] == '\n')
			buf[len - 1] = '\0';
#endif
		addpattern(buf);
	}
	if (ferror(fp))
		enprintf(Error, "read error:");
}

static int
grep(FILE *fp, const char *str)
{
	static char *buf = NULL;
	static size_t size = 0;
	ssize_t len = 0;
	long c = 0, n;
	struct pattern *pnode;
	int match, result = NoMatch;

	for (n = 1; (len = getline(&buf, &size, fp)) > 0; n++) {
		/* Remove the trailing newline if one is present. */
#ifdef __human68k__
		while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		    buf[--len] = '\0';
#else
		if (buf[len - 1] == '\n')
			buf[len - 1] = '\0';
#endif
			match = 0;
		SLIST_FOREACH(pnode, &phead, entry) {
			if (Fflag) {
				if (xflag) {
#ifdef __human68k__
					if (sjis_streq(buf, pnode->pattern, iflag)) {
#else
 					if (!(iflag ? strcasecmp : strcmp)(buf, pnode->pattern)) {
#endif
						match = 1;
						break;
					}
				} else {
#ifdef __human68k__
					if (sjis_strstr(buf, pnode->pattern, iflag)) {
#else
 					if ((iflag ? strcasestr : strstr)(buf, pnode->pattern)) {
#endif
						match = 1;
						break;
					}
				}
			} else {
				if (regexec(&pnode->preg, buf, 0, NULL, 0) == 0) {
					match = 1;
					break;
				}
			}
		}
		if (match != vflag) {
			result = Match;
			switch (mode) {
			case 'c':
				c++;
				break;
			case 'l':
				puts(str);
				goto end;
			case 'q':
				exit(Match);
			default:
				if (!hflag && (many || Hflag))
					printf("%s:", str);
				if (mode == 'n')
					printf("%ld:", n);
				puts(buf);
				break;
			}
		}
	}
	if (mode == 'c')
		printf("%ld\n", c);
end:
	if (ferror(fp)) {
		weprintf("%s: read error:", str);
		result = Error;
	}
	return result;
}

static void
usage(void)
{
	enprintf(Error, "usage: %s [-EFHchilnqsvwx] [-e pattern] [-f file] "
	         "[pattern] [file ...]\n", argv0);
}

int
main(int argc, char *argv[])
{
	struct pattern *pnode;
	int m, flags = REG_NOSUB, match = NoMatch;
	FILE *fp;
	char *arg;

	SLIST_INIT(&phead);

	ARGBEGIN {
	case 'E':
		Eflag = 1;
		Fflag = 0;
		flags |= REG_EXTENDED;
		break;
	case 'F':
		Fflag = 1;
		Eflag = 0;
		flags &= ~REG_EXTENDED;
		break;
	case 'H':
		Hflag = 1;
		hflag = 0;
		break;
	case 'e':
		arg = EARGF(usage());
		if (!(fp = fmemopen(arg, strlen(arg) + 1, "r")))
			eprintf("fmemopen:");
		addpatternfile(fp);
		efshut(fp, arg);
		eflag = 1;
		break;
	case 'f':
		arg = EARGF(usage());
		fp = fopen(arg, "r");
		if (!fp)
			enprintf(Error, "fopen %s:", arg);
		addpatternfile(fp);
		efshut(fp, arg);
		fflag = 1;
		break;
	case 'h':
		hflag = 1;
		Hflag = 0;
		break;
	case 'c':
	case 'l':
	case 'n':
	case 'q':
		mode = ARGC();
		break;
	case 'i':
		flags |= REG_ICASE;
		iflag = 1;
		break;
	case 's':
		sflag = 1;
		break;
	case 'v':
		vflag = 1;
		break;
	case 'w':
		wflag = 1;
		break;
	case 'x':
		xflag = 1;
		break;
	default:
		usage();
	} ARGEND

	if (argc == 0 && !eflag && !fflag)
		usage(); /* no pattern */

	/* just add literal pattern to list */
	if (!eflag && !fflag) {
		if (!(fp = fmemopen(argv[0], strlen(argv[0]) + 1, "r")))
			eprintf("fmemopen:");
		addpatternfile(fp);
		efshut(fp, argv[0]);
		argc--;
		argv++;
	}

	if (!Fflag)
		/* Compile regex for all search patterns */
		SLIST_FOREACH(pnode, &phead, entry)
			enregcomp(Error, &pnode->preg, pnode->pattern, flags);
	many = (argc > 1);
	if (argc == 0) {
		match = grep(stdin, "<stdin>");
	} else {
		for (; *argv; argc--, argv++) {
			if (!strcmp(*argv, "-")) {
				*argv = "<stdin>";
				fp = stdin;
			} else if (!(fp = fopen(*argv, "r"))) {
				if (!sflag)
					weprintf("fopen %s:", *argv);
				match = Error;
				continue;
			}
			m = grep(fp, *argv);
			if (m == Error || (match != Error && m == Match))
				match = m;
			if (fp != stdin && fshut(fp, *argv))
				match = Error;
		}
	}

	if (fshut(stdin, "<stdin>") | fshut(stdout, "<stdout>"))
		match = Error;

	return match;
}
