# Proyectos Raspberry Pi y ESP32

Proyectos de hardware hechos con Raspberry Pi y ESP32. Cada carpeta es un proyecto independiente y trae su propio README con el hardware, las conexiones y cómo compilarlo.

| Proyecto | Placa | Qué es |
|---|---|---|
| [pizero-juegos](pizero-juegos) | Raspberry Pi Zero W + pantalla táctil de 3,5" | Juegos (bingo con locutor por parlante Bluetooth, gato, mayor o menor), tiempo (cronómetro, cuenta regresiva) y utilidades (dados, moneda, contadores, sorteo), sin sistema operativo (bare metal, con Circle) |
| [wled-ventilador](wled-ventilador) | ESP32 + ventilador con LEDs ARGB de 5 V | WLED para controlar los LEDs del ventilador (datos en GPIO27) |
| [ota-demo](ota-demo) | ESP32 + TFT ST7735 de 0,96" | Actualización del firmware por WiFi (OTA), con PlatformIO |

## Convenciones

- Una carpeta por proyecto, con su `README.md`.
- No se guardan compilados ni dependencias que se pueden descargar (ver `.gitignore`). Cada proyecto explica cómo recuperarlos.
- Las credenciales (WiFi, contraseñas) van en archivos ignorados, como `ota-demo/src/config.h`.
