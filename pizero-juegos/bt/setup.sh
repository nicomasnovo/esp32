#!/bin/sh
# Baja lo que necesita el Bluetooth, en las versiones probadas:
#   - BTstack (el programa que habla Bluetooth; licencia: solo uso personal, no comercial)
#   - BCM43430A1.hcd (programa interno del chip Bluetooth de la Zero W)
set -e
cd "$(dirname "$0")"
if [ ! -d ../btstack ]; then
	git clone --depth 1 --branch v1.8.3 https://github.com/bluekitchen/btstack.git ../btstack
fi
curl -fsSL -o BCM43430A1.hcd https://raw.githubusercontent.com/RPi-Distro/bluez-firmware/adb4d55c8f193ff16ece74dd72fd6e8801632103/debian/firmware/broadcom/BCM43430A1.hcd
echo "c096ad4a5c3f06ed7d69eba246bf89ada9acba64a5b6f51b1e9c12f99bb1e1a7  BCM43430A1.hcd" | shasum -a 256 -c
