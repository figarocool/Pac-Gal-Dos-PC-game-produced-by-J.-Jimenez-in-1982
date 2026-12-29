"""Porta il giocatore accanto al tunnel (classico e Remix), nei due versi, e guarda dove esce."""
from vice import *


def giro(remix):
    v = Vice()
    P = v.sim['partita']
    w = lambda b, i: struct.unpack_from('<h', b, i)[0]
    try:
        b = v.ferma('voci')
        v.vai()
        v.togli(b)
        v.quadri(3)
        if remix:
            v.premi(8)
        v.leva(16)
        v.quadri(3)
        v.leva(0)
        b = v.ferma('gioca')
        v.vai()
        v.togli(b)
        sin, des = (w(v.leggi(P + 4092, 4), 0), w(v.leggi(P + 4092, 4), 2)) if remix else (12, 12)
        # avversari fermi e lontani: chiusi in casa non servono alla prova
        b = v.ferma('game_ghost_step')
        for riga, col, leva, atteso in ((sin, 2 if not remix else 1, 4, (des, 37 if not remix else 38)),
                                        (des, 37 if not remix else 38, 8, (sin, 2 if not remix else 1))):
            v.vai()
            v.scrivi(P + 4000, struct.pack('<hhhh', riga, col, 0, 0))
            v.leva(leva)
            v.scrivi(P + 4070, [3, 0])
            v.vai()
            q = v.leggi(P + 4000, 4)
            print('remix' if remix else 'classico', 'da', (riga, col),
                  'a', (w(q, 0), w(q, 2)), 'atteso', atteso)
            assert (w(q, 0), w(q, 2)) == atteso
    finally:
        v.chiudi()


giro(0)
giro(1)
