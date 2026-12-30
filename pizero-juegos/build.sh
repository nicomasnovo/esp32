#!/bin/sh
# Compila los juegos y deja kernel.img y audios.bin (la voz del bingo) listos en sd/ para copiar a la microSD
set -e
cd "$(dirname "$0")/app"
make
cp kernel.img ../sd/kernel.img
if [ ! -f ../sd/audios.bin ]; then
	if [ -f ../tts/audios/22_1.wav ]; then python3 ../bt/empaquetar.py
	else echo "ojo: falta sd/audios.bin (generar los audios con tts/generar.sh); el bingo anda sin voz"; fi
fi
echo "listo: sd/kernel.img actualizado"
