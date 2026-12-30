#!/bin/sh
# Instala WLED en una ESP32 clásica de 4 MB conectada por USB.
# Usa los mismos archivos y direcciones que el instalador web oficial (install.wled.me):
#   0x1000  bootloader   0x8000  tabla de particiones   0x10000  WLED
# BORRA TODA LA MEMORIA de la ESP32 (instalación nueva; la configuración se pierde).
#   ./flash.sh                         (puerto por defecto /dev/cu.usbserial-0001)
#   PORT=/dev/cu.otro WLED=16.0.1 ./flash.sh
set -e
cd "$(dirname "$0")"
PORT=${PORT:-/dev/cu.usbserial-0001}
WLED=${WLED:-16.0.1}
BOOT=https://raw.githubusercontent.com/wled/WLED-WebInstaller/master/bin/boot

mkdir -p firmware
cd firmware
[ -f WLED_${WLED}_ESP32.bin ] || curl -fL -o WLED_${WLED}_ESP32.bin \
	https://github.com/wled/WLED/releases/download/v${WLED}/WLED_${WLED}_ESP32.bin
[ -f bootloader_esp32.bin ] || curl -fL -o bootloader_esp32.bin $BOOT/bootloaders/esp32/bootloader_esp32_8m.bin
[ -f partitions_4m.bin ] || curl -fL -o partitions_4m.bin $BOOT/partitions/partitions_c3_4m.bin

esptool --chip esp32 --port "$PORT" erase-flash
# --flash-size 4MB: esptool ajusta el tamaño grabado en el bootloader (viene para 8 MB)
esptool --chip esp32 --port "$PORT" --baud 921600 write-flash --flash-mode dio --flash-size 4MB \
	0x1000 bootloader_esp32.bin \
	0x8000 partitions_4m.bin \
	0x10000 WLED_${WLED}_ESP32.bin
echo "listo: WLED $WLED instalado. Conectate a la red WiFi WLED-AP (clave wled1234) y abrí http://4.3.2.1"
