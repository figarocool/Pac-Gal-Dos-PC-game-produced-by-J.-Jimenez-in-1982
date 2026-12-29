# PAC-GAL per Commodore 64

Le regole sono quelle di `../src/game.c`, lo stesso file delle versioni PC, Vita, PSP e DOS, senza modifiche.
Qui c'è solo lo strato C64: schermo a caratteri, sprite, SID, joystick, tastiera, menu.

## Giocare
`./play.sh` apre VICE: frecce per muovere, SPAZIO per il fuoco. Con un joystick USB: `GIOC=4 ./play.sh`.
Su un C64: `build/pac-gal.d64`, poi `LOAD"PAC-GAL",8,1` e `RUN`. Funziona in PAL e NTSC.

- Joystick in porta 2, oppure W A S D / tasti cursore, SPAZIO o RETURN = fuoco.
- In partita: fuoco o P = pausa, Q = menu.
- Menu: gioco Normale o Remix, quattro ritmi (Originale = 350 ms a casella), bianco e nero (come l'originale, si parte così) o a colori, italiano, inglese, spagnolo.

## Costruire
Serve [llvm-mos](https://llvm-mos.org) in `~/.local/opt/llvm-mos` (o nella cartella indicata da `LLVM_MOS`) e `c1541` di VICE.
`./build.sh` produce `build/pac-gal.prg` e `build/pac-gal.d64`; `tests/tutto.sh` lancia tutte le prove.

## Com'è fatto
- `principale.c`: menu, partita, scene. `schermo.c`: disegno. `suono.c`: SID. `macchina.c`: avvio, tempo, comandi. `testi.c`: scritte.
- `labirinto.h` sostituisce `src/maze.h`: gli stessi tratti in tabella, 2 KB invece di 20.
- `aritmetica.c`: moltiplicazioni e virgola mobile più veloci, stessi risultati di quelle di serie.
- `tools/`: creano le tabelle (tratti, note, quadrati) partendo dai sorgenti comuni.
- Il livello Remix richiede circa 6 secondi di calcolo: durante l'attesa si vede scavare il labirinto.
- Come nell'originale, un punto speciale calpestato da un avversario diventa normale.

## Limiti
Mai provato su un C64 vero. Da dischetto, senza velocizzatore, il caricamento supera il minuto.
Licenza e crediti: vedi `../LICENSE` e `../NOTICE`.
