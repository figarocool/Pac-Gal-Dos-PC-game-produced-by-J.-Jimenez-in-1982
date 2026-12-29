#!/bin/bash
# Tutte le prove insieme, in parallelo, senza finestre e senza audio (circa un minuto).
cd "$(dirname "$0")/.."; ./build.sh >/dev/null || exit 1; B=${LLVM_MOS:-$HOME/.local/opt/llvm-mos}/bin; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
regole(){ cc -O2 -w -o $T/pc tests/regole.c ../src/game.c -lm && $T/pc >$T/pc.txt
 $B/mos-sim-clang -Oz -flto -w -include src/aiuti.h -include src/labirinto.h -o $T/sei tests/regole.c ../src/game.c src/aiuti.c src/aritmetica.c && $B/mos-sim $T/sei >$T/sei.txt; cat $T/sei.txt; diff $T/pc.txt $T/sei.txt; }
P=(); lancia(){ n=$1; shift; (timeout 70 "$@" >$T/$n.txt 2>&1; echo "esito $?" >>$T/$n.txt) & P+=($!); }
export -f regole; export T B
lancia regole bash -c regole
lancia labirinti tests/labirinti.sh
lancia scritte python3 tests/larghezze.py
lancia tunnel python3 tests/tunnel.py
lancia audio python3 tests/audio.py $T/a.wav
lancia passi python3 tests/vuoto.py $T/v.wav
lancia partita python3 tests/robot.py normale 1
lancia vittoria python3 tests/robot.py normale 3 vite
lancia remix python3 tests/robot.py remix 3 vite colori
lancia ntsc python3 tests/robot.py remix 1 ntsc
wait "${P[@]}"; e=0
for f in regole labirinti scritte tunnel audio passi partita vittoria remix ntsc; do echo "== $f"; tail -n 7 $T/$f.txt | cut -c1-150; grep -q '^esito 0$' $T/$f.txt || e=1; done
[ $e = 0 ] && echo "TUTTO BENE" || echo "QUALCOSA NON VA"; exit $e
