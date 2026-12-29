/* Avvio della macchina, tempo e comandi. */
#include "macchina.h"
volatile uint8_t fotogrammi, direzione;
uint8_t ntsc;
static volatile uint32_t orologio;
static uint8_t durata_fotogramma = 200;
static uint8_t prima;
static volatile uint8_t nuovi;

uint32_t ora(void) {
    ferma_interruzioni();
    uint32_t t = orologio;
    riattiva_interruzioni();
    return t;
}

void aspetta(uint8_t quanti) {
    while (quanti--) {
        uint8_t f = fotogrammi;
        while (f == fotogrammi) {
        }
    }
}

void aspetta_ms(uint16_t ms) {
    uint32_t fine = ora() + (uint32_t)ms * 10;
    while (ora() < fine) {
    }
}

uint8_t comandi_nuovi(void) {
    ferma_interruzioni();
    uint8_t n = nuovi;
    nuovi = 0;
    riattiva_interruzioni();
    return n;
}

void comandi_azzera(void) {
    ferma_interruzioni();
    nuovi = 0;
    direzione = 0;
    riattiva_interruzioni();
}

static uint8_t colonna_tasti(uint8_t scelta) {
    REG(0xDC00) = scelta;
    return (uint8_t)~REG(0xDC01);
}

/* W A S D o frecce, SPAZIO o RETURN = fuoco, P = pausa, Q = menu. */
static uint8_t tastiera(void) {
    uint8_t t = 0, k = colonna_tasti(0xFE);
    uint8_t frecce = k, k1 = colonna_tasti(0xFD), k6 = colonna_tasti(0xBF), shift = (k1 & 0x80) | (k6 & 0x10);
    if (k & 2) {
        t |= FUOCO;
    }
    if (frecce & 4) {
        t |= shift ? SINISTRA : DESTRA;
    }
    if (frecce & 0x80) {
        t |= shift ? SU : GIU;
    }
    if (k1 & 2) {
        t |= SU;
    }
    if (k1 & 4) {
        t |= SINISTRA;
    }
    if (k1 & 0x20) {
        t |= GIU;
    }
    if (colonna_tasti(0xFB) & 4) {
        t |= DESTRA;
    }
    if (colonna_tasti(0xDF) & 2) {
        t |= TASTO_PAUSA;
    }
    k = colonna_tasti(0x7F);
    if (k & 0x10) {
        t |= FUOCO;
    }
    if (k & 0x40) {
        t |= TASTO_MENU;
    }
    REG(0xDC00) = 0xFF;
    return t;
}

void comandi_leggi(void) {
    REG(0xDC00) = 0xFF;
    uint8_t adesso = (uint8_t)~REG(0xDC00) & 31;
    /* Col joystick premuto la tastiera darebbe letture false. */
    if (!adesso) {
        adesso = tastiera();
    }
    uint8_t appena = adesso & (uint8_t)~prima;
    prima = adesso;
    nuovi |= appena;
    uint8_t mosse = adesso & 15;
    if (appena & 15) {
        mosse = appena & 15;
    } else if (!mosse || (mosse & direzione)) {
        return;
    }
    /* In diagonale vale il tasto premuto per ultimo. */
    direzione = mosse & (uint8_t)-mosse;
}

/* Unica interruzione del gioco: fine quadro (video) e fine nota (timer). */
__attribute__((interrupt_norecurse)) static void interruzione(void) {
    if (REG(0xDC0D) & 1) {
        suono_avanti();
    }
    if (REG(0xD019) & 1) {
        REG(0xD019) = 1;
        /* Mentre si scava servono tutti i cicli possibili: niente comandi. */
        if (scavo) {
            mostra_scavo();
        } else {
            schermo_fotogramma();
            comandi_leggi();
        }
        orologio += durata_fotogramma;
        fotogrammi++;
    }
}

/* Il tasto RESTORE non deve fare niente. */
__attribute__((naked)) static void niente(void) {
    __asm__ volatile("rti");
}

void macchina_prepara(void) {
    ferma_interruzioni();
    REG(0xDC0D) = 0x7F;
    REG(0xDD0D) = 0x7F;
    (void)REG(0xDC0D);
    (void)REG(0xDD0D);
    REG(0x0001) = 0x35; /* via le ROM: resta tutta RAM piu' i chip */
    *(void (*volatile *)(void))0xFFFA = niente;
    *(void (*volatile *)(void))0xFFFE = interruzione;
    REG(0xDC02) = 0xFF;
    REG(0xDC03) = 0;
    /* Un video NTSC ha 263 linee: non arriva mai alla 280. */
    uint8_t massima = 0;
    for (uint8_t giri = 0; giri < 2; giri++) {
        while (REG(0xD011) & 0x80) {
        }
        while (!(REG(0xD011) & 0x80)) {
        }
        while (REG(0xD011) & 0x80) {
            uint8_t r = REG(0xD012);
            if (r > massima && r < 100) {
                massima = r;
            }
        }
    }
    ntsc = massima < 20;
    if (ntsc) {
        durata_fotogramma = 167;
    }
    schermo_prepara();
    suono_prepara();
    REG(0xD012) = 251;
    REG(0xD019) = 0xFF;
    REG(0xD01A) = 1;
    riattiva_interruzioni();
}
