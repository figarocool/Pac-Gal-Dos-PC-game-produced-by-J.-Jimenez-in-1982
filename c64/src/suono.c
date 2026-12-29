/* L'altoparlante del PC rifatto col SID: un'onda quadra sola, note prese da src/audio.c. Ogni
   nota programma un timer con la sua durata: molte sono piu' corte di un fotogramma. */
#include "macchina.h"
#include "../build/melodie.h"
#define CODA 8
static uint8_t coda[CODA], primo, quanti;
static volatile uint8_t attivo;
static uint16_t nota, ultima, restano;
static uint16_t cicli; /* cicli di un "tick" del BASIC */
static uint8_t tick_massimi, da_fermo;

static void timer_cicli(uint16_t c) {
    REG(0xDC04) = (uint8_t)c;
    REG(0xDC05) = (uint8_t)(c >> 8);
    REG(0xDC0E) = 0x19;
}

static void timer(uint16_t tick) {
    timer_cicli(tick * cicli);
}

/* L'orologio del PC batteva 18,2 volte al secondo. Partendo dal silenzio, la prima
   tacca di un suono durava fino al battito seguente: per questo i passi a vuoto,
   scritti nel gioco come 5 ms, sul PC si sentono da pochi millisecondi a quasi
   sessanta. Il timer del secondo CIA fa da orologio. */
static void orologio_pc(void) {
    uint16_t c = ntsc ? 56174 : 54115;
    REG(0xDD04) = (uint8_t)c;
    REG(0xDD05) = (uint8_t)(c >> 8);
    REG(0xDD0E) = 0x11;
}

static uint16_t prossimo_battito(void) {
    uint8_t alto, basso;
    do {
        alto = REG(0xDD05);
        basso = REG(0xDD04);
    } while (alto != REG(0xDD05));
    uint16_t c = (uint16_t)(alto << 8) | basso;
    return c < 100 ? 100 : c;
}

/* Silenzio: larghezza dell'impulso a zero, cioe' membrana ferma. Niente schiocchi
   dell'inviluppo. */
static void silenzio(void) {
    REG(0xD403) = 0;
}

void suono_prepara(void) {
    for (uint8_t i = 0; i < 25; i++) {
        REG(0xD400 + i) = 0;
    }
    cicli = ntsc ? 1755 : 1691;
    tick_massimi = 37;
    REG(0xD405) = 0;
    REG(0xD406) = 0xF0;
    REG(0xD404) = 0x41;
    REG(0xD418) = 15;
    REG(0xDC0E) = 0;
    REG(0xDC0D) = 0x81;
    orologio_pc();
}

/* Chiamata a ogni fine nota (e per cominciare). */
void suono_avanti(void) {
    if (!attivo) {
        return;
    }
    if (restano) {
        uint8_t t = restano > tick_massimi ? tick_massimi : (uint8_t)restano;
        restano -= t;
        timer(t);
        return;
    }
    if (nota == ultima) {
        if (!quanti) {
            silenzio();
            attivo = 0;
            orologio_pc();
            return;
        }
        uint8_t e = coda[primo];
        primo = (primo + 1) & (CODA - 1);
        quanti--;
        nota = inizio_melodia[e];
        ultima = inizio_melodia[e + 1];
    }
    uint16_t f = ntsc ? altezza_ntsc[nota] : altezza_pal[nota];
    restano = durata[nota];
    nota++;
    if (f) {
        REG(0xD400) = (uint8_t)f;
        REG(0xD401) = (uint8_t)(f >> 8);
        REG(0xD403) = 8;
    } else {
        silenzio();
    }
    if (da_fermo) {
        da_fermo = 0;
        restano--;
        timer_cicli(prossimo_battito());
        return;
    }
    uint8_t t = restano > tick_massimi ? tick_massimi : (uint8_t)restano;
    restano -= t;
    timer(t);
}

void suono_effetto(uint8_t effetto) {
    ferma_interruzioni();
    if (quanti < CODA) {
        coda[(primo + quanti) & (CODA - 1)] = effetto;
        quanti++;
    }
    if (!attivo) {
        attivo = 1;
        da_fermo = 1;
        nota = ultima = 0;
        restano = 0;
        suono_avanti();
    }
    riattiva_interruzioni();
}

void suono_zitto(void) {
    ferma_interruzioni();
    REG(0xDC0E) = 0;
    (void)REG(0xDC0D);
    if (attivo) {
        orologio_pc();
    }
    quanti = 0;
    attivo = 0;
    silenzio();
    riattiva_interruzioni();
}

uint8_t suono_attivo(void) {
    return attivo;
}
