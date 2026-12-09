/* Unlinked NDK layout check. Expose the exact host sizes for the profile. */
#include "../../examples/form/android.c"
__attribute__((used,section(".aui_sizes")))
const uint32_t mobile_sizes[] = {
    sizeof(Activity), sizeof(Saved), sizeof(Form), sizeof(((Form *)0)->log),
    sizeof(((PathField *)0)->storage)*2, sizeof(((PathField *)0)->path)*4
};
