#!/usr/bin/env python3
"""Tabella dei quarti di quadrato per le moltiplicazioni veloci."""
import sys
q = [i * i // 4 for i in range(512)]
open(sys.argv[1], 'w').write('/* Generato da tools/quadrati.py */\n' +
                             ''.join('static const unsigned char %s[512]={%s};\n' %
                                     (n, ','.join(str(f(x)) for x in q)) for n, f in (('quadri_b', lambda x: x & 255), ('quadri_a', lambda x: x >> 8))))
