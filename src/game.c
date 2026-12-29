/* Le regole del gioco: labirinto, mosse del giocatore, avversari, vite e puntini. Da dove
   vengono i dettagli dell'originale: docs/reverse-engineering.md. */
#include "game.h"
#include "audio.h"
#include "maze.h"
#include "i18n.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static int sign(int n) {
    return (n > 0) - (n < 0);
}

static float random_value(Game *g) {
    /* Lo stesso generatore di numeri casuali del BASIC originale, a 24 bit. */
    g->rng = (g->rng * 214013u + 1744579u) & 0xffffffu;
    return (float)g->rng / 16777216.f;
}

static unsigned random_bit(Game *g) {
    return random_value(g) > .5f;
}

static void put(Game *g, int row, int col, int ch, int color) {
    if (row < 1 || row > SCREEN_ROWS || col < 0 || col >= SCREEN_COLS) {
        return;
    }
    g->ch[row - 1][col] = (unsigned char)ch;
    g->attr[row - 1][col] = (unsigned char)((color & 15) | ((color & 16) << 3));
}

static int tile(const Game *g, int row, int col) {
    if (row < 1 || row > MAZE_ROWS || col < 0 || col >= MAZE_COLS) {
        return MAZE_WALL;
    }
    return g->ch[row - 1][col * 2];
}

static int attr(const Game *g, int row, int col) {
    if (row < 1 || row > MAZE_ROWS || col < 0 || col >= MAZE_COLS) {
        return COLOR_NORMAL;
    }
    return g->attr[row - 1][col * 2];
}

static int floor_tile(int c) {
    return c == MAZE_SPACE || c == MAZE_DOT;
}

static int ghost_tile(int c) {
    return c > GLYPH_PLAYER_EATING && c < GLYPH_GHOST + GHOSTS;
}

static int remix_portal_target(const Game *g, int *row, int *col) {
    if (!g->remix) {
        return 0;
    }
    if (*row == g->tunnel_left_row && *col == 0) {
        *row = g->tunnel_right_row;
        *col = 38;
        return 1;
    }
    if (*row == g->tunnel_right_row && *col == 39) {
        *row = g->tunnel_left_row;
        *col = 1;
        return 1;
    }
    return 0;
}

static void event(Game *g, int kind) {
    g->sound = kind;
    if (g->event_count < MAX_EVENTS) {
        g->events[g->event_count++] = kind;
    }
}

void game_replay_prompt(Game *g) {
#ifdef VITA
    const char *s = i18n_text(I18N_REPLAY_VITA);
#else
    const char *s = i18n_text(I18N_REPLAY_PC);
#endif
    for (int c = 9; *s; c++) {
        put(g, STATUS_ROW, c, *s++, COLOR_POWER);
    }
}

void game_status(Game *g) {
    if (g->status_dots != g->dots) {
        char s[32];
        snprintf(s, sizeof s, " %d ", g->dots);
        const char *label = i18n_text(I18N_DOTS);
        for (int c = 0; label[c]; c++) {
            put(g, STATUS_ROW, c, label[c], COLOR_NORMAL);
        }
        for (int c = 0; s[c]; c++) {
            put(g, STATUS_ROW, (int)strlen(label) + c, s[c], COLOR_NORMAL);
        }
        g->status_dots = g->dots;
    }
    if (g->status_lives != g->lives) {
        for (int c = 0; c < g->lives; c++) {
            put(g, STATUS_ROW, 14 + c, GLYPH_PLAYER, COLOR_NORMAL);
        }
        if (g->status_lives) {
            int end = g->sound == SOUND_DEATH ? 28 : 18 + g->lives;
            for (int c = 14 + g->lives; c < end; c++) {
                put(g, STATUS_ROW, c, MAZE_SPACE, COLOR_NORMAL);
            }
        }
        g->status_lives = g->lives;
    }
    if (g->ended == GAME_WON) {
        const char *s = i18n_text(I18N_VICTORY);
        for (int c = 9; *s; c++) {
            put(g, STATUS_ROW, c, *s++, COLOR_POWER);
        }
    } else if (g->ended == GAME_OVER) {
        game_replay_prompt(g);
    }
}

static void initialize(Game *g, uint32_t seed, unsigned low_byte) {
    memset(g, 0, sizeof *g);
    g->rng = ((seed & 65535u) << 8) | (low_byte & 255u);
    g->lives = MAX_LIVES;
    g->dots = CLASSIC_DOTS;
    maze_initialize(g);
    memset(g->attr[STATUS_ROW - 1], COLOR_NORMAL, SCREEN_COLS);
    const unsigned char title[] = "    P A C - G A L         Al J. Jim\202nez, May 1982";
    for (unsigned c = 0; c < sizeof(title) - 1; c++) {
        put(g, STATUS_ROW, 27 + (int)c, title[c], c < 18 ? COLOR_BRIGHT : COLOR_NORMAL);
    }
    const char *label = i18n_text(I18N_DOTS);
    for (int c = 0; label[c]; c++) {
        put(g, STATUS_ROW, c, label[c], COLOR_NORMAL);
    }
    g->status_dots = -1;
    g->player = (Actor){START_ROW, START_COL, 0, 0, MAZE_SPACE, COLOR_NORMAL, 0};
    for (int i = 0; i < GHOSTS; i++) {
        int s = random_bit(g) ? 1 : -1, axis = (int)random_bit(g);
        g->ghost[i] = (Actor){PEN_ROW, i + PEN_COL, axis * s, (1 - axis) * s, MAZE_SPACE, COLOR_NORMAL, 0};
    }
    game_status(g);
}

void game_init(Game *g, uint32_t seed) {
    initialize(g, seed, 5);
}

/* Il Remix scava un labirinto a caso dentro una cornice rettangolare. Lo scavo passa da ogni
   stanza, quindi tutto è collegato; poi si aprono altri muri per allargare le strade. */
void game_init_remix(Game *g, uint32_t seed, unsigned level) {
    memset(g, 0, sizeof *g);
    g->rng = ((seed & 65535u) << 8) | 5u;
    g->remix = 1;
    g->level = (int)level;
    g->lives = MAX_LIVES;
    g->status_dots = -1;
    g->status_lives = 0;
    memset(g->ch, MAZE_WALL, sizeof g->ch);
    memset(g->attr, COLOR_NORMAL, sizeof g->attr);
    /* I muri riempiono tutto il campo, ma la riga in basso parte vuota e nera, come
       nell'originale. */
    memset(g->ch[STATUS_ROW - 1], MAZE_SPACE, sizeof g->ch[STATUS_ROW - 1]);
    int seen[11][19] = {{0}}, sr[209], sc[209], top = 1;
    sr[0] = 3;
    sc[0] = 1;
    seen[0][0] = 1;
    put(g, 3, 2, MAZE_SPACE, COLOR_NORMAL);
    while (top) {
        int r = sr[top - 1], c = sc[top - 1], opts[4], n = 0;
        const int dr[4] = {-2, 2, 0, 0}, dc[4] = {0, 0, -2, 2};
        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d], nc = c + dc[d];
            if (nr >= 3 && nr <= 23 && nc >= 1 && nc <= 37 && !seen[(nr - 3) / 2][(nc - 1) / 2]) {
                opts[n++] = d;
            }
        }
        if (!n) {
            top--;
            continue;
        }
        int d = opts[(int)(random_value(g) * n)], nr = r + dr[d], nc = c + dc[d];
        seen[(nr - 3) / 2][(nc - 1) / 2] = 1;
        put(g, r + dr[d] / 2, (c + dc[d] / 2) * 2, MAZE_SPACE, COLOR_NORMAL);
        put(g, nr, nc * 2, MAZE_SPACE, COLOR_NORMAL);
        sr[top] = nr;
        sc[top++] = nc;
    }
    /* Apre qualche muro a caso: le strade già collegate restano collegate. */
    for (int r = 2; r < MAZE_ROWS; r++) {
        for (int c = 2; c < 39; c++) {
            if (g->ch[r - 1][c * 2] == MAZE_WALL && random_value(g) < .42f) {
                int horiz =
                    (g->ch[r - 1][(c - 1) * 2] == MAZE_SPACE && g->ch[r - 1][(c + 1) * 2] == MAZE_SPACE);
                int vert =
                    (r > 1 && r < 24 && g->ch[r - 2][c * 2] == MAZE_SPACE && g->ch[r][c * 2] == MAZE_SPACE);
                if (horiz || vert) {
                    put(g, r, c * 2, MAZE_SPACE, COLOR_NORMAL);
                }
            }
        }
    }
    /* La riga 2 era rimasta tutta muro e il bordo in alto sembrava doppio. La si apre dopo lo
       scavo, così i numeri casuali restano gli stessi. */
    for (int c = 1; c < 78; c++) {
        put(g, 2, c, MAZE_SPACE, COLOR_NORMAL);
    }
    /* Anche la colonna 38 resta fuori dallo scavo e farebbe un secondo muro a destra: si apre,
       così la cornice è spessa una sola casella. */
    for (int r = 3; r <= 23; r++) {
        put(g, r, 76, MAZE_SPACE, COLOR_NORMAL);
    }
    /* La stanza degli avversari, tutta vuota. */
    for (int r = 12; r <= 15; r++) {
        for (int c = 17; c <= 22; c++) {
            put(g, r, c * 2, MAZE_SPACE, COLOR_NORMAL);
        }
    }
    /* Libera un pezzetto davanti alla porta, altrimenti un muro a caso potrebbe chiudere dentro
       gli avversari. */
    for (int r = 9; r <= 11; r++) {
        for (int c = 19; c <= 20; c++) {
            put(g, r, c * 2, MAZE_SPACE, COLOR_NORMAL);
        }
    }
    /* Allarga la riga di mezzo, così restano raggiungibili le caselle sopra i due
       angoli della stanza. */
    for (int c = 17; c <= 22; c++) {
        put(g, 10, c * 2, MAZE_SPACE, COLOR_NORMAL);
    }
    /* Un corridoio per lato lungo la stanza: senza, qualche puntino potrebbe restare isolato
       vicino al muro. */
    for (int r = 9; r <= 19; r++) {
        put(g, r, 30, MAZE_SPACE, COLOR_NORMAL);
        put(g, r, 48, MAZE_SPACE, COLOR_NORMAL);
    }
    /* Il passaggio sotto la stanza unisce i due corridoi. */
    for (int c = 17; c <= 22; c++) {
        put(g, 18, c * 2, MAZE_SPACE, COLOR_NORMAL);
    }
    /* Disegna i muri della stanza, con una porta di due caselle in alto. */
    put(g, 12, 16 * 2, MAZE_CORNER_NW, COLOR_NORMAL);
    put(g, 12, 23 * 2, MAZE_CORNER_NE, COLOR_NORMAL);
    for (int c = 17; c <= 18; c++) {
        put(g, 12, c * 2, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    }
    for (int c = 21; c <= 22; c++) {
        put(g, 12, c * 2, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    }
    for (int r = 13; r <= 15; r++) {
        put(g, r, 16 * 2, MAZE_VERTICAL, COLOR_NORMAL);
        put(g, r, 23 * 2, MAZE_VERTICAL, COLOR_NORMAL);
    }
    put(g, 16, 16 * 2, MAZE_CORNER_SW, COLOR_NORMAL);
    put(g, 16, 23 * 2, MAZE_CORNER_SE, COLOR_NORMAL);
    for (int c = 17; c <= 22; c++) {
        put(g, 16, c * 2, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    }
    /* Le due uscite laterali cambiano posto a ogni labirinto e danno sempre su una
       strada aperta. */
    g->tunnel_left_row = 3 + 2 * (int)(random_value(g) * 11.f);
    g->tunnel_right_row = 3 + 2 * (int)(random_value(g) * 11.f);
    if (g->tunnel_right_row == g->tunnel_left_row) {
        g->tunnel_right_row = g->tunnel_right_row == 23 ? 3 : g->tunnel_right_row + 2;
    }
    put(g, g->tunnel_left_row, 0, MAZE_RAIL, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 78, MAZE_RAIL, COLOR_NORMAL);
    put(g, g->tunnel_left_row, 2, MAZE_SPACE, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 76, MAZE_SPACE, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 74, MAZE_SPACE, COLOR_NORMAL);
    /* Il giocatore parte da una casella sicuramente aperta; i punti speciali stanno
       vicino agli angoli. */
    put(g, START_ROW, START_COL * 2, MAZE_SPACE, COLOR_NORMAL);
    g->player = (Actor){START_ROW, START_COL, 0, 0, MAZE_SPACE, COLOR_NORMAL, 0};
    int powers[4][2] = {{3, 3}, {3, 35}, {23, 3}, {23, 35}};
    for (int r = 2; r < MAZE_ROWS; r++) {
        for (int c = 1; c < 39; c++) {
            if (g->ch[r - 1][c * 2] == MAZE_SPACE) {
                int power = 0;
                for (int i = 0; i < 4; i++) {
                    if (powers[i][0] == r && powers[i][1] == c) {
                        power = 1;
                    }
                }
                /* La casella di partenza resta vuota, come nel labirinto classico:
                   un puntino nascosto lì si perdeva, ma restava nel conto, se si
                   perdeva una vita prima di mangiarlo. */
                if (r == START_ROW && c == START_COL) {
                    continue;
                }
                if (!(r >= 12 && r <= 15 && c >= 17 && c <= 22)) {
                    put(g, r, c * 2, MAZE_DOT, power ? COLOR_POWER : COLOR_NORMAL);
                    g->dots++;
                }
            }
        }
    }
    g->player.under = tile(g, START_ROW, START_COL);
    put(g, START_ROW, START_COL * 2, GLYPH_PLAYER, COLOR_NORMAL);
    for (int i = 0; i < GHOSTS; i++) {
        g->ghost[i] = (Actor){PEN_ROW, i + PEN_COL, 0, i % 2 ? 1 : -1, MAZE_SPACE, COLOR_NORMAL, 0};
        put(g, PEN_ROW, (i + PEN_COL) * 2, i + GLYPH_GHOST, COLOR_NORMAL);
    }
    /* Ogni casella è larga due caratteri. Il secondo diventa muro solo se ha un muro da tutte e
       due le parti. */
    for (int r = 1; r <= MAZE_ROWS; r++) {
        for (int c = 0; c < 39; c++) {
            int left = g->ch[r - 1][c * 2], right = g->ch[r - 1][(c + 1) * 2];
            int left_wall = left == MAZE_WALL, right_wall = right == MAZE_WALL;
            put(g, r, c * 2 + 1, left_wall && right_wall ? MAZE_WALL : MAZE_SPACE, COLOR_NORMAL);
        }
    }
    /* Rimette a posto la cornice: un solo carattere per lato e l'ultima colonna vuota, come
       nell'originale. */
    for (int r = 1; r <= MAZE_ROWS; r++) {
        if (r == 1 || r == MAZE_ROWS) {
            put(g, r, 79, MAZE_SPACE, COLOR_NORMAL);
            continue;
        }
        if (r != g->tunnel_left_row) {
            put(g, r, 0, MAZE_WALL, COLOR_NORMAL);
        }
        put(g, r, 1, MAZE_SPACE, COLOR_NORMAL);
        if (r != g->tunnel_right_row) {
            put(g, r, 78, MAZE_WALL, COLOR_NORMAL);
        }
        put(g, r, 79, MAZE_SPACE, COLOR_NORMAL);
    }
    /* In alto e in basso usa i mezzi blocchi dell'originale: con quelli interi la
       cornice sembra doppia. */
    for (int c = 0; c < 79; c++) {
        put(g, 1, c, MAZE_LOWER_WALL, COLOR_NORMAL);
        put(g, MAZE_ROWS, c, MAZE_UPPER_WALL, COLOR_NORMAL);
    }
    put(g, 1, 79, MAZE_SPACE, COLOR_NORMAL);
    put(g, MAZE_ROWS, 79, MAZE_SPACE, COLOR_NORMAL);
    /* A destra l'unica apertura è l'uscita laterale. */
    put(g, g->tunnel_right_row, 78, MAZE_SPACE, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 79, MAZE_SPACE, COLOR_NORMAL);
    put(g, g->tunnel_left_row, 0, MAZE_RAIL, COLOR_NORMAL);
    put(g, g->tunnel_left_row, 1, MAZE_SPACE, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 78, MAZE_RAIL, COLOR_NORMAL);
    put(g, g->tunnel_right_row, 79, MAZE_SPACE, COLOR_NORMAL);
    /* Completa i muri della stanza anche nelle mezze colonne; resta aperta solo la
       porta in alto. */
    put(g, 12, 33, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    put(g, 12, 35, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    put(g, 12, 37, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    put(g, 12, 43, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    put(g, 12, 45, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    /* Un solo segno per lato: una seconda riga sembrerebbe un muro in mezzo alla stanza. */
    put(g, 16, 33, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    for (int c = 35; c <= 45; c += 2) {
        put(g, 16, c, MAZE_DOUBLE_RAIL, COLOR_NORMAL);
    }
    /* Pulisce l'interno della stanza, anche dove lo scavo ha lasciato qualcosa. */
    for (int r = 13; r <= 15; r++) {
        for (int c = 35; c <= 45; c += 2) {
            put(g, r, c, MAZE_SPACE, COLOR_NORMAL);
        }
    }
    const char *label = i18n_text(I18N_DOTS);
    for (int c = 0; label[c]; c++) {
        put(g, STATUS_ROW, c, label[c], COLOR_NORMAL);
    }
    char title[50];
    snprintf(title, sizeof title, i18n_text(I18N_LEVEL_FMT), level);
    for (unsigned c = 0; c < strlen(title); c++) {
        put(g, STATUS_ROW, 27 + (int)c, title[c], COLOR_BRIGHT);
    }
    game_status(g);
}

void game_restart(Game *g, uint32_t seed) {
    /* L'originale non cancellava la riga in basso. Si tengono le sue scritte vecchie e si
       riscrivono solo i pezzi che riscriveva lui. */
    unsigned char chars[SCREEN_COLS], attrs[SCREEN_COLS];
    memcpy(chars, g->ch[STATUS_ROW - 1], SCREEN_COLS);
    memcpy(attrs, g->attr[STATUS_ROW - 1], SCREEN_COLS);
    unsigned low_byte = g->rng & 255u;
    initialize(g, seed, low_byte);
    for (int c = 0; c < SCREEN_COLS; c++) {
        if (!((c <= 8) || (c >= 14 && c <= 16) || (c >= 27 && c <= 75))) {
            g->ch[STATUS_ROW - 1][c] = chars[c];
            g->attr[STATUS_ROW - 1][c] = attrs[c];
        }
    }
}

void game_direction(Game *g, int dy, int dx) {
    /* La direzione chiesta è separata da quella in cui ci si sta muovendo, come nell'originale. */
    g->requested_dy = dy;
    g->requested_dx = dx;
}

static void snapshot(Game *g, int effect) {
    memcpy(g->effect_ch, g->ch, sizeof g->ch);
    memcpy(g->effect_attr, g->attr, sizeof g->attr);
    g->effect = effect;
}

static void die(Game *g, int row, int col) {
    put(g, g->player.row, g->player.col * 2, g->player.under, COLOR_NORMAL);
    put(g, row, col * 2, GLYPH_PLAYER_DEAD, COLOR_POWER);
    snapshot(g, SOUND_DEATH);
    event(g, SOUND_DEATH);
    if (g->dots > 300 && g->aggression < .1f) {
        g->aggression *= 2;
    }
    if (g->lives <= 1) {
        g->ended = GAME_OVER;
        game_status(g);
        return;
    }
    --g->lives;
    for (int i = 0; i < GHOSTS; i++) {
        Actor *a = &g->ghost[i];
        put(g, a->row, a->col * 2, a->under, COLOR_NORMAL);
        a->under = MAZE_SPACE;
        a->color = COLOR_NORMAL;
        a->row = PEN_ROW;
        a->col = i + PEN_COL + 1;
        a->timer = 0;
    }
    g->player.row = START_ROW;
    g->player.col = START_COL;
    g->player.under = MAZE_SPACE;
    g->player.dy = g->player.dx = g->requested_dy = g->requested_dx = 0;
    game_status(g);
}

static void eat(Game *g, int row, int col) {
    put(g, g->player.row, g->player.col * 2, g->player.under, COLOR_NORMAL);
    put(g, row, col * 2, GLYPH_PLAYER_EATING, COLOR_POWER);
    snapshot(g, SOUND_EAT);
    event(g, SOUND_EAT);
    g->aggression *= .5f;
    if (g->lives < MAX_LIVES) {
        g->lives++;
    }
    for (int i = 0; i < GHOSTS; i++) {
        Actor *a = &g->ghost[i];
        a->timer = (int16_t)(a->timer - 1);
        if (a->row == row && a->col == col) {
            a->color = COLOR_NORMAL;
            a->row = PEN_ROW;
            a->col = i + PEN_COL;
            if (a->under == MAZE_DOT) {
                g->dots--;
            }
            a->under = MAZE_SPACE;
        }
    }
}

void game_player_step(Game *g) {
    if (g->ended) {
        return;
    }
    Actor *p = &g->player;
    int row = p->row + g->requested_dy, col = p->col + g->requested_dx;
    int ch = tile(g, row, col), desired = 0;
    if (remix_portal_target(g, &row, &col)) {
        ch = tile(g, row, col);
        desired = floor_tile(ch);
    }
    if (!desired && (floor_tile(ch) || ghost_tile(ch))) {
        desired = 1;
    } else if (row == 12 && ch == MAZE_RAIL) {
        col = 39 - p->col;
        ch = tile(g, row, col);
        desired = floor_tile(ch);
    }
    if (!desired) {
        row = p->row + p->dy;
        col = p->col + p->dx;
        ch = tile(g, row, col);
        if (remix_portal_target(g, &row, &col)) {
            ch = tile(g, row, col);
        }
        if (!floor_tile(ch) && !ghost_tile(ch) && row == 12 && ch == MAZE_RAIL) {
            col = 39 - p->col;
            ch = tile(g, row, col);
        }
        if (!floor_tile(ch) && !ghost_tile(ch)) {
            p->dy = p->dx = 0;
            event(g, SOUND_WALL);
            /* Contro un muro si suona e si resta fermi. L'originale faceva lo stesso giro. */
            return;
        }
    }
    if (ghost_tile(ch)) {
        if (attr(g, row, col) <= COLOR_NORMAL) {
            die(g, row, col);
            return;
        }
        eat(g, row, col);
        desired = 0;
    } else if (attr(g, row, col) > COLOR_NORMAL) {
        int t = (int)nearbyintf(((float)g->dots / 5.f + 20.f) / (float)(g->lives * g->lives));
        for (int i = 0; i < GHOSTS; i++) {
            g->ghost[i].color = COLOR_POWER;
            g->ghost[i].timer = t;
        }
        event(g, SOUND_POWER);
    }
    if (desired) {
        p->dy = g->requested_dy;
        p->dx = g->requested_dx;
    }
    put(g, p->row, p->col * 2, p->under, COLOR_NORMAL);
    put(g, row, col * 2, GLYPH_PLAYER, COLOR_NORMAL);
    p->row = row;
    p->col = col;
    p->under = MAZE_SPACE;
    if (ch == MAZE_DOT && g->dots > 0) {
        g->dots--;
        event(g, SOUND_DOT);
    } else {
        int previous = g->sound;
        event(g, SOUND_FLOOR);
        if (previous == SOUND_EAT) {
            g->sound = previous;
        }
    }
    if (g->dots < 1) {
        g->ended = GAME_WON;
    }
    if (g->dots < 50) {
        g->aggression *= .5f;
    }
    game_status(g);
}

static void ghost_collision(Game *g, Actor *a) {
    int row = a->row, col = a->col;
    if (a->color <= COLOR_NORMAL) {
        die(g, row, col);
        return;
    }
    eat(g, row, col);
    put(g, g->player.row, g->player.col * 2, g->player.under, COLOR_NORMAL);
    put(g, row, col * 2, GLYPH_PLAYER, COLOR_NORMAL);
    g->player.row = row;
    g->player.col = col;
    g->player.under = MAZE_SPACE;
    event(g, SOUND_FLOOR);
    g->sound = SOUND_EAT;
    if (g->dots < 1) {
        g->ended = GAME_WON;
    }
    if (g->dots < 50) {
        g->aggression *= .5f;
    }
    game_status(g);
}

/* Ordine delle prove, uguale all'originale: inseguire (se tocca), andare dritto, girare da un
   lato a caso, girare dall'altro, tornare indietro. */
void game_ghost_step(Game *g) {
    if (g->ended) {
        return;
    }
    for (int i = 0; i < GHOSTS; i++) {
        Actor *a = &g->ghost[i];
        a->timer = (int16_t)(a->timer - 1);
        int r = a->row, c = a->col, chosen = 0, ch = a->under;
        int nr = r, nc = c, move_dy = a->dy, move_dx = a->dx;
        int centre = c >= 18 && c <= 23;
        int turn = centre && r > 12 && r < 16;
        int chase = 0;
        if (!(centre && (r == 11 || r == 12)) && !turn) {
            chase = random_value(g) > g->aggression;
        }
        int dy[6], dx[6], n = 0;
        if (chase) {
            if (a->dy == 0 && r != g->player.row) {
                dy[n] = sign(g->player.row - r);
                dx[n++] = 0;
            }
            if (a->dx == 0 && c != g->player.col) {
                dy[n] = 0;
                dx[n++] = sign(g->player.col - c);
            }
        }
        if (!turn) {
            dy[n] = a->dy;
            dx[n++] = a->dx;
        }
        /* Il numero casuale per girare si consuma solo se inseguire e andare dritto
           non sono riusciti. */
        for (int j = 0; j < n; j++) {
            int tr = r + dy[j], tc = c + dx[j], t = tile(g, tr, tc);
            if (remix_portal_target(g, &tr, &tc)) {
                t = tile(g, tr, tc);
            }
            if (t == GLYPH_PLAYER) {
                ghost_collision(g, a);
                return;
            }
            if (floor_tile(t)) {
                nr = tr;
                nc = tc;
                ch = t;
                move_dy = dy[j];
                move_dx = dx[j];
                chosen = 1;
                break;
            }
        }
        if (!chosen) {
            int s = random_bit(g) ? 1 : -1;
            int turns_y[] = {a->dx * s, -a->dx * s, -a->dy};
            int turns_x[] = {a->dy * s, -a->dy * s, -a->dx};
            for (int j = 0; j < 3; j++) {
                int tr = r + turns_y[j], tc = c + turns_x[j], t = tile(g, tr, tc);
                if (remix_portal_target(g, &tr, &tc)) {
                    t = tile(g, tr, tc);
                }
                if (t == GLYPH_PLAYER) {
                    ghost_collision(g, a);
                    return;
                }
                if (floor_tile(t)) {
                    nr = tr;
                    nc = tc;
                    ch = t;
                    move_dy = turns_y[j];
                    move_dx = turns_x[j];
                    chosen = 1;
                    break;
                }
            }
        }
        if (chosen) {
            a->dy = move_dy;
            a->dx = move_dx;
        }
        put(g, r, c * 2, a->under, COLOR_NORMAL);
        if (a->timer <= 0) {
            a->color = COLOR_NORMAL;
        }
        put(g, nr, nc * 2, i + GLYPH_GHOST, a->color);
        a->row = nr;
        a->col = nc;
        a->under = ch;
    }
    g->ticks++;
}
