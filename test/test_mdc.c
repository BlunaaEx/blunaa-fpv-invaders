// SPDX-License-Identifier: AGPL-3.0-or-later
/* mdc_load with stand-in libraries: all there, one symbol missing, one library missing.
 * argv: directory with all, directory with a symbol missing, empty directory. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "tg_contract.h"
static const char *g_dir;
#undef TG_PATH_DJI_LIB_DIR
#define TG_PATH_DJI_LIB_DIR g_dir
#include "mdc.c"

int main(int argc, char **argv) {
    assert(argc == 4 && argv[1] && argv[2] && argv[3]);
    char why[300] = "";
    g_dir = argv[3];
    assert(mdc_load(why, sizeof why) == -1 && strstr(why, "cannot load"));
    /* RTLD_GLOBAL symbols stay: the missing-symbol case has to run before the complete one */
    g_dir = argv[2];
    assert(mdc_load(why, sizeof why) == -1 && strstr(why, "duss_hal_mem_unmap is missing"));
    g_dir = argv[1];
    assert(mdc_load(why, sizeof why) == 0);
    assert(mdc.connect && mdc.disconnect && mdc.get_channel && mdc.create_receiver && mdc.receiver_release &&
           mdc.buffer_get_sb && mdc.buffer_get_fb && mdc.mem_map && mdc.mem_unmap);
    puts("mdc: library and symbol loading ok");
    return 0;
}
