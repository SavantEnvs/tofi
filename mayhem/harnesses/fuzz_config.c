/* tofi config file parser: config_load() on a file holding the input, exactly as `tofi --config FILE`
 * (or the default ~/.config/tofi/config) is read — line tokenising, strip(), parse_option() and every
 * parse_* value parser (colours, anchors, chars, percentages, directionals), `include` recursion —
 * followed by config_fixup_values() as main() does once the output size is known. */
#include <string.h>
#include "fuzz_common.h"
#include "config.h"
#include "tofi.h"

static struct tofi tofi;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	const char *path = fuzz_write_file("config", data, size);
	/* Fresh state per input. main() starts from a filled-in struct and the compositor supplies a scale
	 * of at least 1 and an output size before config_fixup_values(); mirror that. */
	memset(&tofi, 0, sizeof(tofi));
	tofi.window.scale = 1;
	tofi.output_width = 1920;
	tofi.output_height = 1080;
	config_load(&tofi, path);
	config_fixup_values(&tofi);
	return 0;
}
