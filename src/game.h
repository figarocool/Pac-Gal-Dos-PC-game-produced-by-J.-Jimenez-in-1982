#ifndef PACGAL_GAME_H
#define PACGAL_GAME_H
#include <stdint.h>

enum {
    SCREEN_ROWS = 25,
    SCREEN_COLS = 80,
    MAZE_ROWS = 24,
    MAZE_COLS = 40,  /* una casella del labirinto è larga due caratteri */
    STATUS_ROW = 25, /* la riga in basso, contando da 1 */
    GHOSTS = 4,
    MAX_LIVES = 3,
    CLASSIC_DOTS = 468,
    MAX_EVENTS = 64,
    START_ROW = 19,
    START_COL = 19, /* partenza del giocatore */
    PEN_ROW = 14,
    PEN_COL = 18, /* stanza degli avversari */
};

/* Valori di Game.ended. */
enum {
    GAME_PLAYING,
    GAME_WON,
    GAME_OVER
};

/* Colori del testo. COLOR_POWER è il verde che lampeggia: sullo schermo diventa ATTR_POWER. */
enum {
    COLOR_NORMAL = 7,
    COLOR_BRIGHT = 15,
    COLOR_POWER = 26,
    ATTR_POWER = 138
};

/* I personaggi nel set di caratteri del PC. Gli avversari vanno da 3 a 6: cuori,
   quadri, fiori e picche. */
enum {
    GLYPH_PLAYER = 1,
    GLYPH_PLAYER_EATING = 2,
    GLYPH_GHOST = 3,
    GLYPH_PLAYER_DEAD = 168
};

/* I pezzi del labirinto nel set di caratteri del PC. */
enum MazeGlyph {
    MAZE_SPACE = 32,
    MAZE_VERTICAL = 186,
    MAZE_CORNER_NE = 187,
    MAZE_CORNER_SE = 188,
    MAZE_RAIL = 196,
    MAZE_CORNER_SW = 200,
    MAZE_CORNER_NW = 201,
    MAZE_TEE_UP = 202,
    MAZE_TEE_DOWN = 203,
    MAZE_DOUBLE_RAIL = 205,
    MAZE_WALL = 219,
    MAZE_LOWER_WALL = 220,
    MAZE_UPPER_WALL = 223,
    MAZE_DOT = 249,
};

/* Posizione in caselle del labirinto. under è il carattere coperto dal personaggio: si rimette
   quando si sposta. */
typedef struct {
    int row, col, dy, dx, under, color, timer;
} Actor;

/* Lo schermo e tutto lo stato della partita. I campi sono spiegati in docs/guida-al-codice.md. */
typedef struct {
    unsigned char ch[SCREEN_ROWS][SCREEN_COLS], attr[SCREEN_ROWS][SCREEN_COLS];
    Actor player, ghost[GHOSTS];
    /* ended: vedi GAME_PLAYING, GAME_WON e GAME_OVER. La direzione chiesta resta in attesa. */
    int lives, dots, ended, requested_dy, requested_dx;
    float aggression;
    uint32_t rng;
    int remix, level, tunnel_left_row, tunnel_right_row;
    unsigned ticks;
    int sound;
    unsigned char effect_ch[SCREEN_ROWS][SCREEN_COLS], effect_attr[SCREEN_ROWS][SCREEN_COLS];
    int effect;
    unsigned event_count;
    int events[MAX_EVENTS];
    int status_lives, status_dots;
} Game;

void game_init(Game *g, uint32_t seed);
void game_init_remix(Game *g, uint32_t seed, unsigned level);
void game_restart(Game *g, uint32_t seed);
void game_direction(Game *g, int dy, int dx);
void game_player_step(Game *g);
void game_ghost_step(Game *g);
void game_status(Game *g);
void game_replay_prompt(Game *g);
#endif
