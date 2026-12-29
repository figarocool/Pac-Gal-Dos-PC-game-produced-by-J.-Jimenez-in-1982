"""Le immagini per il README. uso: schermate.py cartella"""
import sys
from vice import *
from PIL import Image
fuori = Path(sys.argv[1])


def scatta(v, n):
    v.foto(fuori / n, bordo=True)
    im = Image.open(fuori / n)
    im.resize((im.width * 2, im.height * 2), 0).save(fuori / n, optimize=True)


v = Vice()
try:
    b = v.ferma('voci')
    v.vai()
    v.togli(b)
    v.quadri(60)
    scatta(v, 'c64-menu.png')
    v.premi(16)
    b = v.ferma('gioca')
    v.vai()
    v.togli(b)
    v.leva(4)
    v.quadri(150)
    scatta(v, 'c64-normale.png')
finally:
    v.chiudi()
v = Vice()
try:
    b = v.ferma('voci')
    v.vai()
    v.togli(b)
    v.quadri(3)
    v.premi(8)
    v.premi(2)
    v.premi(2)
    v.premi(8)
    v.leva(16)
    v.quadri(1, 'mostra_scavo')
    v.leva(0)
    v.quadri(120, 'mostra_scavo')
    scatta(v, 'c64-remix-scavo.png')
    b = v.ferma('gioca')
    v.vai()
    v.togli(b)
    v.leva(8)
    v.quadri(110)
    scatta(v, 'c64-remix-colori.png')
finally:
    v.chiudi()
