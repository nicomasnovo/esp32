#!/bin/sh
# Prepara todo lo necesario para compilar en una Mac nueva:
#   - descarga Circle (libreria bare metal) en la version probada
#   - lo configura para Raspberry Pi Zero / Zero W (RASPPI=1)
#   - compila libcircle.a
#   - baja lo del Bluetooth (bt/setup.sh)
# Requiere el toolchain "Arm GNU Toolchain" arm-none-eabi. Si esta en otro lugar:
#   TOOLCHAIN=/ruta/al/toolchain ./setup.sh
set -e
cd "$(dirname "$0")"
CIRCLE_COMMIT=20bc3101116de089a9a6deb6d5d909725cbf26be
TOOLCHAIN=${TOOLCHAIN:-$HOME/toolchains/arm-gnu-toolchain-15.2.rel1-darwin-arm64-arm-none-eabi}

if [ ! -d circle ]; then
	git clone https://github.com/rsta2/circle.git circle
	git -C circle checkout -q $CIRCLE_COMMIT
fi
printf 'RASPPI = 1\nPREFIX = %s/bin/arm-none-eabi-\n' "$TOOLCHAIN" > circle/Config.mk
make -C circle/lib
./bt/setup.sh
echo "listo: ahora ./build.sh"
