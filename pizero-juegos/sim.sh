#!/bin/sh
# Simula la pantalla de los juegos en la Mac. Ejemplos:
#   ./sim.sh              -> pantalla inicial
#   ./sim.sh 120,120 120,120 h   -> tocar BINGO en el menú, sacar un número, volver al menú
#   ./sim.sh video 120,120 300,200  -> además arma sim/out/video.mp4
set -e
cd "$(dirname "$0")"
c++ -std=c++17 -O2 -w -Isim/fake -Ibt -idirafter circle/include \
	sim/sim.cpp app/kernel.cpp app/lcd.cpp app/touch.cpp app/bingo.cpp app/cartas.cpp app/reloj.cpp app/gato.cpp app/dados.cpp app/crono.cpp app/mayor.cpp app/sorteo.cpp app/moneda.cpp app/icons.cpp app/voz.cpp sim/voz_motor.cpp circle/lib/chargenerator.cpp circle/lib/font8x16.cpp \
	-lz -o sim/bingo-sim
rm -rf sim/out && mkdir -p sim/out/video
cd sim
if [ "$1" = "video" ]; then
	shift
	VIDEO=1 ./bingo-sim "$@"
	ffmpeg -loglevel error -y -framerate 25 -i out/video/f%05d.png -vf scale=480:-2 -pix_fmt yuv420p out/video.mp4
	rm -rf out/video
	echo "  out/video.mp4"
else
	./bingo-sim "$@"
	rmdir out/video
fi
