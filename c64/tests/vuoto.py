"""Registra i passi sulle caselle vuote: a sinistra mangiando, poi indietro. uso: vuoto.py file.wav"""
import sys
from vice import *
v = Vice(wav=sys.argv[1])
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
    v.quadri(105)
    v.leva(8)
    v.quadri(105)
finally:
    try:
        v.cmd(0xBB)
    except Exception:
        pass
    time.sleep(.5)
    v.chiudi()
# Ogni passo a vuoto deve sentirsi: circa 150 Hz, da 3 a 60 ms, con durate diverse come sul PC.
import wave
import numpy as np
w = wave.open(sys.argv[1])
r = w.getframerate()
x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float)[::w.getnchannels()]
n = max(1, r // 8000)
y = np.convolve(x, np.ones(n) / n, 'same')
k = r // 2000
a = np.nonzero(np.abs(y[k:] - y[:-k]) > .25 * np.abs(x).max())[0]
passi = []
for q in np.split(a, np.nonzero(np.diff(a) > r * .02)[0] + 1):
    s = y[q[0]:q[-1] + k + 1]
    d = len(s) / r
    z = np.count_nonzero(np.diff(np.sign(s - (s.max() + s.min()) / 2)))
    print('t %.3f dura %.1f ms ~%.0f Hz' % (q[0] / r, d * 1000, z / 2 / d))
    if q[0] / r > 3 and d < .062:
        passi.append(d * 1000)
print('passi a vuoto:', ' '.join('%.0f' % p for p in passi), 'ms')
assert len(passi) >= 4 and max(passi) > 30
