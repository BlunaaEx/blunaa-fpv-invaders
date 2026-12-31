// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host stand-in for the goggles' UI (dji_glasses): hands DJI's function the OSD messages of a flight
 * controller, 12 times a second, as Betaflight does. With LD_PRELOAD the mod's part comes in between.
 * fake_glasses SECONDS [switches]: with the radio's trigger, pulled every other second, and the switch
 * for the weapon, moved every three; fails if a message did not arrive as it was.
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int ui_calls;
extern uint8_t ui_last[600];
extern uint32_t ui_len;
int DisplayPortProcess(void *client, void *m, void *user);

static int sent, wrong;
static void message(const void *data, uint32_t len) {
    static uint32_t room[40];
    memcpy(&room[4], &len, 4);
    memcpy(&room[5], data, len);
    sent++;
    wrong += DisplayPortProcess(NULL, room, NULL) != 77 || ui_len != len || memcmp(ui_last, data, len) != 0;
}
static void write_at(int row, int col, const char *text) {
    char m[40] = { 3, (char)row, (char)col, 0 };
    const size_t n = strlen(text);
    memcpy(m + 4, text, n);
    message(m, (uint32_t)(4 + n));
}

int main(int argc, char **argv) {
    const int turns = (argc > 1 ? atoi(argv[1]) : 5) * 12;
    for (int i = 0; i < turns; i++) {
        char text[16];
        message("\x02", 1);
        write_at(1, 2, "16.1");
        snprintf(text, sizeof text, "\x15%5.1f", 10 * sin(i * .2));
        write_at(8, 4, text);
        snprintf(text, sizeof text, "\x14%5.1f", 20 * sin(i * .13));
        write_at(9, 4, text);
        snprintf(text, sizeof text, "\x60%03d", i * 2 % 360);
        write_at(0, 20, text);
        for (int k = 0; k < 4 && argc > 2; k++) {
            snprintf(text, sizeof text, "%5d", (k < 2 ? i / 12 % 2 : i / 36 % 2) ? 1000 : -1000);
            write_at(12 + k, 40, text);
        }
        message("\x04", 1);
        usleep(83000);
    }
    if (ui_calls != sent || wrong)
        fprintf(stderr, "fake_glasses: %d of %d messages arrived, %d changed\n", ui_calls, sent, wrong);
    return ui_calls != sent || wrong;
}
