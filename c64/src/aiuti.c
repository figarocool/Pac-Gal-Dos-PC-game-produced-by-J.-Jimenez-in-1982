/* Le poche funzioni di libreria che servono a game.c. */
#include <stdarg.h>
#include <stddef.h>

/* Arrotonda al piu' vicino; a meta' strada sceglie il pari, come sul PC. Qui i valori sono
   piccoli e positivi. */
float nearbyintf(float x) {
    int n = (int)x;
    float resto = x - (float)n;
    if (resto > .5f || (resto == .5f && (n & 1))) {
        n++;
    }
    return (float)n;
}

/* game.c la usa solo per la riga di stato, che sul C64 disegniamo noi: basta una stringa vuota.
   Cosi' non entra nel programma tutta la vera snprintf. */
int snprintf(char *dove, size_t quanto, const char *formato, ...) {
    (void)formato;
    if (quanto) {
        *dove = 0;
    }
    return 0;
}
