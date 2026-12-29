/* PAC-GAL per Commodore 64: menu, partita e scene. Le regole stanno in ../../src/game.c, lo
   stesso file usato da PC, Vita, PSP e DOS. */
#include "macchina.h"
#include "../../src/audio.h"
#include <string.h>
Game partita;
static uint8_t remix, ritmo = 1, livello, extra; /* extra = giri in piu' degli avversari */
static uint16_t raccolti;
static uint16_t seme;
static uint32_t epoca;
static const uint16_t periodi[4] = {4500, 3500, 2300, 1500}; /* decimi di ms per mossa; 3500 e' l'originale */
static const uint8_t colori_fantasmi[4] = {ROSSO, ROSA, CIANO, ARANCIO};
static const uint8_t colori_livelli[8] = {AZZURRO, VERDE, VIOLA, ARANCIO, CIANO, ROSSO, GRIGIO, BLU};
#define RITARDO_MOSTRA 600 /* 60 ms: il tempo per calcolare una mossa */
#define TRE_MINUTI 1800000ul

static uint16_t nuovo_seme(void) {
    seme = seme * 25173u + (uint16_t)ora() + 13849u;
    return seme;
}

static void imposta_ritmo(uint16_t periodo) {
    /* Una casella (1024) in un periodo, arrotondata in su per arrivare in tempo. */
    uint16_t giri = (periodo - 150) / (ntsc ? 167 : 200);
    passo_pezzi = (1024 + giri - 1) / giri;
}

/* --- riga in basso --- */
static void riga_stato(void) {
    riga_vuota(RIGA_STATO);
    scrivi(RIGA_STATO, 0, testo(T_PUNTI), GRIGIO_CHIARO);
    if (remix) {
        scrivi(RIGA_STATO, 17, testo(T_LIVELLO), BIANCO);
        scrivi_numero(RIGA_STATO, (uint8_t)(18 + strlen(testo(T_LIVELLO))), livello, BIANCO);
        scrivi(RIGA_STATO, 31, "T:", GRIGIO_CHIARO);
    } else {
        scrivi(RIGA_STATO, 23, "P A C - G A L", BIANCO);
    }
}

static void stato(void) {
    uint8_t c = (uint8_t)(strlen(testo(T_PUNTI)) + 1);
    c += scrivi_numero(RIGA_STATO, c, (uint16_t)partita.dots, GRIGIO_CHIARO);
    for (; c < 11; c++) {
        SCHERMO[RIGA_STATO * 40 + c] = 32;
    }
    for (uint8_t i = 0; i < 3; i++) {
        SCHERMO[RIGA_STATO * 40 + 12 + i] = i < partita.lives ? 1 : 32;
        COLORI[RIGA_STATO * 40 + 12 + i] = tinta(GIALLO);
    }
    if (remix) {
        scrivi_numero(RIGA_STATO, 33, raccolti, GRIGIO_CHIARO);
    }
}

/* --- personaggi --- */
static void colora_fantasmi(void) {
    for (uint8_t i = 0; i < 4; i++) {
        const Actor *a = &partita.ghost[i];
        uint8_t k = colori_fantasmi[i];
        /* Color sopra 7 = si puo' mangiare; nelle ultime mosse avvisa col bianco. */
        if (a->color > 7) {
            k = a->timer < 5 && (a->timer & 1) ? BIANCO : VERDE_CHIARO | (a_colori ? 0 : LAMPEGGIA);
        }
        pezzi[i + 1].colore = k;
        pezzi[i + 1].figura = FIGURA_FANTASMI + i;
    }
}

static void tutti_a_posto(void) {
    pezzi[0].colore = GIALLO;
    pezzi[0].figura = FIGURA_FACCIA;
    pezzo_metti(0, (uint8_t)(partita.player.row - 1), (uint8_t)partita.player.col);
    colora_fantasmi();
    for (uint8_t i = 0; i < 4; i++) {
        pezzo_metti(i + 1, (uint8_t)(partita.ghost[i].row - 1), (uint8_t)partita.ghost[i].col);
    }
}

/* --- morte e pasto --- */
static void trova_effetto(uint8_t *riga, uint8_t *colonna) {
    uint8_t cerca = partita.effect == SOUND_DEATH ? 168 : 2;
    for (uint8_t r = 0; r < 24; r++) {
        for (uint8_t c = 0; c < 40; c++) {
            if (partita.effect_ch[r][(uint8_t)(c * 2)] == cerca) {
                *riga = r;
                *colonna = c;
                return;
            }
        }
    }
    *riga = (uint8_t)(partita.player.row - 1);
    *colonna = (uint8_t)partita.player.col;
}

static void scena_effetto(void) {
    uint8_t r, c;
    trova_effetto(&r, &c);
    pezzo_vai(0, r, c);
    aspetta(6);
    if (partita.effect == SOUND_DEATH) {
        suono_zitto();
        suono_effetto(SOUND_DEATH);
        for (uint8_t i = 0; i <= 4; i++) {
            svanisci(i);
            pezzi[0].figura = FIGURA_SVANISCE;
            pezzi[0].colore = (i & 1) ? ROSSO : GIALLO;
            aspetta(9);
        }
        pezzi[0].visibile = 0;
        aspetta(10);
        labirinto(&partita);
        comandi_azzera();
        if (partita.ended) {
            return;
        }
        tutti_a_posto();
        stato();
        aspetta(25);
    } else {
        suono_zitto();
        suono_effetto(SOUND_EAT);
        pezzi[0].figura = FIGURA_PIENA;
        pezzi[0].colore = BIANCO;
        aspetta(9);
        pezzi[0].figura = FIGURA_FACCIA;
        pezzi[0].colore = GIALLO;
        labirinto(&partita);
    }
}

static void suoni_mossa(void) {
    for (uint8_t i = 0; i < (uint8_t)partita.event_count; i++) {
        uint8_t e = (uint8_t)partita.events[i];
        if (e == SOUND_DEATH || e == SOUND_EAT) {
            continue; /* li suona la scena */
        }
        /* I ticchettii non fanno la fila dietro a una melodia. */
        if (e != SOUND_POWER && suono_attivo()) {
            continue;
        }
        suono_effetto(e);
    }
}

/* --- una mossa --- */
static void calcola_mossa(void) {
    uint8_t d = direzione;
    if (d) {
        game_direction(&partita, d == SU ? -1 : d == GIU ? 1 : 0, d == SINISTRA ? -1 : d == DESTRA ? 1 : 0);
    }
    partita.event_count = 0;
    partita.sound = 0;
    partita.effect = 0;
    game_player_step(&partita);
    if (partita.sound == SOUND_DOT) {
        raccolti++;
    }
    if (partita.effect) {
        epoca = ora();
        extra = 0;
    }
    if (ora() - epoca >= TRE_MINUTI) {
        epoca += TRE_MINUTI;
        if (extra < 4) {
            extra++;
        }
    }
    for (uint8_t i = 0; i <= extra && !partita.ended; i++) {
        game_ghost_step(&partita);
    }
    if (partita.effect) {
        epoca = ora();
        extra = 0;
    }
}

static uint8_t pausa(void) {
    suono_zitto();
    scrivi_centro(RIGA_STATO, testo(T_PAUSA), BIANCO);
    for (;;) {
        uint8_t n = comandi_nuovi();
        if (n & TASTO_MENU) {
            return 0;
        }
        if (n & (FUOCO | TASTO_PAUSA)) {
            break;
        }
    }
    riga_stato();
    stato();
    return 1;
}

/* Torna 0 se si esce al menu, altrimenti il risultato: 1 = vinto, 2 = vite finite. */
static uint8_t gioca(void) {
    uint16_t periodo = periodi[ritmo];
    uint32_t scadenza = ora() + periodo;
    uint8_t da_mangiare = 0;
    imposta_ritmo(periodo);
    epoca = ora();
    extra = 0;
    comandi_nuovi();
    while (!partita.ended) {
        uint8_t n = comandi_nuovi();
        if (n & TASTO_MENU) {
            n |= TASTO_PAUSA;
        }
        if (n & (FUOCO | TASTO_PAUSA)) {
            uint32_t fermo = ora();
            if (!pausa()) {
                return 0;
            }
            fermo = ora() - fermo;
            scadenza += fermo;
            epoca += fermo;
        }
        uint32_t adesso = ora();
        /* Il puntino sparisce quando la faccina ci arriva sopra, non prima. */
        if (da_mangiare && adesso + periodo / 2 >= scadenza + RITARDO_MOSTRA) {
            da_mangiare = 0;
            casella(&partita, (uint8_t)(partita.player.row - 1), (uint8_t)partita.player.col);
            stato();
        }
        if (adesso < scadenza) {
            continue;
        }
        if (da_mangiare) {
            da_mangiare = 0;
            casella(&partita, (uint8_t)(partita.player.row - 1), (uint8_t)partita.player.col);
            stato();
        }
        calcola_mossa();
        while (ora() < scadenza + RITARDO_MOSTRA) {
        }
        suoni_mossa();
        if (partita.effect) {
            uint8_t morto = partita.effect == SOUND_DEATH;
            scena_effetto();
            stato();
            scadenza = ora() + (morto ? periodo : 0);
            if (morto) {
                continue;
            }
        }
        if (!partita.effect) {
            scadenza += periodo;
        } else {
            scadenza += periodo - RITARDO_MOSTRA;
        }
        pezzo_vai(0, (uint8_t)(partita.player.row - 1), (uint8_t)partita.player.col);
        for (uint8_t i = 0; i < 4; i++) {
            uint8_t r = (uint8_t)(partita.ghost[i].row - 1), c = (uint8_t)partita.ghost[i].col;
            pezzo_vai(i + 1, r, c);
            spegni_speciale(r, c);
        }
        colora_fantasmi();
        da_mangiare = 1;
    }
    if (da_mangiare) {
        aspetta(12);
        casella(&partita, (uint8_t)(partita.player.row - 1), (uint8_t)partita.player.col);
    }
    if (partita.ended == 1) {
        stato();
    }
    return (uint8_t)partita.ended;
}

/* --- inizio livello --- */
static void prepara_livello(uint8_t ancora) {
    colore_muri = tinta(remix ? colori_livelli[(livello - 1) & 7] : AZZURRO);
    schermo_pulisci();
    memset(COLORI, colore_muri, 960);
    riga_stato();
    suono_zitto();
    suono_effetto(SOUND_INTRO);
    if (remix) {
        suono_effetto(SOUND_INTRO);
    }
    uint16_t s = nuovo_seme();
    memset(partita.ch, 32, sizeof partita.ch);
    scavo = 1; /* da qui il labirinto si vede nascere */
    if (remix) {
        game_init_remix(&partita, s, livello);
    } else if (ancora) {
        game_restart(&partita, s);
    } else {
        game_init(&partita, s);
    }
    aspetta(13);
    scavo = 0;
    labirinto(&partita);
    stato();
    tutti_a_posto();
    comandi_azzera();
    while (suono_attivo()) {
    }
    aspetta(10);
}

static void festa(void) {
    suono_zitto();
    suono_effetto(SOUND_EAT);
    for (uint8_t i = 0; i < 8; i++) {
        tingi_muri((i & 1) ? colore_muri : a_colori ? BIANCO : GRIGIO_SCURO);
        aspetta(5);
    }
}

/* Aspetta la risposta alla domanda "Ancora?": 1 = si'. */
static uint8_t ancora(uint8_t frase) {
    scrivi_centro(RIGA_STATO, testo(frase), BIANCO);
    comandi_nuovi();
    aspetta_ms(1500);
    scrivi_centro(RIGA_STATO, testo(T_ANCORA), VERDE_CHIARO);
    comandi_nuovi();
    for (;;) {
        uint8_t n = comandi_nuovi();
        if (n & TASTO_MENU) {
            return 0;
        }
        if (n & FUOCO) {
            return 1;
        }
    }
}

static void una_partita(void) {
    uint8_t di_nuovo = 0;
    livello = 1;
    raccolti = 0;
    for (;;) {
        prepara_livello(di_nuovo);
        uint8_t esito = gioca();
        if (!esito) {
            break;
        }
        if (esito == 1) {
            festa();
            if (remix) {
                scrivi_centro(RIGA_STATO, testo(T_VINTO), VERDE_CHIARO);
                aspetta_ms(1800);
                if (livello < 255) {
                    livello++;
                }
                di_nuovo = 0;
                continue;
            }
        }
        if (!ancora(esito == 1 ? T_VINTO : T_FINE)) {
            break;
        }
        di_nuovo = 1;
        raccolti = 0; /* nel Remix si riprova dallo stesso livello */
    }
    suono_zitto();
}

/* --- menu --- */
static const char *const insegna[5] = {"###   ##   ##       ##   ##  #  ", "#  # #  # #        #    #  # #  ",
                                       "###  #### #    ##  # ## #### #  ", "#    #  # #        #  # #  # #  ",
                                       "#    #  #  ##       ### #  # ### "};

static void titolo(void) {
    for (uint8_t r = 0; r < 5; r++) {
        for (uint8_t c = 0; insegna[r][c]; c++) {
            if (insegna[r][c] == '#') {
                uint16_t p = (uint16_t)(r + 1) * 40 + 4 + c;
                SCHERMO[p] = 219;
                COLORI[p] = tinta(c < 13 ? GIALLO : c < 18 ? BIANCO : ROSA);
            }
        }
    }
}

static void voce(uint8_t riga, uint8_t scelta, const char *nome, const char *valore) {
    riga_vuota(riga);
    if (scelta) {
        scrivi(riga, 8, "\020", GIALLO);
    }
    scrivi(riga, 10, nome, scelta ? BIANCO : GRIGIO);
    scrivi(riga, 20, valore, scelta ? GIALLO : GRIGIO_CHIARO);
}

static void voci(uint8_t scelta) {
    voce(11, scelta == 0, testo(T_GIOCO), testo(remix ? T_REMIX : T_NORMALE));
    voce(13, scelta == 1, testo(T_RITMO), testo(T_RITMI + ritmo));
    voce(15, scelta == 2, testo(T_COLORI), testo(a_colori ? T_A_COLORI : T_BIANCO_NERO));
    voce(17, scelta == 3, testo(T_LINGUA), testo(T_NOME_LINGUA));
    scrivi_centro(22, testo(T_AIUTO2), VERDE_CHIARO);
    scrivi_centro(24, testo(T_AIUTO1), GRIGIO_SCURO);
}

/* La scenetta: prima scappa lei, poi scappano loro. */
#define RIGA_SFILATA 20
static uint8_t ritorno;

static void sfilata_parti(void) {
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t da = ritorno ? (i ? (uint8_t)(30 + i * 2) : 39) : (i ? (uint8_t)(8 - i * 2) : 12);
        pezzo_metti(i, RIGA_SFILATA, da);
        pezzi[i].arrivo_x =
            (uint16_t)(ritorno ? (i ? (uint8_t)(i * 2 - 2) : 4) : (i ? (uint8_t)(34 - i * 2) : 39)) << 10;
        pezzi[i].figura = i ? FIGURA_FANTASMI + i - 1 : FIGURA_FACCIA;
        pezzi[i].colore =
            i ? (ritorno ? VERDE_CHIARO | (a_colori ? 0 : LAMPEGGIA) : colori_fantasmi[i - 1]) : GIALLO;
    }
}

static uint8_t sfilata_finita(void) {
    for (uint8_t i = 0; i < 5; i++) {
        ferma_interruzioni();
        uint8_t arrivato = pezzi[i].x == pezzi[i].arrivo_x;
        riattiva_interruzioni();
        if (!arrivato) {
            return 0;
        }
    }
    return 1;
}

static void intestazione(void) {
    titolo();
    scrivi_centro(8, "Al J. Jim\202nez, May 1982", GRIGIO_CHIARO);
    scrivi_centro(9, "Commodore 64: Stefano Basile, 2026", GRIGIO);
}

static void menu(void) {
    static uint8_t scelta;
    schermo_pulisci();
    intestazione();
    voci(scelta);
    passo_pezzi = 110;
    ritorno = 0;
    sfilata_parti();
    comandi_azzera();
    for (;;) {
        if (sfilata_finita()) {
            pezzi_nascondi();
            ritorno = !ritorno;
            sfilata_parti();
        }
        uint8_t n = comandi_nuovi();
        if (n & FUOCO) {
            nuovo_seme();
            return;
        }
        if (!(n & 15)) {
            continue;
        }
        if (n & SU) {
            scelta = scelta ? scelta - 1 : 3;
        }
        if (n & GIU) {
            scelta = scelta < 3 ? scelta + 1 : 0;
        }
        if (n & (SINISTRA | DESTRA)) {
            uint8_t avanti = (n & DESTRA) != 0;
            if (scelta == 0) {
                remix = !remix;
            } else if (scelta == 1) {
                ritmo = (ritmo + (avanti ? 1 : 3)) & 3;
            } else if (scelta == 2) {
                a_colori = !a_colori;
                intestazione();
            } else {
                lingua = avanti ? (lingua < 2 ? lingua + 1 : 0) : (lingua ? lingua - 1 : 2);
            }
        }
        suono_effetto(SOUND_FLOOR);
        voci(scelta);
    }
}

int main(void) {
    macchina_prepara();
    for (;;) {
        menu();
        una_partita();
    }
}
