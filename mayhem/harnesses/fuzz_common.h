/* Shared helpers for tofi's file-reading harnesses: a private scratch dir under $TMPDIR (made once,
 * read-only state across inputs) and a per-input rewrite of one file in it. */
#ifndef TOFI_FUZZ_COMMON_H
#define TOFI_FUZZ_COMMON_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char fuzz_dir[4096];

static const char *fuzz_scratch_dir(void)
{
	if (fuzz_dir[0] == '\0') {
		const char *tmp = getenv("TMPDIR");
		if (tmp == NULL || tmp[0] == '\0') {
			tmp = "/tmp";
		}
		snprintf(fuzz_dir, sizeof(fuzz_dir), "%s/tofi-fuzz-XXXXXX", tmp);
		if (mkdtemp(fuzz_dir) == NULL) {
			perror("mkdtemp");
			abort();
		}
	}
	return fuzz_dir;
}

/* Write data to <scratch>/<name>, replacing any previous content; returns the path (static buffer). */
static const char *fuzz_write_file(const char *name, const uint8_t *data, size_t size)
{
	static char path[4096 + 256];
	snprintf(path, sizeof(path), "%s/%s", fuzz_scratch_dir(), name);
	FILE *f = fopen(path, "wb");
	if (f == NULL) {
		perror("fopen");
		abort();
	}
	if (size > 0 && fwrite(data, 1, size, f) != size) {
		perror("fwrite");
		abort();
	}
	fclose(f);
	return path;
}
#endif
