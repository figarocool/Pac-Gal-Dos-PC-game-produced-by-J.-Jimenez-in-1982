/* Conti veloci per il 6502. Il compilatore chiama da solo queste funzioni quando incontra una
   moltiplicazione o un numero con la virgola: hanno gli stessi risultati di quelle di serie, ma
   sono pensate per i numeri che usa game.c (caso a 24 bit, moltiplicazioni per potenze di due). */
#include <stdint.h>
#include "../build/quadrati.h"

typedef union {
    uint32_t n;
    uint8_t b[4];
    float f;
} Numero;

typedef union {
    uint16_t n;
    uint8_t b[2];
} Coppia;

/* a*b = q(a+b)-q(a-b), con q(x)=x*x/4 preso da una tabella. */
static inline __attribute__((always_inline)) uint16_t per(uint8_t a, uint8_t b) {
    uint8_t d = a >= b ? a - b : b - a, s = (uint8_t)(a + b);
    Coppia x, y;
    if (s < a) {
        x.b[0] = quadri_b[256 + s];
        x.b[1] = quadri_a[256 + s];
    } else {
        x.b[0] = quadri_b[s];
        x.b[1] = quadri_a[s];
    }
    y.b[0] = quadri_b[d];
    y.b[1] = quadri_a[d];
    return x.n - y.n;
}

__attribute__((used, noinline)) uint16_t __mulhi3(uint16_t a, uint16_t b) {
    Coppia x, y, r;
    x.n = a;
    y.n = b;
    r.n = per(x.b[0], y.b[0]);
    if (x.b[1]) {
        r.b[1] += (uint8_t)per(x.b[1], y.b[0]);
    }
    if (y.b[1]) {
        r.b[1] += (uint8_t)per(x.b[0], y.b[1]);
    }
    return r.n;
}

/* Somma un prodotto di due byte dentro al risultato, a partire dal byte "posto". */
#define AGGIUNGI(r, posto, uno, due)                                                                         \
    do {                                                                                                     \
        Coppia p_;                                                                                           \
        p_.n = per(uno, due);                                                                                \
        uint16_t t_ = (uint16_t)r.b[posto] + p_.b[0];                                                        \
        r.b[posto] = (uint8_t)t_;                                                                            \
        t_ = (uint16_t)r.b[(posto) + 1] + p_.b[1] + (uint8_t)(t_ >> 8);                                      \
        r.b[(posto) + 1] = (uint8_t)t_;                                                                      \
        if ((posto) < 2 && (t_ >> 8) && !++r.b[((posto) + 2) & 3] && (posto) < 1)                            \
            r.b[3]++;                                                                                        \
    } while (0)

__attribute__((used, noinline)) uint32_t __mulsi3(uint32_t a, uint32_t b) {
    Numero x, y, r;
    x.n = a;
    y.n = b;
    r.n = 0;
    uint8_t m = y.b[0];
    if (m) {
        if (x.b[0]) {
            AGGIUNGI(r, 0, x.b[0], m);
        }
        if (x.b[1]) {
            AGGIUNGI(r, 1, x.b[1], m);
        }
        if (x.b[2]) {
            AGGIUNGI(r, 2, x.b[2], m);
        }
        if (x.b[3]) {
            r.b[3] += (uint8_t)per(x.b[3], m);
        }
    }
    if ((m = y.b[1])) {
        if (x.b[0]) {
            AGGIUNGI(r, 1, x.b[0], m);
        }
        if (x.b[1]) {
            AGGIUNGI(r, 2, x.b[1], m);
        }
        if (x.b[2]) {
            r.b[3] += (uint8_t)per(x.b[2], m);
        }
    }
    if ((m = y.b[2])) {
        if (x.b[0]) {
            AGGIUNGI(r, 2, x.b[0], m);
        }
        if (x.b[1]) {
            r.b[3] += (uint8_t)per(x.b[1], m);
        }
    }
    if ((m = y.b[3])) {
        r.b[3] += (uint8_t)per(x.b[0], m);
    }
    return r.n;
}

/* Moltiplicazione con la virgola. Il gioco non arriva mai a infiniti o numeri minuscoli: sotto
   il minimo da' zero. */
__attribute__((used, noinline)) float __mulsf3(float a, float b) {
    Numero x, y, r;
    x.f = a;
    y.f = b;
    uint8_t segno = (x.b[3] ^ y.b[3]) & 0x80;
    uint8_t ex = (uint8_t)(x.b[3] << 1) | (x.b[2] >> 7), ey = (uint8_t)(y.b[3] << 1) | (y.b[2] >> 7);
    r.n = 0;
    r.b[3] = segno;
    if (!ex || !ey) {
        return r.f;
    }
    int16_t e = (int16_t)ex + ey - 127;
    if (!(x.b[2] & 0x7F) && !x.b[1] && !x.b[0]) {
        Numero z = x;
        x = y;
        y = z;
    }
    if ((y.b[2] & 0x7F) || y.b[1] || y.b[0]) {
        /* Prodotto pieno 24x24: "alto" sono i 24 bit che contano, "basso" serve ad arrotondare. */
        x.b[3] = y.b[3] = 0;
        x.b[2] |= 0x80;
        y.b[2] |= 0x80;
        uint32_t p0 = per(x.b[0], y.b[0]);
        uint32_t p1 = (uint32_t)per(x.b[0], y.b[1]) + per(x.b[1], y.b[0]) + (p0 >> 8);
        uint32_t p2 = (uint32_t)per(x.b[0], y.b[2]) + per(x.b[1], y.b[1]) + per(x.b[2], y.b[0]) + (p1 >> 8);
        uint32_t p3 = (uint32_t)per(x.b[1], y.b[2]) + per(x.b[2], y.b[1]) + (p2 >> 8);
        uint32_t p4 = (uint32_t)per(x.b[2], y.b[2]) + (p3 >> 8);
        Numero basso;
        basso.n = 0;
        basso.b[3] = 0;
        basso.b[2] = (uint8_t)p2;
        basso.b[1] = (uint8_t)p1;
        basso.b[0] = (uint8_t)p0;
        x.n = (p4 << 8) | (uint8_t)p3;
        if (x.b[2] & 0x80) {
            e++;
        } else {
            x.n <<= 1;
            basso.n <<= 1;
            if (basso.b[3]) {
                x.b[0] |= 1;
            }
        }
        uint8_t alto = basso.b[2];
        if (alto > 0x80 || (alto == 0x80 && (basso.b[1] || basso.b[0] || (x.b[0] & 1)))) {
            x.n++;
            if (x.b[3]) {
                x.n >>= 1;
                e++;
            }
        }
    }
    if (e <= 0) {
        return r.f;
    }
    r.b[0] = x.b[0];
    r.b[1] = x.b[1];
    r.b[2] = (x.b[2] & 0x7F) | (uint8_t)((uint8_t)e << 7);
    r.b[3] = segno | ((uint8_t)e >> 1);
    return r.f;
}

/* Da intero a virgola mobile. Oltre i 24 bit arrotonda al piu' vicino, a meta' strada al pari. */
__attribute__((used, noinline)) float __floatunsisf(uint32_t n) {
    Numero r;
    r.n = n;
    if (!n) {
        return r.f;
    }
    uint8_t e = 150;
    if (r.b[3]) {
        uint8_t perso = 0, ultimo = 0;
        while (r.b[3]) {
            perso |= ultimo;
            ultimo = r.b[0] & 1;
            r.n >>= 1;
            e++;
        }
        if (ultimo && (perso || (r.b[0] & 1))) {
            r.n++;
            if (r.b[3]) {
                r.n >>= 1;
                e++;
            }
        }
    } else {
        while (!r.b[2]) {
            r.b[2] = r.b[1];
            r.b[1] = r.b[0];
            r.b[0] = 0;
            e -= 8;
        }
        while (!(r.b[2] & 0x80)) {
            r.n <<= 1;
            e--;
        }
    }
    r.b[3] = e >> 1;
    r.b[2] = (r.b[2] & 0x7F) | (uint8_t)(e << 7);
    return r.f;
}

__attribute__((used, noinline)) float __floatsisf(int32_t n) {
    if (n >= 0) {
        return __floatunsisf((uint32_t)n);
    }
    Numero r;
    r.f = __floatunsisf(-(uint32_t)n);
    r.b[3] |= 0x80;
    return r.f;
}

/* Stesso gruppo di funzioni nella libreria: va ridefinita anche questa, o quelle di serie
   rientrano tutte. */
__attribute__((used, noinline)) uint8_t __mulqi3(uint8_t a, uint8_t b) {
    return (uint8_t)per(a, b);
}

uint64_t __muldi3(uint64_t a, uint64_t b) {
    uint64_t r = 0;
    while (b) {
        if (b & 1) {
            r += a;
        }
        a <<= 1;
        b >>= 1;
    }
    return r;
}
