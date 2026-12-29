/* Partite Remix con avversari veri: a ogni mossa i puntini nella mappa devono essere quanti ne
   segna il contatore, altrimenti il livello non finirebbe mai. Le vite si ricaricano, cosi'
   capitano molte morti e molti pasti. uso: partite primo quanti mosse */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/game.h"
#include "../../src/i18n.h"

const char *i18n_text(I18nKey k) {
    (void)k;
    return "";
}

static Game g;
static const int DY[4] = {-1, 1, 0, 0}, DX[4] = {0, 0, -1, 1};

static int vicina(int r, int c, int d, int *y, int *x) {
    *y = r + DY[d];
    *x = c + DX[d];
    if (*y == g.tunnel_left_row && *x == 0) {
        *y = g.tunnel_right_row;
        *x = 38;
    } else if (*y == g.tunnel_right_row && *x == 39) {
        *y = g.tunnel_left_row;
        *x = 1;
    }
    if (*y < 1 || *y > 24 || *x < 0 || *x > 39) {
        return 0;
    }
    int t = g.ch[*y - 1][*x * 2];
    return t == 32 || t == 249 || (t >= 1 && t <= 6);
}

static int punti(void) {
    int n = 0;
    for (int r = 0; r < 24; r++) {
        for (int c = 0; c < 40; c++) {
            n += g.ch[r][c * 2] == 249;
        }
    }
    for (int i = 0; i < 4; i++) {
        n += g.ghost[i].under == 249;
    }
    return n + (g.player.under == 249);
}

/* direzione verso il puntino piu' vicino, evitando se si puo' le caselle accanto agli avversari */
static int scegli(int prudente) {
    static short da[25][40];
    static int cr[960], cc[960];
    memset(da, -1, sizeof da);
    int h = 0, t = 1;
    cr[0] = g.player.row;
    cc[0] = g.player.col;
    da[cr[0]][cc[0]] = 9;
    while (h < t) {
        int r = cr[h], c = cc[h++];
        if (h > 1 && g.ch[r - 1][c * 2] == 249) {
            return da[r][c];
        }
        for (int d = 0; d < 4; d++) {
            int y, x;
            if (!vicina(r, c, d, &y, &x) || da[y][x] >= 0) {
                continue;
            }
            if (prudente) {
                int male = 0;
                for (int i = 0; i < 4; i++) {
                    if (g.ghost[i].color <= 7 &&
                        abs(g.ghost[i].row - y) + abs(g.ghost[i].col - x) <= prudente) {
                        male = 1;
                    }
                }
                if (male) {
                    continue;
                }
            }
            da[y][x] = h == 1 ? d : da[r][c];
            cr[t] = y;
            cc[t++] = x;
        }
    }
    return -1;
}

int main(int n, char **v) {
    int primo = atoi(v[1]), quanti = atoi(v[2]), mosse = atoi(v[3]), sfasati = 0, vinti = 0;
    long morti = 0, pasti = 0, tot = 0;
    for (int s = primo; s < primo + quanti; s++) {
        game_init_remix(&g, (uint32_t)s, 1);
        int m = 0;
        for (; m < mosse && !g.ended; m++) {
            int d = scegli(3);
            if (d < 0) {
                d = scegli(1);
            }
            if (d < 0) {
                d = scegli(0);
            }
            /* a volte lui e gli avversari girano in tondo all'infinito: ogni tanto cambia strada */
            if (m > 1500) {
                static unsigned caso = 1;
                caso = caso * 1103515245u + 12345u;
                if ((caso >> 16) % 12 == 0) {
                    d = (caso >> 24) & 3;
                }
            }
            if (d >= 0 && d < 4) {
                game_direction(&g, DY[d], DX[d]);
            }
            g.lives = 3;
            g.event_count = 0;
            g.effect = 0;
            game_player_step(&g);
            if (g.effect == 3) {
                morti++;
            } else if (g.effect == 4) {
                pasti++;
            }
            int prima = g.effect;
            g.lives = 3;
            game_ghost_step(&g);
            if (g.effect != prima) {
                if (g.effect == 3) {
                    morti++;
                } else {
                    pasti++;
                }
            }
            if (punti() != g.dots) {
                if (++sfasati <= 2) {
                    printf("SFASATO seme %d mossa %d mappa %d contatore %d\n", s, m, punti(), g.dots);
                }
                break;
            }
        }
        if (!g.ended && punti() == g.dots) {
            printf("SOSPESA seme %d punti %d giocatore %d,%d", s, g.dots, g.player.row, g.player.col);
            for (int r = 1; r <= 24; r++) {
                for (int c = 0; c < 40; c++) {
                    if (g.ch[r - 1][c * 2] == 249 && g.dots < 6) {
                        printf(" puntino %d,%d", r, c);
                    }
                }
            }
            puts("");
        }
        tot += m;
        vinti += g.ended == 1;
    }
    printf("partite %d mosse %ld morti %ld pasti %ld vinte %d sfasate %d\n", quanti, tot, morti, pasti, vinti,
           sfasati);
    return sfasati != 0;
}
