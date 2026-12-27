// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the settings file and the prediction. */
#include <assert.h>
#include <stdio.h>
#include "predict.h"
#include "settings.h"

static void test_settings(void) {
    settings s;
    settings_read(&s, NULL);
    assert(s.predict == 1 && s.memory == 1 && s.threads == 1 && s.small_gun == 0 && s.lens == 0 && s.volume == 2 && s.turning == 1 && s.monster_size == 50);
    settings_read(&s, "no such file");
    assert(s.predict == 1);
    FILE *f = fopen("test.conf", "w");
    fputs("predict=0\nmemory=false\nthreads=off\nsmall_gun=1\nlens=-7\nvolume=High\nturning=Away\nmonster_size=Whole picture\nother=3\nnonsense\n", f);
    fclose(f);
    settings_read(&s, "test.conf");
    assert(!s.predict && !s.memory && !s.threads && s.small_gun && s.lens == -7 && s.volume == 3 && s.turning == -1 && s.monster_size == 100);
    f = fopen("test.conf", "w");
    fputs("predict=maybe\nlens=99\nvolume=loud\nturning=sideways\nmonster_size=huge\n", f);
    fclose(f);
    settings_read(&s, "test.conf");
    assert(s.predict == 1 && s.lens == 20 && s.volume == 2 && s.turning == 1);
    remove("test.conf");
}

static void test_predict(void) {
    predictor p = { 0 };
    const motion right = { 1, 0, 30, 0 };
    motion m = predict(&p, right, true, 100000, 100000, 1440);
    assert(m.tx == 0);                                       /* one movement is not yet a speed */
    m = predict(&p, right, true, 100000, 100000, 1440);
    assert(fabsf(m.tx - 24) < .01f && m.ty == 0 && m.a == 1 && m.b == 0);
    m = predict(&p, (motion){ 1, 0, 6, 0 }, true, 100000, 100000, 1440);      /* braking */
    assert(fabsf(m.tx - 4.8f) < .01f);
    m = predict(&p, (motion){ 1, 0, -20, 0 }, true, 100000, 100000, 1440);    /* turned round */
    assert(m.tx == 0);
    m = predict(&p, (motion){ 1, 0, -20, 0 }, true, 100000, 900000, 1440);    /* lead capped */
    assert(fabsf(m.tx + 24) < .01f);
    predict(&p, (motion){ 1, 0, 900, 0 }, true, 100000, 100000, 1440);
    m = predict(&p, (motion){ 1, 0, 900, 0 }, true, 100000, 100000, 1440);
    assert(m.tx == 144);                                     /* never more than a tenth */
    m = predict(&p, right, false, 100000, 100000, 1440);     /* movement unknown */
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

int main(void) {
    test_settings();
    test_predict();
    puts("settings and prediction ok");
    return 0;
}
