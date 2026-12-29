"""Quanto ci mette a costruire un livello Remix e dove passa il tempo (campionando il contatore di programma)."""
from vice import *
import collections
v = Vice()
try:
    b = v.ferma('voci')
    v.vai()
    v.togli(b)
    v.quadri(5)
    v.premi(8)
    v.leva(16)
    b = v.ferma('game_init_remix')
    v.vai()
    v.togli(b)
    t = v.num('orologio', 4)
    v.leva(0)
    f = v.ferma('schermo_fotogramma')
    nomi = sorted((a, n) for n, a in v.sim.items() if 0x800 < a < 0xd000)
    conta = collections.Counter()
    c = v.ferma('labirinto')
    n = 0
    while v.vai() != v.sim['labirinto']:
        n += 1
        if n % 2:  # chi era in esecuzione prima dell'interruzione: indirizzo cercato nella pila
            r = v.cmd(0x31, b'\0')
            k = struct.unpack('<H', r[:2])[0]
            q = 2
            sp = 0
            for _ in range(k):
                l = r[q]
                if r[q + 1] == 4:
                    sp = r[q + 2]
                q += l + 1
            st = v.leggi(0x100 + ((sp + 1) & 255), min(40, 255 - sp))
            # ritorno, registri salvati, poi P e PC dell'interruzione: prendo il primo indirizzo nel gioco
            for i in range(2, len(st) - 1):
                a = st[i] | st[i + 1] << 8
                if 0x900 < a < v.sim['partita']:
                    z = [m for m in nomi if m[0] <= a]
                    if z:
                        conta[z[-1][1]] += 1
                        break
    print('scavo ms', (v.num('orologio', 4) - t) / 10, conta.most_common(8))
finally:
    v.chiudi()
