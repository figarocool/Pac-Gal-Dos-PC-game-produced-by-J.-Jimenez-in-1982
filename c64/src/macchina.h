/* Indirizzi del C64 usati dal gioco e funzioni condivise fra i vari pezzi. */
#ifndef PACGAL_MACCHINA_H
#define PACGAL_MACCHINA_H
#include <stdint.h>
#include "../../src/game.h"
#define REG(a) (*(volatile uint8_t *)(a))
/* Il video guarda gli ultimi 16 KB: la RAM nascosta sotto la ROM di sistema, che non usiamo. */
#define CARATTERI ((uint8_t *)0xE000)
#define SCHERMO ((uint8_t *)0xE800)
#define PUNTATORI ((uint8_t *)0xEBF8)
#define DISEGNI ((uint8_t *)0xEC00)
#define COLORI ((uint8_t *)0xD800)
#define ferma_interruzioni() __asm__ volatile("sei" ::: "memory")
#define riattiva_interruzioni() __asm__ volatile("cli" ::: "memory")

enum {
    NERO,
    BIANCO,
    ROSSO,
    CIANO,
    VIOLA,
    VERDE,
    BLU,
    GIALLO,
    ARANCIO,
    MARRONE,
    ROSA,
    GRIGIO_SCURO,
    GRIGIO,
    VERDE_CHIARO,
    AZZURRO,
    GRIGIO_CHIARO
};

/* --- comandi: joystick in porta 2 oppure tastiera --- */
enum {
    SU = 1,
    GIU = 2,
    SINISTRA = 4,
    DESTRA = 8,
    FUOCO = 16,
    TASTO_PAUSA = 32,
    TASTO_MENU = 64
};

extern volatile uint8_t direzione; /* ultima direzione chiesta, resta valida finche' non cambia */
uint8_t comandi_nuovi(void);       /* tasti appena premuti, letti una volta sola */
void comandi_leggi(void);          /* chiamata a ogni fotogramma */
void comandi_azzera(void);

/* --- tempo: decimi di millisecondo, uguali su PAL e NTSC --- */
extern volatile uint8_t fotogrammi;
extern uint8_t ntsc;
uint32_t ora(void);
void aspetta(uint8_t quanti); /* fotogrammi */
void aspetta_ms(uint16_t ms);
void macchina_prepara(void);

/* --- suono --- */
void suono_prepara(void);
void suono_effetto(uint8_t effetto);
void suono_zitto(void);
void suono_avanti(void);
uint8_t suono_attivo(void);

/* --- schermo --- */
#define PUNTO_SPECIALE 254 /* carattere nostro, lampeggia */
#define RIGA_STATO 24
#define NASCOSTO 255

enum {
    FIGURA_FACCIA,
    FIGURA_BOCCA,
    FIGURA_PIENA,
    FIGURA_FANTASMI,
    FIGURA_SVANISCE = 7
};

typedef struct {
    uint16_t x, y, arrivo_x, arrivo_y;
    uint8_t colore, figura, visibile;
} Pezzo;

extern Pezzo pezzi[5];                /* 0 = giocatore, 1..4 = avversari */
extern volatile uint16_t passo_pezzi; /* strada fatta a ogni fotogramma */
extern volatile uint8_t scavo;        /* 1 = mostra il labirinto mentre viene costruito */
extern uint8_t colore_muri;
extern uint8_t a_colori;       /* 0 = bianco e nero, come l'originale: si parte cosi' */
#define LAMPEGGIA 128          /* da sommare al colore di un personaggio */
uint8_t tinta(uint8_t colore); /* il colore giusto per il modo scelto */
void schermo_prepara(void);
void schermo_pulisci(void);
void schermo_fotogramma(void);
void mostra_scavo(void);
void scrivi(uint8_t riga, uint8_t colonna, const char *testo, uint8_t colore);
void scrivi_centro(uint8_t riga, const char *testo, uint8_t colore);
uint8_t scrivi_numero(uint8_t riga, uint8_t colonna, uint16_t numero, uint8_t colore);
void riga_vuota(uint8_t riga);
void casella(const Game *g, uint8_t riga, uint8_t colonna);
void spegni_speciale(uint8_t riga, uint8_t colonna);
void labirinto(const Game *g);
void tingi_muri(uint8_t colore);
void pezzo_metti(uint8_t n, uint8_t riga, uint8_t colonna);
void pezzo_vai(uint8_t n, uint8_t riga, uint8_t colonna);
void pezzi_nascondi(void);
void svanisci(uint8_t quanto);

/* --- testi --- */
enum {
    T_PUNTI,
    T_VINTO,
    T_ANCORA,
    T_LIVELLO,
    T_GIOCO,
    T_NORMALE,
    T_REMIX,
    T_RITMO,
    T_RITMI,
    T_COLORI = T_RITMI + 4,
    T_BIANCO_NERO,
    T_A_COLORI,
    T_LINGUA,
    T_NOME_LINGUA,
    T_PAUSA,
    T_AIUTO1,
    T_AIUTO2,
    T_PRONTI,
    T_FINE,
    T_QUANTI
};

extern uint8_t lingua;
const char *testo(uint8_t quale);
#endif
