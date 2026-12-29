/* Prende il posto di src/maze.h quando si compila game.c per il C64: stesso disegno, stesso
   ordine, ma letto da una tabella invece che da centinaia di chiamate (da 20 KB a 2). */
#ifndef PACGAL_MAZE_H
#define PACGAL_MAZE_H
#include "../../src/game.h"
#include "../build/tratti.h"
#include <string.h>

static inline void maze_initialize(Game *g) {
    memset(g->ch, 32, 24 * 80);
    memset(g->attr, 7, 24 * 80);
    const unsigned char *t = tratti;
    for (uint16_t n = 0; n < QUANTI_TRATTI; n++, t += 5) {
        uint8_t riga = t[0] & 127, attr = (t[0] & 128) ? 138 : 7;
        unsigned char *c = &g->ch[riga][t[1]], *a = &g->attr[riga][t[1]];
        for (uint8_t i = 0; i < t[2]; i++) {
            c[i] = (i & 1) ? t[4] : t[3];
            a[i] = attr;
        }
    }
}
#endif
