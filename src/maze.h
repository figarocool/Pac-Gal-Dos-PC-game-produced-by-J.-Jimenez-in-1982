/* Il labirinto originale, disegnato a tratti. Spiegazione e provenienza sono in build.h. */
#ifndef PACGAL_MAZE_H
#define PACGAL_MAZE_H
#include "build.h"
#include <string.h>

static inline void maze_initialize(Game *game) {
    /* Alla riga in basso pensa game.c. */
    memset(game->ch, MAZE_SPACE, MAZE_ROWS * SCREEN_COLS);
    memset(game->attr, COLOR_NORMAL, MAZE_ROWS * SCREEN_COLS);
    maze_construct(game, 0, ~0u, 24);
}
#endif
