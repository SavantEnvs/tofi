/* tofi's default drun action (--drun-launch=false, main.c): drun_print() loads the chosen .desktop
 * file with GKeyFile, splits its Exec= value on % field codes (%i/%c/%k expanded, others dropped) and
 * prints the command line to stdout. It only prints, it never executes; drun_launch() (which does
 * exec) is not fuzzed. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "fuzz_common.h"
#include "drun.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	/* The printed command line is not checked; send it nowhere, once. */
	if (freopen("/dev/null", "w", stdout) == NULL) {
		perror("freopen");
		abort();
	}
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	const char *path = fuzz_write_file("app.desktop", data, size);
	/* A terminal command as tofi's config would set it, so Terminal=true takes the print path. */
	drun_print(path, "foot");
	return 0;
}
