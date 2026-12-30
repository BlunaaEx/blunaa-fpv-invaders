// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host stand-in for Android's system properties: enough for dji_arhome. */
#include <string.h>

static int arhome_on = 1;
int __system_property_get(const char *name, char *value) {
    if (!strcmp(name, "dji.arhome_service"))
        strcpy(value, arhome_on ? "1" : "0");
    else if (!strcmp(name, "init.svc.dji_arhome"))
        strcpy(value, arhome_on ? "running" : "stopped");
    else
        return 0;
    return (int)strlen(value);
}
int __system_property_set(const char *name, const char *value) {
    if (strcmp(name, "dji.arhome_service")) return -1;
    arhome_on = !strcmp(value, "1");
    return 0;
}
