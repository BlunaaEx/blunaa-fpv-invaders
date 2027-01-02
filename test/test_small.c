// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the settings file and the prediction. */
#include <assert.h>
#include <stdio.h>
#include "predict.h"
#include "settings.h"
#include "source.h"

static void test_settings(void) {
    settings s;
    settings_read(&s, NULL);
    assert(s.predict == 1 && s.memory == 1 && s.threads == 1 && s.late == 1 && s.plane == 1 && s.soft == 1);
    assert(s.difficulty == 1 && s.measured_delay == 1);
    assert(s.small_gun == 0 && s.coarse == 0 && s.music == 1 && s.volume == 2 && s.turning == 1);
    assert(s.monster_size == 50 && s.lens == 0 && s.display_delay == 10);
    assert(s.tilt == 1 && s.camera_angle == 15 && s.show_level == 0);
    assert(s.ground == 1 && s.match_light == 1 && s.walking == 1);
    assert(s.aim == 1 && s.trigger == 0 && s.from == SOURCE_AUTO && s.first == 1 && s.motion == 1);
    settings_read(&s, "no such file");
    assert(s.predict == 1);
    FILE *f = fopen("test.conf", "w");
    fputs("predict=0\nmemory=false\nthreads=off\nsmall_gun=1\nlens=-7\nvolume=High\r\nturning=Away\n"
          "monster_size=Whole picture\ndisplay_delay=25\nsoft=0\ncoarse=on\nmusic=0\nlate=0\nplane=0\n"
          "difficulty=Hard\nmeasured_delay=0\ntilt=false\ncamera_angle=30\nshow_level=true\nground=0\nmatch_"
          "light=0\nwalking=0\ntrigger=Radio switch\nfrom=Media service\nfirst=0\nmotion=0\naim=Turning and "
          "height\ntag=1\nother="
          "3\nnonsense\n",
          f);
    fclose(f);
    settings_read(&s, "test.conf");
    assert(!s.predict && !s.memory && !s.threads && s.small_gun && s.lens == -7 && s.volume == 3 &&
           s.turning == -1);
    assert(s.monster_size == 100 && s.display_delay == 25 && !s.soft && s.coarse && !s.music && !s.late &&
           !s.plane);
    assert(s.difficulty == 2 && !s.measured_delay && !s.tilt && s.camera_angle == 30 && s.show_level);
    assert(!s.ground && !s.match_light && !s.walking);
    assert(!s.aim && s.trigger == 1 && s.from == SOURCE_SERVICE && !s.first && !s.motion);
    f = fopen("test.conf", "w");
    fputs("predict=maybe\nlens=99\nvolume=loud\nturning=sideways\nmonster_size=huge\ndisplay_delay=500\nsoft="
          "maybe\nplane=\n",
          f);
    fclose(f);
    settings_read(&s, "test.conf");
    assert(s.predict == 1 && s.lens == 20 && s.volume == 2 && s.turning == 1);
    assert(s.monster_size == 50 && s.display_delay == 80 && s.soft == 1 && s.plane == 1);
    f = fopen("test.conf", "w");
    fputs("from=Display\ntrigger=Radio\naim=Turning\ndisplay_delay=-5\nlens=\nlens=3x\ncamera_angle=90\n", f);
    fclose(f);
    settings_read(&s, "test.conf");
    assert(s.display_delay == 0 && s.lens == 0 && s.camera_angle == 60);
    assert(s.from == SOURCE_DISPLAY && s.trigger == 0 && s.aim == 1);
    remove("test.conf");
}

static void test_predict(void) {
    predictor p = { 0 };
    const motion right = { 1, 0, 30, 0 };
    motion m = predict(&p, right, true, 100000, 100000, 1440);
    assert(m.tx == 0); /* one movement is not yet a speed */
    m = predict(&p, right, true, 100000, 100000, 1440);
    assert(fabsf(m.tx - 24) < .01f && m.ty == 0 && m.a == 1 && m.b == 0);
    m = predict(&p, (motion){ 1, 0, 6, 0 }, true, 100000, 100000, 1440); /* braking */
    assert(fabsf(m.tx - 4.8f) < .01f);
    m = predict(&p, (motion){ 1, 0, -20, 0 }, true, 100000, 100000, 1440); /* turned round */
    assert(m.tx == 0);
    m = predict(&p, (motion){ 1, 0, -20, 0 }, true, 100000, 900000, 1440); /* lead capped */
    assert(fabsf(m.tx + 24) < .01f);
    predict(&p, (motion){ 1, 0, 900, 0 }, true, 100000, 100000, 1440);
    m = predict(&p, (motion){ 1, 0, 900, 0 }, true, 100000, 100000, 1440);
    assert(m.tx == 144);                                 /* never more than a tenth */
    m = predict(&p, right, false, 100000, 100000, 1440); /* movement unknown */
    assert(m.tx == 0 && m.a == 1);
    m = predict(&p, right, true, 100000, 100000, 1440);
    assert(m.tx == 0);
    m = predict(&p, right, true, 0, 100000, 1440);
    assert(m.tx == 0);
    /* roll and zoom */
    p.have = false;
    const motion spin = { 1.02f * cosf(.01f), 1.02f * sinf(.01f), 0, 0 };
    predict(&p, spin, true, 100000, 100000, 1440);
    m = predict(&p, spin, true, 100000, 100000, 1440);
    assert(fabsf(atan2f(m.b, m.a) - .008f) < 1e-4f && fabsf(hypotf(m.a, m.b) - 1.016f) < 1e-4f);
}

/* The steadied look-ahead: jitter is damped when the picture is slow, a fast movement passes. */
static void test_steady(void) {
    predictor p = { 0 };
    const motion slow = { 1, 0, 1, 0 }, fast = { 1, 0, 60, 0 };
    motion m = predict_steady(&p, (motion){ 1, 0, 10, -4 }, slow, true, 33000, 1440);
    assert(m.tx == 10 && m.ty == -4 && m.a == 1 && m.b == 0); /* the first one as it is */
    m = predict_steady(&p, (motion){ 1, 0, -10, -4 }, slow, true, 33000, 1440);
    assert(m.tx > 1 && m.tx < 10 && fabsf(m.ty + 4) < 1e-4f); /* jitter: only part of the way */
    p.steady = false;
    predict_steady(&p, (motion){ 1, 0, 10, 0 }, fast, true, 33000, 1440);
    m = predict_steady(&p, (motion){ 1, 0, 100, 0 }, fast, true, 33000, 1440);
    assert(m.tx > 80 && m.tx <= 100);                                 /* fast: nearly all of it */
    m = predict_steady(&p, motion_still(), slow, false, 33000, 1440); /* unknown: as given, afresh */
    assert(m.tx == 0 && !p.steady);
    /* settling on a constant value */
    for (int i = 0; i < 40; i++) m = predict_steady(&p, (motion){ 1, 0, 7, 0 }, slow, true, 33000, 1440);
    assert(fabsf(m.tx - 7) < .01f);
}

int main(void) {
    test_settings();
    test_predict();
    test_steady();
    puts("settings and prediction ok");
    return 0;
}
