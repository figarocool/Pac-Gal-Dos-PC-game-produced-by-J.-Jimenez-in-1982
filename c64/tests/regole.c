/* La stessa partita giocata dal PC e dal 6502: le due impronte devono essere uguali. */
#include <stdio.h>
#include "../../src/game.h"
#include "../../src/i18n.h"

const char *i18n_text(I18nKey k) {
    (void)k;
    return "";
}

static Game g;
static uint32_t h;

/* solo le 24 righe del labirinto: la riga di stato sul C64 e' vuota */
static void impronta(void) {
    const unsigned char *p = &g.ch[0][0], *a = &g.attr[0][0];
    for (unsigned i = 0; i < 1920; i++) {
        h = ((h << 5) + h) ^ p[i] ^ ((uint32_t)a[i] << 8);
    }
}

int main(void) {
    static const signed char d[4][2] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
    for (int m = 0; m < 6; m++) {
        if (m & 1) {
            game_init_remix(&g, 1234u + m * 77u, (unsigned)m);
        } else {
            game_init(&g, 1234u + m * 77u);
        }
        h = 5381;
        impronta();
        unsigned n = 0;
        for (; n < 60 && !g.ended; n++) {
            g.event_count = 0;
            const signed char *q = d[(n / 7 + n / 31 + m) & 3];
            game_direction(&g, q[0], q[1]);
            game_player_step(&g);
            game_ghost_step(&g);
            if (n % 4 == 0) {
                impronta();
            }
        }
        printf("%d: mosse %u punti %d vite %d impronta %08lx caso %06lx\n", m, n, g.dots, g.lives,
               (unsigned long)h, (unsigned long)g.rng);
    }
    return 0;
}
