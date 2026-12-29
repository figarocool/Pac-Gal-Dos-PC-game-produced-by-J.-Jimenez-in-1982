#!/bin/bash
# Avvia PAC-GAL in VICE. Frecce = joystick in porta 2, SPAZIO = fuoco. Con un joystick USB: GIOC=4 ./play.sh
cd "$(dirname "$0")"; [ -f build/pac-gal.prg ] || ./build.sh
exec x64sc -default -addconfig "$PWD/tasti.vicerc" -pal -VICIIpalette colodore -joydev2 "${GIOC:-2}" -joydev1 0 -autostartprgmode 1 "$@" -autostart build/pac-gal.prg
