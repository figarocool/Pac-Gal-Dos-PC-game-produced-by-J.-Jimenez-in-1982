"""Fotografa menu, lingue, scavo del labirinto e primi passi. uso: giro.py cartella [ntsc]"""
import sys;from vice import *
fuori=Path(sys.argv[1]);fuori.mkdir(exist_ok=True);v=Vice(ntsc='ntsc' in sys.argv)
try:
    b=v.ferma('voci');v.vai();v.togli(b);v.quadri(90);v.foto(fuori/'menu.png');print('ntsc',v.num('ntsc'))
    for r in(11,13,15,17,22,24):print(v.testo(r))
    v.premi(8);v.premi(2);v.premi(2);v.premi(8);v.foto(fuori/'menu-colori.png');v.premi(8);v.premi(2);v.premi(8);v.foto(fuori/'menu-en.png');v.premi(4)
    t=v.num('orologio',4);v.leva(16);v.quadri(1,'mostra_scavo');v.leva(0)
    for i in range(3):v.quadri(70,'mostra_scavo');v.foto(fuori/f'scavo{i}.png')
    b=v.ferma('gioca');v.vai();v.togli(b);print('attesa ms',(v.num('orologio',4)-t)/10)
    v.leva(4);v.quadri(60);v.foto(fuori/'gioco.png');v.premi(16);v.foto(fuori/'pausa.png');print(v.testo(24))
finally:v.chiudi()
