"""Carica dal dischetto come farebbe un C64 vero e misura quanto ci mette."""
from vice import *
v = Vice(disco=True)
try:
    v.k.settimeout(50)
    t = time.time()
    b = v.ferma('voci')
    v.vai()
    print('dischetto: menu raggiunto,', v.testo(8).strip(), '| secondi reali', round(time.time() - t))
finally:
    v.chiudi()
