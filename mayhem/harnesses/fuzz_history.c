/* tofi history file (~/.local/state/tofi-history, or --history-file): history_load() parses
 * "<count> <command>\n" records, string_ref_vec_history_sort() orders an entry list by it as main()
 * does, and history_save()/history_load() round-trip the result. */
#include <stdint.h>
#include <unistd.h>
#include "fuzz_common.h"
#include "history.h"
#include "string_vec.h"

static char cmd_a[] = "firefox";
static char cmd_b[] = "foot";
static char cmd_c[] = "a b c";

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	const char *in = fuzz_write_file("history", data, size);
	struct history hist = history_load(in);

	struct string_ref_vec commands = string_ref_vec_create();
	string_ref_vec_add(&commands, cmd_a);
	string_ref_vec_add(&commands, cmd_b);
	string_ref_vec_add(&commands, cmd_c);
	string_ref_vec_history_sort(&commands, &hist);
	string_ref_vec_destroy(&commands);

	/* history_save() opens without O_TRUNC, so remove the previous input's file first. */
	char out[4096 + 32];
	snprintf(out, sizeof(out), "%s/history-saved", fuzz_scratch_dir());
	unlink(out);
	history_save(&hist, out);
	struct history again = history_load(out);
	history_destroy(&again);
	history_destroy(&hist);
	return 0;
}
