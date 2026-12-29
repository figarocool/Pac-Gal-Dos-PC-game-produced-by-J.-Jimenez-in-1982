/* Scritte nelle tre lingue del gioco. Il C64 non dice che lingua parla: si sceglie dal menu. */
#include "macchina.h"
#include "../../src/i18n.h"
uint8_t lingua;
static const char *const scritte[3][T_QUANTI]={
 {"punti","Ce l'hai fatta!!!","Ancora?  FUOCO: SI   Q: MENU","LIVELLO","GIOCO","NORMALE","REMIX",
  "RITMO","LENTO","ORIGINALE","VELOCE","PAZZO","COLORI","BIANCO E NERO","A COLORI","LINGUA","ITALIANO","PAUSA  FUOCO: CONTINUA  Q: MENU",
  "SU/GIU: SCEGLI   DES/SIN: CAMBIA","FUOCO: GIOCA","PRONTI!","HAI PERSO"},
 {"dots","You did it!!!","Play again?  FIRE: YES   Q: MENU","LEVEL","GAME","NORMAL","REMIX",
  "SPEED","SLOW","ORIGINAL","FAST","CRAZY","COLORS","BLACK AND WHITE","FULL COLOR","LANGUAGE","ENGLISH","PAUSED  FIRE: RESUME  Q: MENU",
  "UP/DOWN: SELECT   LEFT/RIGHT: CHANGE","FIRE: PLAY","READY!","GAME OVER"},
 {"puntos","Lo lograste!!!","Otra vez?  FUEGO: SI   Q: MENU","NIVEL","JUEGO","NORMAL","REMIX",
  "RITMO","LENTO","ORIGINAL","RAPIDO","LOCO","COLORES","BLANCO Y NEGRO","A COLOR","IDIOMA","ESPA\245OL","PAUSA  FUEGO: SEGUIR  Q: MENU",
  "ARRIBA/ABAJO: ELEGIR  IZQ/DER: CAMBIAR","FUEGO: JUGAR","LISTOS!","HAS PERDIDO"}};
const char *testo(uint8_t quale) {return scritte[lingua][quale];}
/* game.c prepara anche la sua riga di stato da 80 colonne: qui non si vede, bastano testi corti. */
const char *i18n_text(I18nKey chiave) {(void)chiave;return "";}
