#!/bin/bash
# Costruisce build/pac-gal.prg e build/pac-gal.d64. Serve il compilatore llvm-mos (https://llvm-mos.org).
set -e
cd "$(dirname "$0")"; mkdir -p build
CC=${LLVM_MOS:-$HOME/.local/opt/llvm-mos}/bin/mos-c64-clang
python3 tools/melodie.py build/melodie.h; python3 tools/tratti.py build/tratti.h; python3 tools/quadrati.py build/quadrati.h
P=(${OTTIMIZZA:--Oz -fno-inline-functions -fno-unroll-loops} -flto -Wall -Wextra -include src/aiuti.h)
O=(); for f in src/*.c; do o=build/$(basename "$f" .c).o; $CC "${P[@]}" -c -o "$o" "$f" & O+=("$o"); done
$CC "${P[@]}" ${REGOLE:-} -include src/labirinto.h -c -o build/regole.o ../src/game.c; wait
$CC "${P[@]}" -o build/pac-gal.prg "${O[@]}" build/regole.o -Wl,-Map=build/pac-gal.map
c1541 -format "pac-gal,82" d64 build/pac-gal.d64 -write build/pac-gal.prg pac-gal >/dev/null
ls -l build/pac-gal.prg
