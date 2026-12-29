/* Disegno: il labirinto e' fatto di caratteri, i personaggi sono sprite. */
#include "macchina.h"
#include "../../src/font.h"
#include <string.h>
Pezzo pezzi[5];
volatile uint16_t passo_pezzi = 60;
volatile uint8_t scavo;
uint8_t colore_muri = AZZURRO, a_colori;
/* In bianco e nero restano solo i grigi: chiaro per quasi tutto, bianco per cio' che
   deve spiccare. */
static const uint8_t grigi[16] = {NERO,          BIANCO,        GRIGIO_CHIARO, GRIGIO_CHIARO,
                                  GRIGIO_CHIARO, GRIGIO_CHIARO, GRIGIO_CHIARO, BIANCO,
                                  GRIGIO_CHIARO, GRIGIO_CHIARO, GRIGIO_CHIARO, GRIGIO_SCURO,
                                  GRIGIO,        BIANCO,        GRIGIO_CHIARO, GRIGIO_CHIARO};

uint8_t tinta(uint8_t colore) {
    return a_colori ? colore : grigi[colore];
}

static uint8_t riga_scavo, bit_alto[5] = {1, 2, 4, 8, 16};
#define IN_PUNTI(casella) ((uint16_t)(casella) << 10) /* 8 punti da 128 parti */

static void figura_da_carattere(uint8_t figura, uint8_t carattere) {
    uint8_t *d = DISEGNI + (uint16_t)figura * 64;
    memset(d, 0, 64);
    for (uint8_t y = 0; y < 8; y++) {
        d[(uint8_t)(y * 3)] = font[carattere][y];
    }
}

void schermo_prepara(void) {
    memcpy(CARATTERI, font, 2048);
    memset(DISEGNI, 0, (FIGURA_SVANISCE + 1) * 64);
    figura_da_carattere(FIGURA_FACCIA, 1);
    figura_da_carattere(FIGURA_BOCCA, 1);
    /* Seconda posa: la bocca si apre. */
    DISEGNI[64 + 4 * 3] = 0xBD;
    DISEGNI[64 + 5 * 3] = 0xBD;
    figura_da_carattere(FIGURA_PIENA, 2);
    for (uint8_t i = 0; i < 4; i++) {
        figura_da_carattere(FIGURA_FANTASMI + i, 3 + i);
    }
    REG(0xDD00) &= 0xFC;
    REG(0xD018) = 0xA8;
    REG(0xD016) = 8;
    REG(0xD015) = 0;
    REG(0xD017) = REG(0xD01B) = REG(0xD01C) = REG(0xD01D) = 0;
    REG(0xD020) = REG(0xD021) = NERO;
    schermo_pulisci();
    REG(0xD011) = 0x1B;
}

void schermo_pulisci(void) {
    pezzi_nascondi();
    memset(SCHERMO, 32, 1000);
}

void riga_vuota(uint8_t riga) {
    memset(SCHERMO + (uint16_t)riga * 40, 32, 40);
}

void scrivi(uint8_t riga, uint8_t colonna, const char *t, uint8_t colore) {
    uint16_t posto = (uint16_t)riga * 40 + colonna;
    uint8_t *s = SCHERMO + posto, *k = COLORI + posto;
    colore = tinta(colore);
    for (uint8_t i = 0; t[i]; i++) {
        s[i] = (uint8_t)t[i];
        k[i] = colore;
    }
}

void scrivi_centro(uint8_t riga, const char *t, uint8_t colore) {
    riga_vuota(riga);
    scrivi(riga, (uint8_t)((40 - strlen(t)) / 2), t, colore);
}

uint8_t scrivi_numero(uint8_t riga, uint8_t colonna, uint16_t n, uint8_t colore) {
    static const uint16_t pesi[5] = {10000, 1000, 100, 10, 1};
    char cifre[6];
    uint8_t q = 0;
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t c = '0';
        while (n >= pesi[i]) {
            n -= pesi[i];
            c++;
        }
        if (q || c != '0' || i == 4) {
            cifre[q++] = (char)c;
        }
    }
    cifre[q] = 0;
    scrivi(riga, colonna, cifre, colore);
    return q;
}

/* Il gioco scrive i personaggi dentro la mappa; qui si mostra invece quello che hanno sotto. */
void casella(const Game *g, uint8_t riga, uint8_t colonna) {
    uint16_t posto = (uint16_t)riga * 40 + colonna;
    uint8_t c = g->ch[riga][(uint8_t)(colonna * 2)], k = colore_muri;
    uint8_t speciale = g->attr[riga][(uint8_t)(colonna * 2)] & 128;
    if (c >= 3 && c <= 6) {
        c = (uint8_t)g->ghost[c - 3].under;
        speciale = 0;
    } else if (c < 3 || c == 168) {
        c = 32;
    }
    if (c == 249) {
        if (speciale) {
            c = PUNTO_SPECIALE;
            k = tinta(GIALLO);
        } else {
            k = GRIGIO_CHIARO;
        }
    }
    SCHERMO[posto] = c;
    COLORI[posto] = k;
}

/* Regola del gioco originale: un punto speciale calpestato da un avversario diventa normale. */
void spegni_speciale(uint8_t riga, uint8_t colonna) {
    uint16_t posto = (uint16_t)riga * 40 + colonna;
    if (SCHERMO[posto] == PUNTO_SPECIALE) {
        SCHERMO[posto] = 249;
        COLORI[posto] = GRIGIO_CHIARO;
    }
}

void labirinto(const Game *g) {
    uint8_t giallo = tinta(GIALLO);
    for (uint8_t r = 0; r < 24; r++) {
        const uint8_t *ch = g->ch[r], *at = g->attr[r];
        uint8_t *s = SCHERMO + (uint16_t)r * 40, *k = COLORI + (uint16_t)r * 40;
        for (uint8_t c = 0; c < 40; c++) {
            uint8_t due = (uint8_t)(c * 2), t = ch[due];
            if (t < 7 || t == 168) {
                casella(g, r, c);
                continue;
            }
            if (t == 249) {
                if (at[due] & 128) {
                    s[c] = PUNTO_SPECIALE;
                    k[c] = giallo;
                } else {
                    s[c] = 249;
                    k[c] = GRIGIO_CHIARO;
                }
            } else {
                s[c] = t;
                k[c] = colore_muri;
            }
        }
    }
}

void tingi_muri(uint8_t colore) {
    for (uint16_t i = 0; i < 960; i++) {
        uint8_t c = SCHERMO[i];
        if (c != 249 && c != PUNTO_SPECIALE) {
            COLORI[i] = colore;
        }
    }
}

void pezzo_metti(uint8_t n, uint8_t riga, uint8_t colonna) {
    Pezzo *p = &pezzi[n];
    ferma_interruzioni();
    p->x = p->arrivo_x = IN_PUNTI(colonna);
    p->y = p->arrivo_y = IN_PUNTI(riga);
    p->visibile = 1;
    riattiva_interruzioni();
}

/* Da una casella a quella accanto si scivola; negli altri casi (tunnel, ritorno a
   casa) si salta. */
void pezzo_vai(uint8_t n, uint8_t riga, uint8_t colonna) {
    Pezzo *p = &pezzi[n];
    uint16_t x = IN_PUNTI(colonna), y = IN_PUNTI(riga);
    uint16_t dx = x > p->arrivo_x ? x - p->arrivo_x : p->arrivo_x - x,
             dy = y > p->arrivo_y ? y - p->arrivo_y : p->arrivo_y - y;
    if (dx > 1024 || dy > 1024) {
        pezzo_metti(n, riga, colonna);
        return;
    }
    ferma_interruzioni();
    p->x = p->arrivo_x;
    p->y = p->arrivo_y;
    p->arrivo_x = x;
    p->arrivo_y = y;
    riattiva_interruzioni();
}

void pezzi_nascondi(void) {
    for (uint8_t i = 0; i < 5; i++) {
        pezzi[i].visibile = 0;
    }
}

/* La faccina si consuma a pezzetti: 0 = intera, 4 = sparita. */
void svanisci(uint8_t quanto) {
    static const uint8_t buchi[5][2] = {{255, 255}, {0xDD, 0x77}, {0x55, 0xAA}, {0x44, 0x11}, {0, 0}};
    uint8_t *d = DISEGNI + FIGURA_SVANISCE * 64;
    for (uint8_t y = 0; y < 8; y++) {
        d[(uint8_t)(y * 3)] = font[1][y] & buchi[quanto][y & 1];
    }
}

static uint16_t avvicina(uint16_t da, uint16_t a, uint16_t passo) {
    if (da < a) {
        return a - da > passo ? da + passo : a;
    }
    return da - a > passo ? da - passo : a;
}

/* A ogni fotogramma, dentro l'interruzione, quando il pennello ha finito il quadro. */
void schermo_fotogramma(void) {
    uint8_t accesi = 0, alti = 0;
    for (uint8_t i = 0; i < 5; i++) {
        Pezzo *p = &pezzi[i];
        if (!p->visibile) {
            continue;
        }
        if (p->x != p->arrivo_x) {
            p->x = avvicina(p->x, p->arrivo_x, passo_pezzi);
        }
        if (p->y != p->arrivo_y) {
            p->y = avvicina(p->y, p->arrivo_y, passo_pezzi);
        }
        uint16_t x = (p->x >> 7) + 24;
        volatile uint8_t *posto = &REG(0xD000) + (uint8_t)(i * 2);
        posto[0] = (uint8_t)x;
        posto[1] = (uint8_t)((uint8_t)(p->y >> 7) + 50);
        if (x >> 8) {
            alti |= bit_alto[i];
        }
        accesi |= bit_alto[i];
        uint8_t k = p->colore;
        if (k & LAMPEGGIA) {
            k = (fotogrammi & 8) ? GRIGIO_SCURO : k & 15;
        }
        (&REG(0xD027))[i] = a_colori ? k : grigi[k];
        uint8_t f = p->figura;
        if (f == FIGURA_FACCIA && p->x + p->y != p->arrivo_x + p->arrivo_y && (fotogrammi & 8)) {
            f = FIGURA_BOCCA;
        }
        PUNTATORI[i] = (uint8_t)(176 + f);
    }
    REG(0xD010) = alti;
    REG(0xD015) = accesi;
    /* Il punto speciale lampeggia cambiando il disegno del suo carattere. */
    if (!(fotogrammi & 15)) {
        uint8_t *c = CARATTERI + PUNTO_SPECIALE * 8;
        uint8_t pieno = (fotogrammi & 16) != 0;
        c[0] = c[1] = c[6] = c[7] = 0;
        c[2] = c[5] = pieno ? 0x3C : 0x18;
        c[3] = c[4] = pieno ? 0x7E : 0x18;
    }
}

/* Durante la costruzione copia sullo schermo una riga per fotogramma, a salti di cinque: si vede
   tutto crescere insieme. */
void mostra_scavo(void) {
    extern Game partita;
    const uint8_t *da = partita.ch[riga_scavo];
    uint8_t *s = SCHERMO + (uint16_t)riga_scavo * 40;
    for (uint8_t c = 0; c < 40; c++) {
        s[c] = da[(uint8_t)(c * 2)];
    }
    riga_scavo += 5;
    if (riga_scavo >= 24) {
        riga_scavo -= 24;
    }
}
