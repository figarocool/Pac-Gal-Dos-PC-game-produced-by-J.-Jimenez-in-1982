"""Gioca da solo muovendo il joystick e controlla tempi, schermo e finali.
uso: robot.py normale|remix ritmo(0-3) [vite] [ntsc] [cartella foto]
Con "vite" le vite vengono ricaricate, per arrivare in fondo; senza, si gioca fino a perdere."""
import sys
import collections
from vice import *
modo, ritmo = sys.argv[1], int(sys.argv[2])
regalo = 'vite' in sys.argv
ntsc = 'ntsc' in sys.argv
fuori = next((Path(a) for a in sys.argv[3:] if '/' in a), None)
LIMITE = time.time() + 35
if fuori:
    fuori.mkdir(exist_ok=True)
v = Vice(ntsc=ntsc)
P = v.sim['partita']
S16 = lambda b, i: struct.unpack_from('<h', b, i)[0]
DIR = {(-1, 0): 1, (1, 0): 2, (0, -1): 4, (0, 1): 8}


class G:
    def __init__(s):
        b = v.leggi(P, 4090)
        s.ch = b[:2000]
        s.at = b[2000:4000]
        s.p = (S16(b, 4000) - 1, S16(b, 4002))
        s.gh = [(S16(b, 4014 + 14 * i) - 1, S16(b, 4016 + 14 * i)) for i in range(4)]
        s.sotto = [S16(b, 4014 + 14 * i + 8) for i in range(4)]
        s.colore = [S16(b, 4014 + 14 * i + 10) for i in range(4)]
        s.vite, s.punti, s.fine = S16(b, 4070), S16(b, 4072), S16(b, 4074)

    def c(s, r, c): return s.ch[r * 80 + c * 2] if 0 <= r < 24 and 0 <= c < 40 else 219


def passi(g, r, c):
    for d in DIR:
        q = (r + d[0], c + d[1])
        t = g.c(*q)
        if t == 196:
            continue        # il tunnel lo si prova a parte
        if t in (32, 249, 1) or 3 <= t <= 6:
            yield d, q


def scegli(g):
    """Verso il puntino piu' vicino, girando al largo dagli avversari pericolosi."""
    cattivi = [q for q, k in zip(g.gh, g.colore) if k <= 7]
    def rischio(q): return min((abs(q[0] - a) + abs(q[1] - b) for a, b in cattivi), default=99)
    for prudenza in (4, 3, 2, 0):
        coda = collections.deque([(g.p, None, 0)])
        visti = {g.p}
        while coda:
            q, primo, n = coda.popleft()
            if primo and (g.c(*q) == 249 or any(q == a and u == 249 for a, u in zip(g.gh, g.sotto))):
                return primo
            for d, z in passi(g, *q):
                if z in visti or (n < 6 and rischio(z) < prudenza):
                    continue
                visti.add(z)
                coda.append((z, primo or d, n + 1))
    return None


mosse = 0
ultimo = ''


def conta():
    """I puntini nella mappa devono essere quanti ne segna il contatore, o il livello non finisce."""
    g = G()
    return sum(g.c(r, c) == 249 for r in range(24)
               for c in range(40)) + sum(u == 249 for u in g.sotto) - g.punti


def confronta():
    """Lo schermo deve corrispondere alla mappa del gioco, personaggi esclusi."""
    g = G()
    s = v.leggi(0xE800, 960)
    k = 0
    for r in range(24):
        for c in range(40):
            t = g.c(r, c)
            sopra = 3 <= t <= 6
            if sopra:
                t = g.sotto[t - 3]
            elif t < 3 or t == 168:
                t = 32
            if t == 249 and not sopra and g.at[r * 80 + c * 2] & 128:
                t = 254
            if s[r * 40 + c] != t:
                k += 1
                print('  casella',
                      r,
                      c,
                      'schermo',
                      s[r * 40 + c],
                      'mappa',
                      t,
                      'giocatore',
                      g.p,
                      'fantasmi',
                      g.gh,
                      g.sotto,
                      'mossa',
                      mosse,
                      'ultimo',
                      ultimo)
    return k


eventi = collections.Counter()
tempi = []
ritardi = []
try:
    b = v.ferma('voci')
    v.vai()
    v.togli(b)
    v.quadri(3)
    if modo == 'remix':
        v.premi(8)
    v.premi(2)
    for _ in range((ritmo - 1) % 4):
        v.premi(8)
    if 'colori' in sys.argv:
        v.premi(2)
        v.premi(8)
    print(modo, v.testo(13).split()[-1], 'NTSC' if v.num('ntsc')
          else 'PAL', 'vite infinite' if regalo else '')
    v.leva(16)
    v.quadri(3)
    v.leva(0)
    A = v.sim['game_player_step']
    M = v.sim['suoni_mossa']
    F = v.sim['festa']
    N = v.sim['ancora']
    E = v.sim['scena_effetto']
    L = v.sim['gioca']
    for n in ('game_player_step', 'suoni_mossa', 'festa', 'ancora', 'scena_effetto', 'gioca'):
        v.ferma(n)
    prima = None
    inizio = 0
    mosse = 0
    ultimo = ''
    sbagli = 0
    while time.time() < LIMITE:
        a = v.vai()
        if a == L:
            eventi['livelli'] += 1
            prima = None
            k = confronta()
            assert k == 0, ('schermo a inizio livello', k)
            if fuori:
                v.foto(fuori / f"{modo}-livello{eventi['livelli']}.png")
            if eventi['livelli'] == 3:
                break
        elif a == A:
            t = v.num('orologio', 4)
            mosse += 1
            if prima:
                tempi.append(t - prima)
            prima = inizio = t
            if regalo:
                v.scrivi(P + 4070, [3, 0])
                if mosse % 200 == 199:
                    v.scrivi(P + 4072, [3, 0])   # quasi finito: si prova la vittoria
            g = G()
            d = scegli(g)
            v.leva(DIR.get(d, 0))
            if mosse % 25 == 0:
                # a questo punto la mossa di prima e' tutta sullo schermo
                k = confronta()
                sbagli += k
                if not regalo:
                    assert conta() == 0, ('puntini e contatore diversi', conta())
                if k and fuori:
                    v.foto(fuori / f'{modo}-sbaglio{mosse}.png')
        elif a == M:
            ritardi.append(v.num('orologio', 4) - inizio)
        elif a == E:
            e = 'morte' if S16(v.leggi(P + 8100, 2), 0) == 3 else 'pasto'
            eventi[e] += 1
            prima = None
            ultimo = (e, mosse)
            if fuori and eventi[e] == 1:
                v.quadri(16 if e == 'morte' else 8)
                v.foto(fuori / f'{modo}-{e}.png')
        elif a == F:
            eventi['vittorie'] += 1
        elif a == N:
            v.leva(0)
            eventi['domande'] += 1
            v.quadri(110)
            print('riga:', v.testo(24).strip())
            if fuori:
                v.foto(fuori / f'{modo}-domanda.png')
            v.premi(16)
    g = G()
    print('punti rimasti', g.punti, [(r, c) for r in range(24)
          for c in range(40) if g.c(r, c) == 249][:12], g.p)
    tempi.sort()
    ritardi.sort()
    n = len(tempi)
    print(dict(eventi), 'mosse', mosse, 'caselle sbagliate', sbagli)
    print('ms fra due mosse: media %.1f min %.1f max %.1f' %
          (sum(tempi) / n / 10, tempi[0] / 10, tempi[-1] / 10), '| calcolo+attesa: mediana %.0f max %.0f' %
          (ritardi[len(ritardi) // 2] / 10, ritardi[-1] / 10))
    assert sbagli == 0
finally:
    v.chiudi()
