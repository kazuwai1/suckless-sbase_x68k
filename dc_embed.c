/* See LICENSE file for copyright and license details. */
/*
 * dc_embed.c - embed the dc evaluation engine into bc for Human68k,
 * where pipe()/fork() are not available.
 *
 * dc.c is included unmodified except for the backported fixes in
 * dc.c itself (delinput() leak, REGSIZ enlargement, and the
 * __human68k__-guarded Shift_JIS handling in string()).
 * Only main() is renamed away; everything else in dc.c is static.
 */

#define main dc_unused_main

#include "dc.c"

#undef main

void
dc_init(int ext_flag)
{
	iflag = ext_flag;
}

void
dc_eval_str(char *s)
{
	size_t n = strlen(s);

	/*
	 * Append a newline and NUL padding.  dc may read past the
	 * terminating NUL of an unterminated string etc.; with an
	 * exact-size chunk that would be an out-of-bounds read.
	 * (In the pipe version the getline buffer has slack.)
	 */
	s = erealloc(s, n + 9);
	s[n] = '\n';
	memset(s + n + 1, 0, 8);

	/* moreinput() frees s once it is exhausted. */
	addinput(NULL, s);
	while (moreinput())
		eval();

	/* Make sure results are visible before the next input read. */
	fflush(stdout);
}
