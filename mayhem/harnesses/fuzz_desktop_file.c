/* tofi's handling of a .desktop file (drun mode, from $XDG_DATA_DIRS/applications):
 * desktop_vec_add_file() reads Name/Keywords/Hidden/NoDisplay/OnlyShowIn/NotShowIn, matches the
 * current desktop and normalises the strings, then the entry is filtered like a drun list. */
#include <stdint.h>
#include <stdlib.h>
#include "fuzz_common.h"
#include "desktop_vec.h"
#include "string_vec.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	/* match_current_desktop() reads this; a fixed value keeps every input independent. */
	setenv("XDG_CURRENT_DESKTOP", "GNOME:sway", 1);
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	const char *path = fuzz_write_file("app.desktop", data, size);
	struct desktop_vec apps = desktop_vec_create();
	desktop_vec_add_file(&apps, "app.desktop", path);
	desktop_vec_sort(&apps);
	struct string_ref_vec res = desktop_vec_filter(&apps, "a", MATCHING_ALGORITHM_FUZZY);
	string_ref_vec_destroy(&res);
	desktop_vec_destroy(&apps);
	return 0;
}
