/* Prova TUTTI i 65536 labirinti Remix possibili: il seme ha 16 bit, non ne esistono altri. In
   ognuno un giocatore percorre tutto con le vere regole di game.c, passando anche dai tunnel, e
   deve vincere. uso: labirinti primo quanti */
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

static int libera(int r, int c) {
    if (r < 1 || r > 24 || c < 0 || c > 39) {
        return 0;
    }
    int t = g.ch[r - 1][c * 2];
    return t == 32 || t == 249 || t == 1;
}

/* casella raggiunta andando in una direzione, tunnel compresi; 0 = muro */
static int vicina(int r, int c, int d, int *nr, int *nc) {
    int y = r + DY[d], x = c + DX[d];
    if (y == g.tunnel_left_row && x == 0) {
        y = g.tunnel_right_row;
        x = 38;
    } else if (y == g.tunnel_right_row && x == 39) {
        y = g.tunnel_left_row;
        x = 1;
    }
    *nr = y;
    *nc = x;
    return libera(y, x);
}

static int muovi(int d) {
    int r, c;
    if (!vicina(g.player.row, g.player.col, d, &r, &c)) {
        return 0;
    }
    g.event_count = 0;
    game_direction(&g, DY[d], DX[d]);
    game_player_step(&g);
    return g.player.row == r && g.player.col == c;
}

static unsigned char visti[25][40];
static int errore_mossa;

static void percorri(void) { /* visita in profondita', tornando sui propri passi */
    int r = g.player.row, c = g.player.col;
    visti[r][c] = 1;
    for (int d = 0; d < 4 && !g.ended && !errore_mossa; d++) {
        int nr, nc;
        if (!vicina(r, c, d, &nr, &nc) || visti[nr][nc]) {
            continue;
        }
        if (!muovi(d)) {
            errore_mossa = 1;
            return;
        }
        if (g.ended) {
            return;
        }
        percorri();
        if (g.ended || errore_mossa) {
            return;
        }
        int via = -1;
        for (int e = 0; e < 4; e++) {
            int y, x;
            if (vicina(nr, nc, e, &y, &x) && y == r && x == c) {
                via = e;
            }
        }
        if (via < 0 || !muovi(via)) {
            errore_mossa = 1;
            return;
        }
    }
}

int main(int n, char **v) {
    int primo = atoi(v[1]), quanti = atoi(v[2]);
    int guasti = 0, min_punti = 9999, max_punti = 0, min_dist = 999, seme_min = 0, seme_max = 0,
        seme_dist = 0, prigioni = 0, max_vicoli = 0, seme_vicoli = 0, max_fondo = 0, seme_fondo = 0;
    long vicoli = 0;
    for (int s = primo; s < primo + quanti; s++) {
        game_init_remix(&g, (uint32_t)s, 1);
        int fant[4][2], perche = 0;
        for (int i = 0; i < 4; i++) {
            Actor *a = &g.ghost[i];
            fant[i][0] = a->row;
            fant[i][1] = a->col;
            g.ch[a->row - 1][a->col * 2] = (unsigned char)a->under;
        }
        /* distanze dal giocatore: servono per i conti e per vedere se gli avversari
           escono di casa */
        static int dist[25][40], cr[960], cc[960];
        memset(dist, -1, sizeof dist);
        int h = 0, t = 1;
        cr[0] = g.player.row;
        cc[0] = g.player.col;
        dist[cr[0]][cc[0]] = 0;
        while (h < t) {
            int r = cr[h], c = cc[h++];
            for (int d = 0; d < 4; d++) {
                int y, x;
                if (vicina(r, c, d, &y, &x) && dist[y][x] < 0) {
                    dist[y][x] = dist[r][c] + 1;
                    cr[t] = y;
                    cc[t++] = x;
                }
            }
        }
        int punti = 0, fuori = 0, grandi = 0, vic = 0;
        for (int r = 1; r <= 24; r++) {
            for (int c = 0; c < 40; c++) {
                if (g.ch[r - 1][c * 2] == 249) {
                    punti++;
                    if (dist[r][c] < 0) {
                        fuori++;
                    }
                    if (g.attr[r - 1][c * 2] & 128) {
                        grandi++;
                    }
                }
                if (libera(r, c) && dist[r][c] >= 0) {
                    int u = 0, y, x;
                    for (int d = 0; d < 4; d++) {
                        u += vicina(r, c, d, &y, &x);
                    }
                    if (u == 1) {
                        vic++;
                        int py = 0, px = 0, yy = r, xx = c, l = 1; /* quanto e' lungo il vicolo cieco */
                        for (;;) {
                            int k = 0, ny = 0, nx = 0;
                            for (int d = 0; d < 4; d++) {
                                if (vicina(yy, xx, d, &y, &x) && !(y == py && x == px)) {
                                    k++;
                                    ny = y;
                                    nx = x;
                                }
                            }
                            if (k != 1 || l > 99) {
                                break;
                            }
                            py = yy;
                            px = xx;
                            yy = ny;
                            xx = nx;
                            l++;
                        }
                        if (l > max_fondo) {
                            max_fondo = l;
                            seme_fondo = s;
                        }
                    }
                }
            }
        }
        vicoli += vic;
        if (vic > max_vicoli) {
            max_vicoli = vic;
            seme_vicoli = s;
        }
        for (int i = 0; i < 4; i++) {
            int d = dist[fant[i][0]][fant[i][1]];
            if (d < 0) {
                prigioni++;
            } else if (d < min_dist) {
                min_dist = d;
                seme_dist = s;
            }
        }
        if (fuori) {
            perche |= 1;
        }
        if (punti + (g.player.under == 249) != g.dots) {
            perche |= 2;
        }
        if (grandi != 4) {
            perche |= 4;
        }
        if (g.tunnel_left_row == g.tunnel_right_row) {
            perche |= 8;
        }
        if (g.dots < min_punti) {
            min_punti = g.dots;
            seme_min = s;
        }
        if (g.dots > max_punti) {
            max_punti = g.dots;
            seme_max = s;
        }
        memset(visti, 0, sizeof visti);
        errore_mossa = 0;
        percorri();
        if (errore_mossa) {
            perche |= 16;
        }
        if (g.ended != 1) {
            perche |= 32;
        }
        if (perche) {
            guasti++;
            if (guasti <= 3) {
                printf("GUASTO seme %d motivo %d punti rimasti %d\n", s, perche, g.dots);
            }
        }
    }
    printf("provati %d guasti %d prigioni %d punti %d(%d) %d(%d) distanza %d(%d) vicoli %ld max %d(%d) fondo "
           "%d(%d)\n",
           quanti, guasti, prigioni, min_punti, seme_min, max_punti, seme_max, min_dist, seme_dist, vicoli,
           max_vicoli, seme_vicoli, max_fondo, seme_fondo);
    return guasti || prigioni;
}
