#!/usr/bin/env python3
"""Trasforma i tratti del labirinto classico (src/build.h) in una tabella compatta."""
import re
import sys
from pathlib import Path
QUI = Path(__file__).resolve().parent.parent
t = (QUI.parent / 'src/build.h').read_text()
gioco = (QUI.parent / 'src/game.h').read_text()
nomi = {n: int(v) for n, v in re.findall(r'^\s*([A-Z_]+) = (\d+)', gioco, re.M)}
corpo = t[t.index('unsigned maze_construct('):]
righe = re.findall(r'^\s*maze_stroke\((.*?)\);', corpo, re.M | re.S)
assert len(righe) == corpo.count('maze_stroke(') and len(righe) > 300
v = []
for r in righe:
    a = [x.strip() for x in r.split(',')]
    assert a[0] == 'p' and len(a) == 7
    riga, col, quanti, uno, due, attr = [nomi.get(x) if x in nomi else int(x) for x in a[1:]]
    assert riga < 24 and attr in (7, 138) and col < 80 and quanti < 128
    # Il bit alto della riga dice "punto speciale", cosi' bastano cinque numeri a tratto.
    v += [riga | (128 if attr == 138 else 0), col, quanti, uno, due]
Path(sys.argv[1]).write_text('/* Generato da tools/tratti.py: non modificare a mano. */\n#define QUANTI_TRATTI %d\n'
                             'static const unsigned char tratti[]={%s};\n' % (len(righe), ','.join(map(str, v))))
print('tratti:', len(righe), 'byte:', len(v))
