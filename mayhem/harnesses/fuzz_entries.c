/* tofi's dmenu-style entry list: the stdin bytes main() reads (read_stdin: utf8_validate ->
 * utf8_normalize), split into entries by string_ref_vec_from_buffer(), then filtered against a typed
 * query by string_ref_vec_filter() with each matching algorithm (simple/prefix/fuzzy, src/matching.c
 * and src/unicode.c).
 * Input layout: byte 0 selects the algorithm, then the query up to the first '\n', then the stdin list. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "matching.h"
#include "string_vec.h"
#include "unicode.h"
#include "xmalloc.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1) {
		return -1;
	}
	enum matching_algorithm algo = (enum matching_algorithm)(data[0] % 3);
	data++;
	size--;
	const uint8_t *nl = memchr(data, '\n', size);
	size_t qlen = nl ? (size_t)(nl - data) : size;
	char *query = xmalloc(qlen + 1);
	memcpy(query, data, qlen);
	query[qlen] = '\0';
	/* The query is what the user typed: input.c builds it from xkb keysyms with utf32_to_utf8(), so it
	 * is always valid UTF-8 without embedded NULs. */
	if (memchr(data, '\0', qlen) != NULL || !utf8_validate(query)) {
		free(query);
		return -1;
	}
	size_t rest = nl ? size - qlen - 1 : 0;
	char *buf = xmalloc(rest + 1);
	memcpy(buf, nl ? nl + 1 : data, rest);
	buf[rest] = '\0';
	/* read_stdin(normalize = !ascii_input) */
	if (utf8_validate(buf)) {
		char *tmp = utf8_normalize(buf);
		free(buf);
		buf = tmp;
	}
	struct string_ref_vec commands = string_ref_vec_from_buffer(buf);
	struct string_ref_vec results = string_ref_vec_copy(&commands);
	struct string_ref_vec filtered = string_ref_vec_filter(&results, query, algo);
	string_ref_vec_destroy(&filtered);
	string_ref_vec_destroy(&results);
	string_ref_vec_destroy(&commands);
	free(buf);
	free(query);
	return 0;
}
