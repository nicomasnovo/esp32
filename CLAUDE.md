# CLAUDE.md

Guía para Claude (cualquier sesión o instancia) en este repositorio. Léela antes de trabajar: reemplaza el contexto de conversaciones anteriores.

## Qué es este repo

Proyectos de hardware del usuario con **Raspberry Pi** y **ESP32**, uno por carpeta. El `README.md` raíz tiene la tabla de proyectos, y cada proyecto tiene su propio `README.md` con el hardware, las conexiones y cómo compilarlo. Lee el README del proyecto antes de tocarlo.

| Carpeta | Placa | Stack |
|---|---|---|
| `pizero-juegos/` | Raspberry Pi Zero W v1.1 + pantalla táctil de 3,5" (ILI9486 + XPT2046) | C++ bare metal con Circle |
| `ota-demo/` | ESP32-D0WD-V3 + TFT ST7735 80x160 | Arduino + PlatformIO, OTA por WiFi |

## Cómo trabajar con el usuario

- **Español** (es de Chile). Respuestas cortas, sin jerga innecesaria.
- Prefiere soluciones **simples y livianas**: "bien sencillo". Por ejemplo, eligió bare metal antes que levantar Raspberry Pi OS.
- Cuando dice algo concreto ("olvídate de X", "estamos hablando de la Pi Zero"), no insistas con alternativas.
- Prueba todo en el hardware real y avisa el resultado. Antes de pedirle que pruebe, verifica lo que se pueda en la Mac.

## Convenciones del repo

- **Proyecto nuevo:** carpeta propia con `README.md` en español (hardware, tabla de pines, cómo compilar y subir) y una fila en la tabla del `README.md` raíz.
- **No se guardan** compilados ni dependencias descargables (ver `.gitignore`). Si hacen falta, agrega un script (`setup.sh`) que las recupere.
- Las credenciales (WiFi, contraseñas) van en `src/config.h` o similar, que está ignorado. Nunca en el README ni en archivos versionados.
- Repo git en GitHub, **privado**: `nicomasnovo/esp32`, rama `main`. Debe seguir privado. Haz commit y push solo cuando el usuario lo pida.

## Entorno (Mac Apple Silicon)

- Toolchain Arm bare metal: `~/toolchains/arm-gnu-toolchain-15.2.rel1-darwin-arm64-arm-none-eabi/` (`arm-none-eabi-`).
- PlatformIO: `pio`, instalado con mise/python. ffmpeg en `/opt/homebrew/bin`.
- Monitor serial del ESP32: `/dev/cu.usbserial-0001`.

## Tarjetas microSD en esta Mac (importante)

- `diskutil mount` está **bloqueado** por una política del equipo: sale "Blocked" o el volumen queda sin montar.
- Se monta a mano con `sudo mount -t msdos /dev/diskNs1 /private/tmp/<carpeta>`.
- `sudo` necesita la contraseña en una terminal real. Claude **no puede** correrlo: ni con su Bash ni con el prefijo `!` (no hay TTY). Dale al usuario el comando completo para que lo pegue en su terminal.
- Siempre pide confirmar con `diskutil list` qué disco es la SD (hasta ahora `disk4`, de 16 GB). Nunca adivines el disco antes de borrar algo.

## pizero-juegos: flujo de trabajo

```sh
cd pizero-juegos
./setup.sh          # solo si falta circle/ (lo descarga en el commit probado y compila libcircle)
./sim.sh <pasos>    # simula en la Mac -> sim/out/*.png (léelas para revisar el resultado)
./build.sh          # compila -> sd/kernel.img
```

- **Simulador solo cuando haga falta** (el usuario pidió cuidar el crédito): úsalo para pantallas nuevas o dibujos que no se puedan verificar leyendo el código, con pocas corridas y juntando varias capturas en una sola imagen (`ffmpeg ... xstack`). No lo corras para cambios chicos o evidentes, ni para videos salvo que sea necesario. Uso: Toques `x,y`, mantener `h`, esperar `wN`, repetir `'x,y*N'` (con comillas en zsh) y `video ...` para armar un mp4. Las coordenadas son las de la pantalla, de 480x320.
- Para entregar, dale el comando para copiar `sd/kernel.img` a la SD (está en el README del proyecto). En una SD nueva hay que copiar todo `sd/`.
- El arranque por USB (rpiboot) **no funcionó** con 3 cables distintos: está descartado, no lo vuelvas a proponer.
- Detalles técnicos que costaron:
  - Circle `CCharGenerator`: `GetCharHeight()` vale 19 (16 + 3 de interlineado). Para dibujar usa `GetUnderline()` (16), o el texto escalado se pasa de `s_Buf` en `lcd.cpp`.
  - El táctil es malo: botones grandes, margen en `In()` (games.h) y confirmación de dos toques para borrar.
  - Calibración por defecto en `app/touch.h` (`TOUCH_DEF_*`). Si el usuario manda una línea `CAL s a0 a1 b0 b1`, cópiala ahí.
  - En el simulador, cada envío a la pantalla consume tiempo como en la Pi (16 MHz). Sin eso, las animaciones que no tienen pausas, como la moneda, no terminan nunca.
  - El simulador (`sim/`) reemplaza los headers de Circle por `sim/fake/circle/*.h`. Si un juego usa otra API de Circle, hay que agregarla ahí.
  - Menú en dos niveles: INICIO con 3 categorías y, dentro de cada una, hasta 4 juegos en filas (3 filas de 82 px o 4 de 62 px). Todo está definido en `s_Cat` (`kernel.cpp`), con el ícono de cada fila (`TIcon`, dibujados en `icons.cpp`).
- Si agregas un juego: un `.cpp` con `void Nombre (TApp &)`, su prototipo en `games.h`, una entrada con ícono en la categoría que corresponda en `s_Cat` (máximo 4 por categoría) y el archivo en `app/Makefile` (`OBJS`) **y** en `sim.sh`.
- Coordenadas para el simulador: las filas del inicio y de las categorías de 3 están en y=90, 180 y 270 (x=240); en UTILIDADES (4 filas) están en y=85, 150, 215 y 280. VOLVER y MENU están en (50,28) y AJUSTAR TOQUE en (400,28). Por ejemplo, para entrar al sorteo: `./sim.sh 240,270 240,270`.
- Patrón de cada juego: estado en variables `static` (sobrevive al salir), `DrawAll()` y un bucle con `Poll()`. `TouchHold` o `InMenu()` hacen `return`, y se vuelve a la categoría.
- Ideas pendientes: parlante MAX98357A por I2S (GPIO 18, 19 y 21) y fijar la calibración real del táctil.

## ota-demo

- `pio run -e esp32dev -t upload` sube por USB, y `pio run -e esp32dev-ota -t upload` sube por WiFi.
- La IP y la clave de OTA están en `platformio.ini`.
- `src/config.h` (ignorado) tiene el WiFi.
