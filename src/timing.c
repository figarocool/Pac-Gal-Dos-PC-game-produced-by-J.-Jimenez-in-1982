#include "timing.h"

/* Dal video di riferimento: alla velocità 1000 una mossa dura circa 350 ms. Non dipende dalla
   velocità del computer. */
unsigned game_period_ms(int speed) {
    if (speed < 0) {
        speed = 0;
    }
    if (speed > 30000) {
        speed = 30000;
    }
    return 300u + (unsigned)speed / 20u;
}

static void advance(GameTiming *t, uint64_t now) {
    if (!t->paused && now >= t->last_ms) {
        t->elapsed_ms += now - t->last_ms;
    }
    t->last_ms = now;
}

void game_timing_init(GameTiming *t, uint64_t now, int speed) {
    t->last_ms = now;
    t->elapsed_ms = 0;
    t->paused = 0;
    t->period_ms = game_period_ms(speed);
    t->next_ms = now + t->period_ms;
}

void game_timing_speed(GameTiming *t, uint64_t now, int speed) {
    advance(t, now);
    t->period_ms = game_period_ms(speed);
    t->next_ms = now + t->period_ms;
}

void game_timing_pause(GameTiming *t, uint64_t now, int paused) {
    advance(t, now);
    t->paused = paused;
    /* Le mosse non si accumulano durante la pausa. */
    t->next_ms = now + t->period_ms;
}

int game_timing_update(GameTiming *t, uint64_t now) {
    advance(t, now);
    if (t->paused || now < t->next_ms) {
        return 0;
    }
    t->next_ms += t->period_ms;
    /* Se il programma si blocca un attimo, non recupera le mosse tutte insieme. */
    if (t->next_ms <= now) {
        t->next_ms = now + t->period_ms;
    }
    return 1;
}
