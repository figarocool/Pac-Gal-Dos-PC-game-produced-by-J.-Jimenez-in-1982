# PAC-GAL 1982 — v1.0.2

New: a **Commodore 64** version, built from the same game rules as every other
platform. It starts in black and white like the 1982 original, with an optional
colour mode, Normal and Remix, PAL and NTSC, joystick or keyboard.

Fixed:

- **Remix:** a pellet was hidden under the starting cell. If you lost a life
  before eating it, it vanished but was still counted, and the level could no
  longer be finished. All 65,536 possible Remix mazes were generated and played
  to completion automatically after the fix. Normal mode was never affected.
- **Margins:** the maze touched the left edge of the screen while a black column
  was left on the right, as in the 1982 original. Both sides are now even.
  The PSP build was already centred.
- **DOS:** the mouse arrow is no longer drawn over the maze.

Downloads:

- Commodore 64: `PAC-GAL-C64.d64` (`LOAD"PAC-GAL",8,1` then `RUN`) or `PAC-GAL-C64.prg`.
- Linux x86_64: `PAC-GAL-Linux-x86_64.tar.gz` (requires SDL2).
- Windows x86_64: `PAC-GAL-Windows-x86_64.zip` (includes SDL2.dll).
- DOS / DOSBox: `PAC-GAL-DOSBox.zip` (requires a separately installed DPMI
  host, VGA/VESA and Sound Blaster emulation).
- PS Vita 1.18: `PAC-GAL-PSVita.vpk`.
- PSP / Adrenaline 1.02: `PAC-GAL-PSP-EBOOT.PBP`.
- `SHA256SUMS.txt`: package checksums, with paths relative to the repository.

What was tested: Linux tests, Windows self-test under Wine, DOS self-test and
gameplay in DOSBox, C64 tests in the VICE emulator. The Vita and PSP packages
were built and the Vita package validated, but this version has **not** been run
on those consoles yet, nor on a real Commodore 64.

The historical 1982 executable and a DPMI host are not bundled. The GPL license
of the C implementation does not relicense the historical game.

---

Novità: la versione **Commodore 64**, costruita con le stesse regole di gioco
delle altre piattaforme. Si apre in bianco e nero come l'originale del 1982, con
i colori a scelta, Normale e Remix, PAL e NTSC, joystick o tastiera.

Corretto:

- **Remix:** un puntino era nascosto sotto la casella di partenza. Perdendo una
  vita prima di mangiarlo spariva ma restava nel conto, e il livello non si
  poteva più finire. Dopo la correzione tutti i 65.536 labirinti Remix possibili
  sono stati generati e giocati fino in fondo in automatico. Il Normale non ha
  mai avuto il problema.
- **Margini:** il labirinto toccava il bordo sinistro dello schermo e lasciava
  una colonna nera a destra, come nell'originale del 1982. Ora i due lati sono
  uguali. La versione PSP era già centrata.
- **DOS:** la freccia del mouse non compare più sopra il labirinto.

Provato: test Linux, autotest Windows sotto Wine, autotest e partita DOS in
DOSBox, prove C64 nell'emulatore VICE. I pacchetti Vita e PSP sono stati
costruiti, e quello Vita controllato, ma questa versione **non** è ancora stata
avviata su quelle console, né su un Commodore 64 vero.
