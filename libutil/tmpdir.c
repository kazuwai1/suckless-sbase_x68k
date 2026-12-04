#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../util.h"

#ifdef __human68k__

static int
is_sjis_lead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}

static int
is_sep(unsigned char c)
{
	return c == '/' || c == '\\';
}

/*
 * ルート (\, /) やドライブ直下 (A:\, A:/) を除き、
 * 末尾の連続する区切り文字を Shift_JIS 安全に除去する。
 */
size_t
x68_trim_trailing_sep(char *buf, size_t len)
{
	while (len > 0) {
		size_t pos = 0;
		size_t last_char_pos = 0;
		int last_is_sep = 0;

		while (pos < len) {
			unsigned char c = (unsigned char)buf[pos];
			last_char_pos = pos;
			if (is_sjis_lead(c) && pos + 1 < len) {
				last_is_sep = 0;
				pos += 2;
			} else {
				last_is_sep = is_sep(c);
				pos += 1;
			}
		}

		if (!last_is_sep)
			break;

		/* ルートディレクトリ ("\" または "/") なら削らない */
		if (last_char_pos == 0)
			break;

		/* ドライブ直下 ("A:\" または "A:/") なら削らない */
		if (last_char_pos == 2 && buf[1] == ':')
			break;

		len = last_char_pos;
		buf[len] = '\0';
	}

	return len;
}

/*
 * 文字列の「最後の文字」が '/', '\', ':' のいずれかなら 1 を返す。
 * Shift_JIS の 2バイト目 (0x5C 等) は区切り文字とみなさない。
 */
int
x68_ends_with_sep(const char *s, size_t len)
{
	size_t pos = 0;
	int last_is_sep = 0;

	while (pos < len) {
		unsigned char c = (unsigned char)s[pos];
		if (is_sjis_lead(c) && pos + 1 < len) {
			last_is_sep = 0;
			pos += 2;
		} else {
			last_is_sep = (c == '/' || c == '\\' || c == ':');
			pos += 1;
		}
	}

	return last_is_sep;
}

size_t
x68_get_tmpdir(char *buf, size_t size, const char *fallback)
{
	const char *vars[] = { "TMPDIR", "TEMP", "TMP" };
	const char *dir = NULL;
	size_t i, len;

	if (!buf || size == 0)
		return 0;

	for (i = 0; i < sizeof(vars) / sizeof(vars[0]); i++) {
		const char *val = getenv(vars[i]);
		if (val && val[0] != '\0') {
			dir = val;
			break;
		}
	}

	if (!dir)
		dir = (fallback && fallback[0] != '\0') ? fallback : ".";

	len = strlen(dir);
	if (len >= size)
		return 0;

	memcpy(buf, dir, len + 1);

	return x68_trim_trailing_sep(buf, len);
}

#endif /* __human68k__ */
