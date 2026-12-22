#!/bin/sh
# Compila los juegos y deja kernel.img listo en sd/ para copiar a la microSD
set -e
cd "$(dirname "$0")/app"
make
cp kernel.img ../sd/kernel.img
echo "listo: sd/kernel.img actualizado"
