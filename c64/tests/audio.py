"""Registra l'audio su file (mai dalle casse) e confronta le note con quelle di src/audio.c. uso: audio.py file.wav"""
import sys
import re
import wave
import numpy as np
from vice import *
f = sys.argv[1]
v = Vice(wav=f)
try:
    b = v.ferma('voci')
    v.vai()
    v.togli(b)
    v.quadri(3)
    v.leva(16)
    v.quadri(3)
    v.leva(0)
    b = v.ferma('gioca')
    v.vai()
    v.togli(b)
    v.leva(4)
    v.quadri(150)
finally:
    try:
        v.cmd(0xBB)
    except Exception:
        pass
    time.sleep(.5)
    v.chiudi()
w = wave.open(f)
r = w.getframerate()
x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float)
if w.getnchannels() == 2:
    x = x[::2]
t = (COSTRUITO / 'melodie.h').read_text()
tab = {n: list(map(int, d.split(','))) for n, d in re.findall(r'uint16_t (\w+)\[\]=\{([\d,]+)\}', t)}
a, z = tab['inizio_melodia'][7:9]
note = [(p * 985248 / 16777216, d * .0017164) for p, d in zip(tab['altezza_pal'][a:z], tab['durata'][a:z])]
# Allineo lo spartito alla registrazione: cerco l'inizio che spiega meglio l'energia, poi controllo ogni nota.


def frequenza(p):
    p = p - p.mean()
    s = np.abs(np.fft.rfft(p * np.hanning(len(p)), 65536))
    k = np.argmax(s[int(60 * 65536 / r):]) + int(60 * 65536 / r)
    return k * r / 65536


en = np.abs(np.diff(x))
soglia = en.max() * .3
colpi = np.nonzero(en > soglia)[0]
migliore = (0, 0)
for inizio in np.unique(colpi // 200)[:400] * 200:
    T = inizio / r
    ok = 0
    for hz, d in note:
        if hz:
            p = x[int((T + d * .2) * r):int((T + d * .8) * r)]
            if len(p) > 200 and abs(frequenza(p) / hz - 1) < .03:
                ok += 1
        T += d
    migliore = max(migliore, (ok, inizio / r))
quante = sum(1 for h, _ in note if h)
print('introduzione: note giuste', migliore[0], 'su', quante, '| secondi registrati', round(
    len(x) / r, 1), '| picco', int(np.abs(x).max()))
assert migliore[0] == quante
