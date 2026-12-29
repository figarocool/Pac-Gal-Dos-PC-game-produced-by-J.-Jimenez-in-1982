#!/usr/bin/env python3
"""Trasforma i suoni del gioco (src/audio.c, eseguito sul PC) in tabelle per il SID."""
import ctypes as C
import subprocess
import sys
import tempfile
from pathlib import Path
QUI = Path(__file__).resolve().parent.parent


class Nota(C.Structure):
    _fields_ = [('hz', C.c_uint16), ('tick', C.c_uint16)]


class Spartito(C.Structure):
    _fields_ = [('nota', Nota * 512), ('quante', C.c_uint)]


class Musica(C.Structure):
    _fields_ = [(n, C.c_uint) for n in ('tempo', 'lunghezza', 'ottava', 'stacco')] + [('sfondo', C.c_int)]


INTRO, PUNTO, SPECIALE = 7, 1, 5
with tempfile.TemporaryDirectory() as d:
    lib = d + '/audio.so'
    subprocess.run(['cc',
                    '-shared',
                    '-fPIC',
                    '-O2',
                    str(QUI.parent / 'src/audio.c'),
                    '-lm',
                    '-o',
                    lib],
                   check=True)
    a = C.CDLL(lib)

    def suona(m, e):
        s = Spartito()
        assert a.basic_effect(C.byref(m), C.byref(s), e) == 0
        return [(n.hz, n.tick) for n in s.nota[:s.quante]]
    note = []
    inizio = [0]
    for e in range(0, 8):
        if e:
            # Alcuni effetti ereditano ottava e durata da quello suonato prima, come nell'originale.
            m = Musica()
            a.basic_music_init(C.byref(m))
            suona(m, INTRO)
            if e == SPECIALE:
                suona(m, PUNTO)
            note += suona(m, e)
        inizio.append(len(note))


def tab(nome, v): return 'static const uint16_t %s[]={%s};\n' % (nome, ','.join(map(str, v)))
def altezza(hz, clock): return min(65535, round(hz * 16777216 / clock))


Path(sys.argv[1]).write_text('/* Generato da tools/melodie.py: non modificare a mano. */\n' +
                             tab('inizio_melodia', inizio) +
                             tab('altezza_pal', [altezza(h, 985248) for h, _ in note]) +
                             tab('altezza_ntsc', [altezza(h, 1022727) for h, _ in note]) +
                             tab('durata', [t for _, t in note]))
print('note:', len(note), 'durate ms:', [
      round(sum(t for _, t in note[inizio[e]:inizio[e + 1]]) * 2048 / 1193.18) for e in range(8)])
