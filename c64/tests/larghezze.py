"""Nessuna scritta deve superare le 40 colonne; le voci del menu hanno 9 posti a sinistra e 20 a destra."""
import re
import subprocess
import tempfile
from vice import QUI
c = '#include <stdio.h>\n#include <string.h>\n#include "%s/src/macchina.h"\nint main(void){int k=0;for(lingua=0;lingua<3;lingua++)for(int i=0;i<T_QUANTI;i++){int n=strlen(testo(i)),m=i==T_GIOCO||i==T_RITMO||i==T_LINGUA||i==T_COLORI?9:i==T_PUNTI?6:i==T_LIVELLO?7:40;if(!n||n>m){printf("lungo: %%s\\n",testo(i));k=1;}}puts("scritte controllate");return k;}' % QUI
with tempfile.TemporaryDirectory() as d:
    open(d + '/p.c', 'w').write(c)
    subprocess.run(['cc', '-w', '-o', d + '/p', d + '/p.c', str(QUI / 'src/testi.c')], check=True)
    subprocess.run([d + '/p'], check=True)
