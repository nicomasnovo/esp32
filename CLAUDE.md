# CLAUDE.md

Guía para Claude (cualquier sesión o instancia) en este repositorio. Léela antes de trabajar: reemplaza el contexto de conversaciones anteriores.

## Qué es este repo

Proyectos de hardware del usuario con **Raspberry Pi** y **ESP32**, uno por carpeta. El `README.md` raíz tiene la tabla de proyectos, y cada proyecto tiene su propio `README.md` con el hardware, las conexiones y cómo compilarlo. Lee el README del proyecto antes de tocarlo.

| Carpeta | Placa | Stack |
|---|---|---|
| `pizero-juegos/` | Raspberry Pi Zero W v1.1 + pantalla táctil de 3,5" (ILI9486 + XPT2046) | C++ bare metal con Circle |
| `wled-ventilador/` | ESP32-D0WDQ6 (4 MB) + LEDs ARGB de 5 V de un ventilador | WLED (binario oficial) grabado con esptool |
| `ota-demo/` | ESP32-D0WD-V3 + TFT ST7735 80x160 | Arduino + PlatformIO, OTA por WiFi |

## Cómo trabajar con el usuario

- **Español** (argentino, vive en Chile). Respuestas cortas, sin jerga innecesaria.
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
./setup.sh          # solo si falta circle/ o btstack/ (los descarga en la versión probada y compila libcircle)
./sim.sh <pasos>    # simula en la Mac -> sim/out/*.png (léelas para revisar el resultado)
./build.sh          # compila -> sd/kernel.img
```

- **Simulador solo cuando haga falta** (el usuario pidió cuidar el crédito): úsalo para pantallas nuevas o dibujos que no se puedan verificar leyendo el código, con pocas corridas y juntando varias capturas en una sola imagen (`ffmpeg ... xstack`). No lo corras para cambios chicos o evidentes, ni para videos salvo que sea necesario. Uso: Toques `x,y`, mantener `h`, esperar `wN`, repetir `'x,y*N'` (con comillas en zsh) y `video ...` para armar un mp4. Las coordenadas son las de la pantalla, de 480x320.
- Para entregar, dale el comando para copiar a la SD (está en el README del proyecto). Alcanza con `kernel.img` si no cambiaron `audios.bin` ni `config.txt`. En una SD nueva hay que copiar todo `sd/`.
- El arranque por USB (rpiboot) **no funcionó** con 3 cables distintos: está descartado, no lo vuelvas a proponer.
- Detalles técnicos que costaron:
  - Circle `CCharGenerator`: `GetCharHeight()` vale 19 (16 + 3 de interlineado). Para dibujar usa `GetUnderline()` (16), o el texto escalado se pasa de `s_Buf` en `lcd.cpp`.
  - El táctil es malo: botones grandes, margen en `In()` (games.h) y confirmación de dos toques para borrar.
  - Calibración por defecto en `app/touch.h` (`TOUCH_DEF_*`). Si el usuario manda una línea `CAL s a0 a1 b0 b1`, cópiala ahí.
  - En el simulador, cada envío a la pantalla consume tiempo como en la Pi (16 MHz). Sin eso, las animaciones que no tienen pausas, como la moneda, no terminan nunca.
  - El simulador (`sim/`) reemplaza los headers de Circle por `sim/fake/circle/*.h`. Si un juego usa otra API de Circle, hay que agregarla ahí.
  - Menú en dos niveles: INICIO con 3 categorías y, dentro de cada una, hasta 4 juegos en filas (3 filas de 82 px o 4 de 62 px). Todo está definido en `s_Cat` (`kernel.cpp`), con el ícono de cada fila (`TIcon`, dibujados en `icons.cpp`).
- Si agregas un juego: un `.cpp` con `void Nombre (TApp &)`, su prototipo en `games.h`, una entrada con ícono en la categoría que corresponda en `s_Cat` (máximo 4 por categoría) y el archivo en `app/Makefile` (`OBJS`) **y** en `sim.sh`.
- Coordenadas para el simulador: las filas del inicio y de las categorías de 3 están en y=90, 180 y 270 (x=240); en UTILIDADES (4 filas) están en y=85, 150, 215 y 280. VOLVER y MENU están en (50,28) y AJUSTAR TOQUE en (400,28). Al entrar al bingo pregunta la voz: CON VOZ en (240,150) y SIN VOZ en (240,250). Por ejemplo, para entrar al sorteo: `./sim.sh 240,270 240,270`.
- Patrón de cada juego: estado en variables `static` (sobrevive al salir), `DrawAll()` y un bucle con `Poll()`. `TouchHold` o `InMenu()` hacen `return`, y se vuelve a la categoría.
- Ideas pendientes: fijar la calibración real del táctil.

### Voz del bingo (parlante Bluetooth)

Estado al 29-12-2026: `bt/prueba` probado en la Pi real con el parlante `5775` ("funciona perfecto"). La integración en el bingo está probada solo en QEMU: **falta que el usuario confirme en la Pi** que carga `audios.bin` y que no se corta.

- **Recorrido:** `app/bingo.cpp` llama a `app/voz.*` (pregunta CON VOZ / SIN VOZ y qué decir) -> `bt/voz_motor.*` (interrupciones) -> `bt/parlante.c` (conexión y envío con BTstack) -> `bt/hal_circle.cpp` (puerto y encendido del chip). `bt/audios.c` descomprime.
- Circle no trae Bluetooth: se usa BTstack v1.8.3 (solo uso personal, no comercial). No hay sistema operativo ni ESP32 de por medio; el ESP32 como puente se descartó.
- Chip BCM43438: UART0 en GPIO 30-33 (ALT3), reloj de 32 kHz en GPIO43 (GPCLK2, ALT0), encendido en GPIO45. Carga su programa (`BCM43430A1.hcd`) a 115200 y después pasa a 921600.
- Corre todo en interrupciones (timer de 1 ms y UART) y solo se inicia si se elige CON VOZ. Ahí no se puede dibujar ni usar punto flotante. Desde el juego se entra con `EnterCritical`.
- `gap_ssp_set_auto_accept (1)` es obligatorio: sin eso, el parlante rechaza con error 66. Los códigos de error están en `btstack/src/bluetooth.h`.
- Si la conexión falla, BTstack avisa dos veces (conexión y audio). No llamar a `a2dp_source_disconnect` si nunca conectó: cuelga la Pi.
- `audios.bin` (IMA ADPCM, 44100 Hz, 92 audios) lo deja el firmware en 0x0C000000 por la línea `initramfs` de `sd/config.txt`. No hay driver de SD.
- **Si la voz falla:** copiar `bt/prueba/kernel.img` (`make` en esa carpeta; necesita `tts/audios/22_1.wav`) a la SD y pedir una foto; la pantalla muestra cada paso y los mensajes internos. `bt/prueba/simular.py` corre lo mismo en la Mac.
- `simular.py` solo corre `bt/prueba`. Para el bingo en pantalla está `sim.sh`, donde `sim/voz_motor.cpp` escribe qué diría (`VOZ=nunca` o `VOZ=falta` prueban sin parlante o sin audios).
- **Frases** (`tts/frases.json`): humor argentino, ofensivo a pedido del usuario. Nunca usar la palabra "lame" (va "chupa"). Las aprobó el usuario; no cambiarlas sin que lo pida.
- Audios con pronunciación dudosa, que el usuario todavía no revisó: 13, 17, 26, 32, 35, 43, 53, 66 y 81.
- `tts/voces/` y `tts/.venv/` (3,9 GB, ignorados) solo hacen falta para generar audios nuevos. Los 92 WAV de `tts/audios/` también están ignorados y solo existen en esta Mac: `empaquetar.py` los necesita todos. No los borres.

## wled-ventilador

- `./flash.sh` descarga WLED y el bootloader y las particiones del instalador web oficial (repositorio `wled/WLED-WebInstaller`, rama `master`). Borra la ESP32 y graba en 0x1000, 0x8000 y 0x10000.
- La publicación de WLED no trae el bootloader: solo trae la app.
- Los LEDs van en GPIO27. Se configura en la interfaz de WLED (LED Preferences), no en el binario.
- `esptool` (v5, comandos con guion: `write-flash`, `erase-flash`) está en `~/.local/bin`. Para leer el puerto serie, usa el Python de esptool, que trae pyserial: al arrancar, WLED imprime "Ada".
- Hay dos ESP32 distintas. Esta es la D0WDQ6, y la de `ota-demo` es la D0WD-V3. Antes de grabar, confirma cuál está conectada con `esptool chip-id`.

## ota-demo

- `pio run -e esp32dev -t upload` sube por USB, y `pio run -e esp32dev-ota -t upload` sube por WiFi.
- La IP y la clave de OTA están en `platformio.ini`.
- `src/config.h` (ignorado) tiene el WiFi.
