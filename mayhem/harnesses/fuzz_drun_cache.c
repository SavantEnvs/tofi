/* tofi drun cache cycle (src/drun.c drun_generate_cached): a .desktop file is read into the app list
 * (desktop_vec_add_file, as drun_generate() does), the list is written to the cache with
 * desktop_vec_save() (~/.cache/tofi-drun), and the next start reads it back with desktop_vec_load(),
 * then sorts and filters it the way drun mode does.
 *
 * The input is the .desktop file, not raw cache bytes: tofi only ever writes the cache itself, so the
 * bytes desktop_vec_load() sees are whatever desktop_vec_save() made of real .desktop entries
 * (e.g. a Name value whose "\n" escape GKeyFile turns into a newline). */
#include <stdint.h>
#include <stdio.h>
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

	char cache_path[4096 + 32];
	snprintf(cache_path, sizeof(cache_path), "%s/tofi-drun", fuzz_scratch_dir());
	FILE *cache = fopen(cache_path, "wb");
	if (cache == NULL) {
		perror("fopen");
		abort();
	}
	desktop_vec_save(&apps, cache);
	fclose(cache);
	desktop_vec_destroy(&apps);

	cache = fopen(cache_path, "rb");
	if (cache == NULL) {
		perror("fopen");
		abort();
	}
	struct desktop_vec loaded = desktop_vec_load(cache);
	fclose(cache);
	desktop_vec_sort(&loaded);
	struct string_ref_vec res = desktop_vec_filter(&loaded, "a", MATCHING_ALGORITHM_FUZZY);
	string_ref_vec_destroy(&res);
	res = desktop_vec_filter(&loaded, "te", MATCHING_ALGORITHM_NORMAL);
	string_ref_vec_destroy(&res);
	desktop_vec_destroy(&loaded);
	return 0;
}
