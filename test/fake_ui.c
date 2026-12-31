// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host stand-in for DJI's libapp_util.so: the function that gets the flight controller's messages. */
#include <stdint.h>
#include <string.h>

int ui_calls;
uint8_t ui_last[600];
uint32_t ui_len;

int DisplayPortProcess(void *client, const uint8_t *m, void *user);
int DisplayPortProcess(void *client, const uint8_t *m, void *user) {
    (void)client;
    (void)user;
    ui_calls++;
    if (m) {
        memcpy(&ui_len, m + 16, 4);
        if (ui_len <= sizeof ui_last) memcpy(ui_last, m + 20, ui_len);
    }
    return 77;
}
